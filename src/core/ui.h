// Logika gry (akordy, tryby CHORD/STRUM/ARP, bas, latch) i ekran.
// Przenośna - nie zależy od sprzętu Pico (można testować na PC).
#pragma once
#include <cstdint>

#include "canvas.h"
#include "chords.h"
#include "events.h"
#include "params.h"

namespace ui {

struct Output {
    virtual void toSynth(const synth::Event& e) = 0;
    virtual void midiOut(uint8_t status, uint8_t d1, uint8_t d2) = 0;
    virtual ~Output() = default;
};

enum class PlayMode : uint8_t { Chord, Strum, Arp, Count };
enum class ArpPattern : uint8_t { Up, Down, UpDown, Random, Count };

class Ui {
public:
    static constexpr int kFnButton = 7;  // K8

    explicit Ui(Output& out) : out_(out) {}
    void init(uint32_t nowMs);

    void onButton(int idx, bool down, uint32_t nowMs);
    void onJoySwitch(bool down, uint32_t nowMs);
    void onJoystick(float x, float y, uint32_t nowMs);
    void onPot(int idx, float v, uint32_t nowMs);
    void onMidiCC(uint8_t cc, uint8_t value, uint32_t nowMs);
    void tick(uint32_t nowMs);  // co ~1 ms: strum i arpeggio

    void setStatus(uint32_t cpuPermille, uint32_t underruns, bool usb, uint32_t voiceMask);
    void draw(Canvas& c, uint32_t nowMs) const;

private:
    void setParam(int id, float v);
    void selectPreset(int idx, uint32_t nowMs);
    void updateChord(bool retrigger, uint32_t nowMs);
    void stopAll();
    void noteOn(int note, int vel);
    void noteOff(int note);
    void setSounding(const int* notes, int n, bool retrigger, uint32_t nowMs);
    void popup(uint32_t nowMs, const char* fmt, ...);
    int velocity();
    uint32_t rand();
    int centerNote() const { return 12 * (octave_ + 1) + key_; }

    Output& out_;
    float params_[synth::kParamCount] = {};
    int preset_ = 0;

    // Harmonia
    int key_ = 0;
    bool minor_ = false;
    int octave_ = 4;
    bool bass_ = true;
    bool voiceLeading_ = true;
    bool latch_ = false;
    PlayMode mode_ = PlayMode::Chord;
    ArpPattern arpPattern_ = ArpPattern::Up;

    // Przyciski
    int held_[7] = {};
    int heldCount_ = 0;
    int degree_ = -1;  // aktualnie grany stopień (-1 = nic)
    bool fnDown_ = false, fnUsed_ = false;
    bool swDown_ = false, swUsedWithFn_ = false;

    // Joystick
    chords::Mod mod_ = chords::kNone;
    int joySector_ = -1;
    float joyX_ = 0.f, joyY_ = 0.f;

    // Aktualny akord
    chords::Chord chord_;
    int voicing_[6] = {};
    int voicingCount_ = 0;
    int prevVoicing_[6] = {};
    int prevCount_ = 0;
    int bassNote_ = -1;

    // Dźwięki wysłane do syntezatora
    bool sounding_[128] = {};
    struct Pending {
        int note;
        uint32_t at;
    };
    Pending pending_[8] = {};
    int pendingCount_ = 0;

    // Arpeggio
    int arpIdx_ = 0, arpDir_ = 1, arpNote_ = -1;
    uint32_t arpNext_ = 0, arpOff_ = 0;

    // Potencjometry
    int potPage_ = 0;
    float potPos_[2] = {-1.f, -1.f};
    bool potPicked_[2] = {false, false};

    // Status / ekran
    char popup_[24] = {};
    uint32_t popupUntil_ = 0;
    uint32_t cpu_ = 0, underruns_ = 0, voiceMask_ = 0;
    bool usb_ = false;
    uint32_t rng_ = 0xC0FFEEu;
};

}  // namespace ui
