#include "synth.h"

#include <cmath>
#include <cstring>

#include "dsp.h"

namespace synth {
namespace {

constexpr float kVoiceGain = 0.42f;
constexpr float kKeyTrack = 0.4f;               // filtr podąża za wysokością (oktawy/oktawę)
constexpr float kPan[kMaxVoices] = {-0.30f, 0.30f, -0.12f, 0.12f, -0.45f,
                                    0.45f,  -0.22f, 0.22f, -0.05f, 0.05f};
constexpr float kDelayScale = 16384.f;  // int16 <-> float (zapas x2)
constexpr float kInvBlock = 1.f / kBlock;

inline float wrap01(float x) { return x - (float)(int)x; }  // dla x >= 0

inline int16_t toI16(float x) {
    x = dsp::clamp(x, -1.f, 1.f);
    return (int16_t)(x * 32767.f);
}

// size musi być potęgą 2
inline float readFrac(const float* buf, int size, int w, float d) {
    float pos = (float)(w + size) - d;
    int i = (int)pos;
    const float fr = pos - (float)i;
    const float a = buf[i & (size - 1)];
    const float b = buf[(i + 1) & (size - 1)];
    return a + fr * (b - a);
}

inline float allpass(float* buf, int len, int& idx, float x, float g) {
    const float d = buf[idx];
    const float y = d - g * x;
    buf[idx] = x + g * y;
    if (++idx >= len) idx = 0;
    return y;
}

// Kształty fal (K = Wave) z PolyBLEP.
template <int K>
inline float osc(float ph, float dt, float inv) {
    if constexpr (K == kSaw) {
        return 2.f * ph - 1.f - dsp::polyBlep(ph, dt, inv);
    } else if constexpr (K == kSquare) {
        float s = ph < 0.5f ? 1.f : -1.f;
        s += dsp::polyBlep(ph, dt, inv);
        float t = ph + 0.5f;
        if (t >= 1.f) t -= 1.f;
        return s - dsp::polyBlep(t, dt, inv);
    } else if constexpr (K == kPulse) {  // 25%
        float s = ph < 0.25f ? 1.f : -1.f;
        s += dsp::polyBlep(ph, dt, inv);
        float t = ph + 0.75f;
        if (t >= 1.f) t -= 1.f;
        return s - dsp::polyBlep(t, dt, inv) + 0.5f;
    } else if constexpr (K == kTri) {
        return 4.f * std::fabs(ph - 0.5f) - 1.f;
    } else {
        return dsp::sinPhase(ph);
    }
}

constexpr int kFmKind = 100;

}  // namespace

constexpr int Synth::kRevLen[4];
constexpr int Synth::kApLen[2];
float Synth::chBuf_[Synth::kChorusSize];
int16_t Synth::dlL_[Synth::kDelaySize];
int16_t Synth::dlR_[Synth::kDelaySize];
float Synth::rev0_[2423], Synth::rev1_[2791], Synth::rev2_[3109], Synth::rev3_[3449];
float Synth::ap0_[241], Synth::ap1_[337];

void Synth::init(float sampleRate) {
    fs_ = sampleRate;
    invFs_ = 1.f / sampleRate;
    for (int i = 0; i < kMaxVoices; ++i) {
        voices_[i] = Voice{};
        const float ang = (kPan[i] + 1.f) * (dsp::kPi * 0.25f);
        voices_[i].panL = std::cos(ang);
        voices_[i].panR = std::sin(ang);
    }
    std::memset(chBuf_, 0, sizeof(chBuf_));
    std::memset(dlL_, 0, sizeof(dlL_));
    std::memset(dlR_, 0, sizeof(dlR_));
    std::memset(rev0_, 0, sizeof(rev0_));
    std::memset(rev1_, 0, sizeof(rev1_));
    std::memset(rev2_, 0, sizeof(rev2_));
    std::memset(rev3_, 0, sizeof(rev3_));
    std::memset(ap0_, 0, sizeof(ap0_));
    std::memset(ap1_, 0, sizeof(ap1_));
    chInc_ = 0.55f * invFs_;
    loadPreset(0);
    cutoffOct_ = cutoffOctT_;
    resoK_ = resoKT_;
    vol_ = volT_;
    dlTime_ = dlTimeT_;
}

void Synth::loadPreset(int idx) {
    const Preset& p = preset(idx);
    engine_ = p.engine;
    wave_ = p.wave;
    fmRatio_ = p.fmRatio;
    fmSustain_ = p.fmSustain;
    fmDecayCoef_ = dsp::onePole(p.fmDecaySec / 4.6f, fs_ / kBlock);
    for (int i = 0; i < kParamCount; ++i) setParam(i, p.params[i]);
}

void Synth::setParam(int id, float v) {
    if (id < 0 || id >= kParamCount) return;
    v = dsp::clamp(v, 0.f, 1.f);
    params_[id] = v;
    const float blockRate = fs_ / kBlock;
    switch (id) {
        case kCutoff: cutoffOctT_ = map::cutoffOct(v); break;
        case kResonance: resoKT_ = map::resonanceK(v); break;
        case kFilterEnv: fenvOct_ = map::filterEnvOct(v); break;
        case kAttack: {
            const float t = map::attackSec(v);
            ampC_.att = dsp::onePole(t / 1.609f, fs_);
            fenvC_.att = dsp::onePole(t / 1.609f, blockRate);
            break;
        }
        case kDecay: {
            const float t = map::decaySec(v);
            ampC_.dec = dsp::onePole(t / 6.9f, fs_);
            fenvC_.dec = dsp::onePole(t / 6.9f, blockRate);
            break;
        }
        case kSustain:
            ampC_.sus = v;
            fenvC_.sus = 0.f;
            break;
        case kRelease: {
            const float t = map::decaySec(v);
            ampC_.rel = dsp::onePole(t / 6.9f, fs_);
            fenvC_.rel = dsp::onePole(t / 6.9f, blockRate);
            break;
        }
        case kTimbre:
            detuneRatio_ = std::exp2((v * v * 40.f) / 1200.f);
            fmIndex_ = v * 6.f;
            break;
        case kChorus: chMix_ = v; break;
        case kReverb:
            revWet_ = v * 0.55f;
            revFb_ = 0.78f + 0.17f * v;
            break;
        case kDelayMix:
            dlMix_ = v * 0.6f;
            dlFb_ = 0.25f + 0.45f * v;
            break;
        case kDelayTime:
            dlTimeT_ = dsp::clamp(map::delaySec(v) * fs_, 64.f, (float)(kDelaySize - 4));
            break;
        case kVolume: volT_ = map::volumeGain(v); break;
        default: break;
    }
}

void Synth::handleEvent(const Event& e) {
    switch (e.type) {
        case EvType::NoteOn: noteOn(e.a, e.b); break;
        case EvType::NoteOff: noteOff(e.a); break;
        case EvType::Param: setParam(e.a, e.value); break;
        case EvType::Preset: loadPreset(e.a); break;
        case EvType::PitchBend: bend_ = e.value; break;
        case EvType::Sustain:
            pedal_ = e.b != 0;
            if (!pedal_)
                for (auto& v : voices_)
                    if (v.pedal) {
                        v.pedal = false;
                        v.amp.gateOff();
                        v.fenv.gateOff();
                    }
            break;
        case EvType::AllNotesOff:
            pedal_ = false;
            for (auto& v : voices_) {
                v.gate = v.pedal = false;
                v.amp.gateOff();
                v.fenv.gateOff();
            }
            break;
    }
}

void Synth::noteOn(int note, int vel) {
    if (vel == 0) {
        noteOff(note);
        return;
    }
    // 1) ten sam dźwięk już gra -> użyj tego głosu (bez trzasku)
    Voice* v = nullptr;
    for (auto& c : voices_)
        if (c.active() && c.note == note) v = &c;
    // 2) wolny głos
    if (!v)
        for (auto& c : voices_)
            if (!c.active()) {
                v = &c;
                break;
            }
    // 3) najcichszy zwolniony głos, 4) najstarszy trzymany
    if (!v) {
        float best = 2.f;
        for (auto& c : voices_)
            if (!c.gate && !c.pedal && c.amp.level < best) {
                best = c.amp.level;
                v = &c;
            }
    }
    if (!v) {
        uint32_t oldest = UINT32_MAX;
        for (auto& c : voices_)
            if (c.age < oldest) {
                oldest = c.age;
                v = &c;
            }
    }

    if (!v->active()) {
        v->ic1 = v->ic2 = 0.f;
        v->fresh = true;
        v->amp.level = 0.f;
        v->fenv.level = 0.f;
        // losowa faza = naturalniejsze współbrzmienie oscylatorów
        rng_ ^= rng_ << 13;
        rng_ ^= rng_ >> 17;
        rng_ ^= rng_ << 5;
        v->ph1 = (float)(rng_ & 0xFFFF) / 65536.f;
        v->ph2 = (float)((rng_ >> 16) & 0xFFFF) / 65536.f;
        v->phM = 0.f;
    }
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    v->drift = ((float)(rng_ & 0xFF) / 255.f - 0.5f) * 0.06f;  // ±3 centy "analogowego" rozstrojenia
    v->note = note;
    v->vel = (float)vel / 127.f;
    v->gain = kVoiceGain * (0.45f + 0.55f * v->vel);
    v->gate = true;
    v->pedal = false;
    v->age = ++ageCounter_;
    v->modEnv = 1.f;
    v->amp.gateOn();
    v->fenv.gateOn();
}

void Synth::noteOff(int note) {
    for (auto& v : voices_) {
        if (v.note != note || !v.gate) continue;
        v.gate = false;
        if (pedal_) {
            v.pedal = true;
        } else {
            v.amp.gateOff();
            v.fenv.gateOff();
        }
    }
}

void Synth::render(int16_t* out, int frames) {
    for (int i = 0; i < frames; i += kBlock) renderBlock(out + 2 * i);
}

SYNTH_HOT void Synth::renderBlock(int16_t* out) {
    float L[kBlock], R[kBlock];
    std::memset(L, 0, sizeof(L));
    std::memset(R, 0, sizeof(R));

    cutoffOct_ += 0.3f * (cutoffOctT_ - cutoffOct_);
    resoK_ += 0.3f * (resoKT_ - resoK_);

    uint32_t mask = 0;
    for (int i = 0; i < kMaxVoices; ++i) {
        Voice& v = voices_[i];
        if (!v.active()) continue;
        renderVoice(v, L, R);
        if (v.active()) mask |= 1u << i;
    }
    voiceMask_ = mask;
    effects(L, R, out);
}

SYNTH_HOT void Synth::renderVoice(Voice& v, float* L, float* R) {
    const float pitch = (float)v.note + bend_ + v.drift;
    const float inc = dsp::clamp(dsp::midiToHz(pitch) * invFs_, 1e-5f, 0.45f);

    v.fenv.tick(fenvC_);
    float oct = cutoffOct_ + fenvOct_ * v.fenv.level + kKeyTrack * (pitch - 60.f) * (1.f / 12.f) +
                (v.vel - 0.75f) * 1.2f;
    const float fc = dsp::clamp(std::exp2(oct), 20.f, 0.45f * fs_);
    const float g = std::tan(dsp::kPi * fc * invFs_);
    const float k = resoK_;
    VoiceCtx c;
    c.na1 = 1.f / (1.f + g * (g + k));
    c.na2 = g * c.na1;
    c.na3 = g * c.na2;
    if (v.fresh) {
        v.a1 = c.na1;
        v.a2 = c.na2;
        v.a3 = c.na3;
        v.fresh = false;
    }
    c.inc = inc;
    c.invInc = 1.f / inc;
    c.inc2 = dsp::clamp(inc * detuneRatio_, 1e-5f, 0.45f);
    c.invInc2 = 1.f / c.inc2;
    c.incM = inc * fmRatio_;
    v.modEnv += fmDecayCoef_ * (fmSustain_ - v.modEnv);
    c.fmIdx = fmIndex_ * v.modEnv * (0.4f + 0.6f * v.vel) * (1.f / dsp::kTwoPi);
    c.L = L;
    c.R = R;

    if (engine_ == Engine::FM) {
        voiceLoop<kFmKind>(v, c);
    } else {
        switch (wave_) {
            case kSaw: voiceLoop<kSaw>(v, c); break;
            case kSquare: voiceLoop<kSquare>(v, c); break;
            case kPulse: voiceLoop<kPulse>(v, c); break;
            case kTri: voiceLoop<kTri>(v, c); break;
            default: voiceLoop<kSine>(v, c); break;
        }
    }
    if (!v.active()) {
        v.note = -1;
        v.gate = v.pedal = false;
    }
}

template <int K>
inline void Synth::voiceLoop(Voice& v, const VoiceCtx& c) {
    float ph1 = v.ph1, ph2 = v.ph2, phM = v.phM;
    float ic1 = v.ic1, ic2 = v.ic2;
    float a1 = v.a1, a2 = v.a2, a3 = v.a3;
    const float da1 = (c.na1 - a1) * kInvBlock;
    const float da2 = (c.na2 - a2) * kInvBlock;
    const float da3 = (c.na3 - a3) * kInvBlock;
    float idx = v.fmIdx;
    const float dIdx = (c.fmIdx - idx) * kInvBlock;
    const float gL = v.gain * v.panL, gR = v.gain * v.panR;
    Env& amp = v.amp;
    const Env::Coefs ac = ampC_;

    for (int i = 0; i < kBlock; ++i) {
        float s;
        if constexpr (K == kFmKind) {
            const float m = dsp::sinPhase(phM);
            phM += c.incM;
            phM -= (float)(int)phM;
            idx += dIdx;
            float p = ph1 + idx * m + 4.f;  // +4: faza zawsze dodatnia
            s = dsp::sinPhase(wrap01(p));
            ph1 += c.inc;
            if (ph1 >= 1.f) ph1 -= 1.f;
        } else {
            s = osc<K>(ph1, c.inc, c.invInc) + osc<K>(ph2, c.inc2, c.invInc2);
            s *= 0.6f;
            ph1 += c.inc;
            if (ph1 >= 1.f) ph1 -= 1.f;
            ph2 += c.inc2;
            if (ph2 >= 1.f) ph2 -= 1.f;
        }
        // Filtr SVF (Cytomic / A. Simper), dolnoprzepustowy 12 dB/okt.
        a1 += da1;
        a2 += da2;
        a3 += da3;
        const float v3 = s - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1;
        ic2 = 2.f * v2 - ic2;

        const float o = v2 * amp.tick(ac);
        c.L[i] += o * gL;
        c.R[i] += o * gR;
    }
    v.ph1 = ph1;
    v.ph2 = ph2;
    v.phM = phM;
    v.ic1 = ic1;
    v.ic2 = ic2;
    v.a1 = c.na1;
    v.a2 = c.na2;
    v.a3 = c.na3;
    v.fmIdx = c.fmIdx;
}

SYNTH_HOT void Synth::effects(float* L, float* R, int16_t* out) {
    float* rev[4] = {rev0_, rev1_, rev2_, rev3_};
    const float chBase = 0.0070f * fs_, chDepth = 0.0025f * fs_;
    const float chWet = chMix_ * 0.75f, chDry = 1.f - chMix_ * 0.3f;

    for (int i = 0; i < kBlock; ++i) {
        float l = L[i], r = R[i];

        // --- Chorus: 2 linie opóźniające modulowane trójkątem w przeciwfazie
        chBuf_[chW_] = 0.5f * (l + r);
        chPh_ += chInc_;
        if (chPh_ >= 1.f) chPh_ -= 1.f;
        const float tri = 4.f * std::fabs(chPh_ - 0.5f) - 1.f;
        const float cA = readFrac(chBuf_, kChorusSize, chW_, chBase + chDepth * tri);
        const float cB = readFrac(chBuf_, kChorusSize, chW_, chBase - chDepth * tri);
        if (++chW_ >= kChorusSize) chW_ = 0;
        l = l * chDry + cA * chWet;
        r = r * chDry + cB * chWet;

        // --- Delay ping-pong z tłumieniem w pętli
        dlTime_ += 0.0005f * (dlTimeT_ - dlTime_);
        float pos = (float)(dlW_ + kDelaySize) - dlTime_;
        int i0 = (int)pos;
        const float fr = pos - (float)i0;
        const int j0 = i0 & (kDelaySize - 1), j1 = (i0 + 1) & (kDelaySize - 1);
        const float dl = ((float)dlL_[j0] + fr * (float)(dlL_[j1] - dlL_[j0])) * (1.f / kDelayScale);
        const float dr = ((float)dlR_[j0] + fr * (float)(dlR_[j1] - dlR_[j0])) * (1.f / kDelayScale);
        dlLpL_ += 0.45f * ((0.5f * (l + r) + dr * dlFb_) - dlLpL_);
        dlLpR_ += 0.45f * (dl * dlFb_ - dlLpR_);
        dlL_[dlW_] = (int16_t)dsp::clamp(dlLpL_ * kDelayScale, -32767.f, 32767.f);
        dlR_[dlW_] = (int16_t)dsp::clamp(dlLpR_ * kDelayScale, -32767.f, 32767.f);
        dlW_ = (dlW_ + 1) & (kDelaySize - 1);
        l += dl * dlMix_;
        r += dr * dlMix_;

        // --- Reverb: 2 dyfuzory allpass + sieć FDN 4x4 (macierz Hadamarda)
        float x = 0.5f * (l + r);
        x = allpass(ap0_, kApLen[0], apIdx_[0], x, 0.6f);
        x = allpass(ap1_, kApLen[1], apIdx_[1], x, 0.6f);
        float s[4];
        for (int k = 0; k < 4; ++k) {
            revLp_[k] += 0.55f * (rev[k][revIdx_[k]] - revLp_[k]);
            s[k] = revLp_[k];
        }
        const float h0 = 0.5f * (s[0] + s[1] + s[2] + s[3]);
        const float h1 = 0.5f * (s[0] - s[1] + s[2] - s[3]);
        const float h2 = 0.5f * (s[0] + s[1] - s[2] - s[3]);
        const float h3 = 0.5f * (s[0] - s[1] - s[2] + s[3]);
        const float h[4] = {h0, h1, h2, h3};
        for (int k = 0; k < 4; ++k) {
            rev[k][revIdx_[k]] = x + revFb_ * h[k];
            if (++revIdx_[k] >= kRevLen[k]) revIdx_[k] = 0;
        }
        l += (s[0] + s[2]) * revWet_;
        r += (s[1] + s[3]) * revWet_;

        // --- Wyjście: miękkie przesterowanie + głośność
        vol_ += 0.001f * (volT_ - vol_);
        out[2 * i] = toI16(dsp::softClip(l) * vol_);
        out[2 * i + 1] = toI16(dsp::softClip(r) * vol_);
    }
}

}  // namespace synth
