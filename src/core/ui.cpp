#include "ui.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "presets.h"

namespace ui {
namespace {

const char* const kModeNames[] = {"CHORD", "STRUM", "ARP"};
const char* const kModeShort[] = {"CHD", "STR", "ARP"};
const char* const kArpNames[] = {"UP", "DOWN", "UP-DN", "RANDOM"};

// Sektor joysticka (0 = prawo, przeciwnie do wskazówek zegara) -> modyfikator akordu.
const chords::Mod kSectorMod[8] = {chords::kSeventh, chords::kDom7, chords::kFlip, chords::kNinth,
                                   chords::kSus2,    chords::kSixth, chords::kSus4, chords::kAdd9};

constexpr float kPi = 3.14159265f;

}  // namespace

void Ui::init(uint32_t nowMs) {
    selectPreset(0, nowMs);
    popupUntil_ = 0;
}

uint32_t Ui::rand() {
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return rng_;
}

int Ui::velocity() { return 90 + (int)(rand() % 18); }  // lekkie "uczłowieczenie"

void Ui::popup(uint32_t nowMs, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(popup_, sizeof(popup_), fmt, ap);
    va_end(ap);
    popupUntil_ = nowMs + 900;
}

void Ui::setParam(int id, float v) {
    params_[id] = v;
    out_.toSynth(synth::Event::param((uint8_t)id, v));
}

void Ui::selectPreset(int idx, uint32_t nowMs) {
    preset_ = (idx + synth::kPresetCount) % synth::kPresetCount;
    const synth::Preset& p = synth::preset(preset_);
    out_.toSynth(synth::Event::preset((uint8_t)preset_));
    for (int i = 0; i < synth::kParamCount; ++i) params_[i] = p.params[i];
    potPicked_[0] = potPicked_[1] = false;
    popup(nowMs, "%d %s", preset_ + 1, p.name);
}

// ------------------------------------------------------------------ dźwięki

void Ui::noteOn(int note, int vel) {
    if (note < 0 || note > 127) return;
    // Ponowne uderzenie tego samego dźwięku: najpierw zamknij poprzedni w MIDI (DAW nie zawiesi nuty).
    if (sounding_[note]) out_.midiOut(0x80, (uint8_t)note, 0);
    sounding_[note] = true;
    out_.toSynth(synth::Event::noteOn((uint8_t)note, (uint8_t)vel));
    out_.midiOut(0x90, (uint8_t)note, (uint8_t)vel);
}

void Ui::noteOff(int note) {
    if (note < 0 || note > 127 || !sounding_[note]) return;
    sounding_[note] = false;
    out_.toSynth(synth::Event::noteOff((uint8_t)note));
    out_.midiOut(0x80, (uint8_t)note, 0);
}

void Ui::setSounding(const int* notes, int n, bool retrigger, uint32_t nowMs) {
    auto wanted = [&](int note) {
        if (note == arpNote_) return true;
        for (int i = 0; i < n; ++i)
            if (notes[i] == note) return true;
        return false;
    };
    // Usuń zaplanowane (strum) dźwięki, których już nie chcemy.
    int w = 0;
    for (int i = 0; i < pendingCount_; ++i)
        if (wanted(pending_[i].note) && !retrigger) pending_[w++] = pending_[i];
    pendingCount_ = w;

    for (int note = 0; note < 128; ++note)
        if (sounding_[note] && !wanted(note)) noteOff(note);

    const bool strum = mode_ == PlayMode::Strum && retrigger;
    const uint32_t gap = (uint32_t)(synth::map::strumSec(params_[synth::kSpeed]) * 1000.f);
    for (int i = 0; i < n; ++i) {
        const int note = notes[i];
        if (!retrigger && sounding_[note]) continue;
        if (strum && i > 0 && pendingCount_ < 8) {
            pending_[pendingCount_++] = {note, nowMs + gap * (uint32_t)i};
        } else {
            noteOn(note, velocity());
        }
    }
}

void Ui::updateChord(bool retrigger, uint32_t nowMs) {
    if (degree_ < 0) {
        voicingCount_ = 0;
        bassNote_ = -1;
        if (arpNote_ >= 0) {
            noteOff(arpNote_);
            arpNote_ = -1;
        }
        setSounding(nullptr, 0, false, nowMs);
        return;
    }

    chord_ = chords::build(key_, minor_, degree_, mod_);
    voicingCount_ = chords::voice(chord_, prevVoicing_, prevCount_, voiceLeading_, centerNote(), voicing_);
    std::memcpy(prevVoicing_, voicing_, sizeof(voicing_));
    prevCount_ = voicingCount_;

    bassNote_ = -1;
    if (bass_) {
        bassNote_ = 12 * (octave_ - 1) + chord_.root;
        while (bassNote_ < 28) bassNote_ += 12;
        while (bassNote_ >= voicing_[0] - 4) bassNote_ -= 12;
    }

    int notes[8];
    int n = 0;
    if (bassNote_ >= 0) notes[n++] = bassNote_;
    if (mode_ != PlayMode::Arp)
        for (int i = 0; i < voicingCount_; ++i) notes[n++] = voicing_[i];

    if (mode_ == PlayMode::Arp && retrigger) {
        arpIdx_ = 0;
        arpDir_ = 1;
        arpNext_ = nowMs;
    }
    setSounding(notes, n, retrigger, nowMs);
}

void Ui::stopAll() {
    heldCount_ = 0;
    degree_ = -1;
    pendingCount_ = 0;
    arpNote_ = -1;
    for (int n = 0; n < 128; ++n)
        if (sounding_[n]) noteOff(n);
    voicingCount_ = 0;
    bassNote_ = -1;
    out_.toSynth(synth::Event::allNotesOff());
}

void Ui::tick(uint32_t nowMs) {
    // Strum: zaplanowane dźwięki
    int w = 0;
    for (int i = 0; i < pendingCount_; ++i) {
        if ((int32_t)(nowMs - pending_[i].at) >= 0)
            noteOn(pending_[i].note, velocity());
        else
            pending_[w++] = pending_[i];
    }
    pendingCount_ = w;

    // Arpeggio
    if (arpNote_ >= 0 && (int32_t)(nowMs - arpOff_) >= 0) {
        const int n = arpNote_;
        arpNote_ = -1;
        noteOff(n);
    }
    if (mode_ != PlayMode::Arp || degree_ < 0 || voicingCount_ == 0) return;
    if ((int32_t)(nowMs - arpNext_) < 0) return;

    int seq[8];
    int m = 0;
    for (int i = 0; i < voicingCount_; ++i) seq[m++] = voicing_[i];
    seq[m++] = voicing_[0] + 12;  // oktawa wyżej dla pełniejszego arpeggio

    int i = 0;
    switch (arpPattern_) {
        case ArpPattern::Up: i = arpIdx_ % m; break;
        case ArpPattern::Down: i = m - 1 - (arpIdx_ % m); break;
        case ArpPattern::UpDown: {
            const int period = 2 * m - 2;
            const int p = arpIdx_ % period;
            i = p < m ? p : period - p;
            break;
        }
        default: i = (int)(rand() % (uint32_t)m); break;
    }
    ++arpIdx_;

    const uint32_t step = (uint32_t)(synth::map::arpStepSec(params_[synth::kSpeed]) * 1000.f);
    if (arpNote_ >= 0) noteOff(arpNote_);
    arpNote_ = seq[i];
    noteOn(arpNote_, velocity());
    arpOff_ = nowMs + step * 6 / 10;
    arpNext_ += step;
    if ((int32_t)(nowMs - arpNext_) > 0) arpNext_ = nowMs + step;
}

// ------------------------------------------------------------------ wejścia

void Ui::onButton(int idx, bool down, uint32_t nowMs) {
    if (idx == kFnButton) {
        fnDown_ = down;
        if (down) {
            fnUsed_ = false;
        } else if (!fnUsed_) {
            stopAll();
            popup(nowMs, "STOP");
        }
        return;
    }

    if (down && fnDown_) {
        fnUsed_ = true;
        switch (idx) {
            case 0: selectPreset(preset_ - 1, nowMs); break;
            case 1: selectPreset(preset_ + 1, nowMs); break;
            case 2:
                mode_ = (PlayMode)(((int)mode_ + 1) % (int)PlayMode::Count);
                popup(nowMs, "MODE %s", kModeNames[(int)mode_]);
                if (degree_ >= 0) updateChord(true, nowMs);
                break;
            case 3:
                arpPattern_ = (ArpPattern)(((int)arpPattern_ + 1) % (int)ArpPattern::Count);
                popup(nowMs, "ARP %s", kArpNames[(int)arpPattern_]);
                break;
            case 4:
                bass_ = !bass_;
                popup(nowMs, "BASS %s", bass_ ? "ON" : "OFF");
                if (degree_ >= 0) updateChord(false, nowMs);
                break;
            case 5:
                voiceLeading_ = !voiceLeading_;
                popup(nowMs, "V.LEAD %s", voiceLeading_ ? "ON" : "OFF");
                break;
            case 6:
                latch_ = !latch_;
                popup(nowMs, "LATCH %s", latch_ ? "ON" : "OFF");
                if (!latch_ && heldCount_ == 0) {
                    degree_ = -1;
                    updateChord(false, nowMs);
                }
                break;
            default: break;
        }
        return;
    }

    // Lista trzymanych przycisków akordów (ostatni wciśnięty wygrywa).
    int pos = -1;
    for (int i = 0; i < heldCount_; ++i)
        if (held_[i] == idx) pos = i;

    if (down) {
        if (pos >= 0) return;
        if (heldCount_ < 7) held_[heldCount_++] = idx;
        degree_ = idx;
        updateChord(true, nowMs);
        return;
    }

    if (pos < 0) return;  // ten przycisk był użyty z FN
    for (int i = pos; i < heldCount_ - 1; ++i) held_[i] = held_[i + 1];
    --heldCount_;
    if (heldCount_ > 0) {
        const int top = held_[heldCount_ - 1];
        if (top != degree_) {
            degree_ = top;
            updateChord(true, nowMs);
        }
    } else if (!latch_) {
        degree_ = -1;
        updateChord(false, nowMs);
    }
}

void Ui::onJoySwitch(bool down, uint32_t nowMs) {
    if (!down) return;
    if (fnDown_) {
        fnUsed_ = true;
        minor_ = !minor_;
        popup(nowMs, "KEY %s %s", chords::keyName(key_), minor_ ? "MINOR" : "MAJOR");
        if (degree_ >= 0) updateChord(false, nowMs);
        return;
    }
    potPage_ = (potPage_ + 1) % synth::kPotPageCount;
    potPicked_[0] = potPicked_[1] = false;
    popup(nowMs, "POTS: %s", synth::potPage(potPage_).name);
}

void Ui::onJoystick(float x, float y, uint32_t nowMs) {
    joyX_ = x;
    joyY_ = y;
    const float mag = std::sqrt(x * x + y * y);
    int sector = joySector_;
    if (mag < 0.3f) {
        sector = -1;
    } else if (mag > 0.6f) {
        const float ang = std::atan2(y, x);
        bool keep = false;
        if (joySector_ >= 0) {  // histereza kątowa - brak "skakania" na granicy
            float d = ang - (float)joySector_ * (kPi / 4.f);
            while (d > kPi) d -= 2.f * kPi;
            while (d < -kPi) d += 2.f * kPi;
            keep = std::fabs(d) < kPi / 8.f + 0.15f;
        }
        if (!keep) sector = ((int)std::lround(ang / (kPi / 4.f)) + 8) & 7;
    }
    if (sector == joySector_) return;
    joySector_ = sector;

    if (fnDown_) {
        if (sector < 0) return;
        fnUsed_ = true;
        switch (sector) {
            case 0: key_ = (key_ + 1) % 12; break;
            case 4: key_ = (key_ + 11) % 12; break;
            case 2: octave_ = octave_ < 6 ? octave_ + 1 : 6; break;
            case 6: octave_ = octave_ > 2 ? octave_ - 1 : 2; break;
            default: return;
        }
        if (sector == 0 || sector == 4)
            popup(nowMs, "KEY %s %s", chords::keyName(key_), minor_ ? "MINOR" : "MAJOR");
        else
            popup(nowMs, "OCTAVE %d", octave_);
        if (degree_ >= 0) updateChord(false, nowMs);
        return;
    }

    mod_ = sector < 0 ? chords::kNone : kSectorMod[sector];
    if (degree_ >= 0) updateChord(false, nowMs);
}

void Ui::onPot(int idx, float v, uint32_t nowMs) {
    (void)nowMs;
    const float prev = potPos_[idx];
    potPos_[idx] = v;
    const synth::PotPage& pg = synth::potPage(potPage_);
    const int id = idx == 0 ? pg.a : pg.b;
    const float cur = params_[id];
    // "Pickup": parametr zmienia się dopiero, gdy gałka "złapie" aktualną wartość (bez skoków).
    if (!potPicked_[idx]) {
        if (std::fabs(v - cur) < 0.03f || (prev >= 0.f && (prev - cur) * (v - cur) <= 0.f))
            potPicked_[idx] = true;
    }
    if (potPicked_[idx]) setParam(id, v);
}

void Ui::onMidiCC(uint8_t cc, uint8_t value, uint32_t nowMs) {
    (void)nowMs;
    const int id = synth::paramForCC(cc);
    if (id >= 0) {
        setParam(id, (float)value / 127.f);
        const synth::PotPage& pg = synth::potPage(potPage_);
        if (pg.a == id) potPicked_[0] = false;
        if (pg.b == id) potPicked_[1] = false;
        return;
    }
    if (cc == 64) out_.toSynth(synth::Event::sustain(value >= 64));
    if (cc == 120 || cc == 123) out_.toSynth(synth::Event::allNotesOff());
}

void Ui::setStatus(uint32_t cpuPermille, uint32_t underruns, bool usb, uint32_t voiceMask) {
    cpu_ = cpuPermille;
    underruns_ = underruns;
    usb_ = usb;
    voiceMask_ = voiceMask;
}

// ------------------------------------------------------------------ ekran

void Ui::draw(Canvas& c, uint32_t nowMs) const {
    char buf[32];
    c.clear();

    if (fnDown_) {
        c.fillRect(0, 0, 128, 9);
        c.text(2, 1, "FN", 1, false);
        snprintf(buf, sizeof(buf), "CPU %d%%%s", (int)(cpu_ / 10), usb_ ? " USB" : "");
        c.textRight(126, 1, buf, 1, false);
        snprintf(buf, sizeof(buf), "K1/K2 %s", synth::preset(preset_).name);
        c.text(0, 11, buf);
        snprintf(buf, sizeof(buf), "K3 %s K4 %s", kModeShort[(int)mode_], kArpNames[(int)arpPattern_]);
        c.text(0, 20, buf);
        snprintf(buf, sizeof(buf), "K5 BASS:%s K6 VL:%s", bass_ ? "ON" : "--", voiceLeading_ ? "ON" : "--");
        c.text(0, 29, buf);
        snprintf(buf, sizeof(buf), "K7 LATCH:%s", latch_ ? "ON" : "--");
        c.text(0, 38, buf);
        c.text(0, 47, "JOY<>KEY ^vOCT");
        c.text(0, 56, "SW:MAJ/MIN tap:STOP");
        return;
    }

    // Nagłówek
    c.fillRect(0, 0, 128, 9);
    snprintf(buf, sizeof(buf), "%s %s  O%d", chords::keyName(key_), minor_ ? "min" : "maj", octave_);
    c.text(2, 1, buf, 1, false);
    snprintf(buf, sizeof(buf), "%s%s%s", latch_ ? "L " : "", bass_ ? "B " : "", kModeShort[(int)mode_]);
    c.textRight(126, 1, buf, 1, false);

    // Akord
    if (degree_ >= 0 && voicingCount_ > 0) {
        c.text(0, 13, chord_.name, 2);
        c.textRight(127, 13, chords::romanNumeral(minor_, degree_));
        int x = 0;
        buf[0] = 0;
        char nn[6];
        if (bassNote_ >= 0) {
            chords::noteName(bassNote_, nn);
            x = c.text(x, 32, nn);
            x = c.text(x, 32, "|");
        }
        for (int i = 0; i < voicingCount_; ++i) {
            chords::noteName(voicing_[i], nn);
            x = c.text(x + 2, 32, nn);
        }
    } else {
        // Ściągawka: który przycisk gra jaki akord w tej tonacji (z aktualnym kolorem joysticka).
        for (int d = 0; d < 7; ++d) {
            const chords::Chord ch = chords::build(key_, minor_, d, mod_);
            // Długie nazwy (np. "F#m7b5") bez numeru, żeby nie nachodziły na sąsiada.
            if (std::strlen(ch.name) <= 4)
                snprintf(buf, sizeof(buf), "%d%s", d + 1, ch.name);
            else
                snprintf(buf, sizeof(buf), "%s", ch.name);
            c.text((d % 4) * 32, d < 4 ? 13 : 23, buf);
        }
    }
    if (mod_ != chords::kNone && degree_ >= 0) c.textRight(127, 22, chords::modLabel(mod_));

    // Brzmienie + aktywne głosy
    snprintf(buf, sizeof(buf), "%d %s", preset_ + 1, synth::preset(preset_).name);
    c.text(0, 41, buf);
    for (int i = 0; i < 10; ++i) {
        if (voiceMask_ & (1u << i))
            c.fillRect(98 + i * 3, 43, 2, 4);
        else
            c.pixel(98 + i * 3, 46);
    }
    c.hline(0, 50, 128);

    // Potencjometry
    const synth::PotPage& pg = synth::potPage(potPage_);
    for (int k = 0; k < 2; ++k) {
        const int id = k == 0 ? pg.a : pg.b;
        const int x0 = k == 0 ? 0 : 66;
        c.text(x0, 52, synth::paramInfo(id).name);
        const float v = params_[id];
        c.rect(x0 + 38, 53, 24, 6);
        c.fillRect(x0 + 39, 54, (int)(v * 22.f + 0.5f), 4);
        if (!potPicked_[k] && potPos_[k] >= 0.f) {  // pozycja gałki, gdy jeszcze nie złapała
            const int px = x0 + 38 + (int)(potPos_[k] * 23.f);
            c.vline(px, 60, 4);
        }
    }

    // Wyskakujące okienko
    if ((int32_t)(popupUntil_ - nowMs) > 0) {
        const int scale = Canvas::textWidth(popup_, 2) <= 120 ? 2 : 1;
        const int h = scale == 2 ? 22 : 15;
        c.fillRect(2, 18, 124, h, false);
        c.rect(2, 18, 124, h);
        c.textCenter(18 + (h - 7 * scale) / 2, popup_, scale);
    }
}

}  // namespace ui
