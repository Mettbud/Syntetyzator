// Silnik syntezy: 10 głosów (VA: 2 oscylatory PolyBLEP + filtr SVF, albo FM 2-op),
// efekty: chorus (styl Juno), delay ping-pong, reverb FDN. Przenośny C++ (działa też na PC).
#pragma once
#include <cstdint>

#include "dsp.h"
#include "events.h"
#include "params.h"
#include "presets.h"

namespace synth {

constexpr int kMaxVoices = 10;
constexpr int kBlock = 32;  // parametry sterujące liczone co 32 próbki

class Synth {
public:
    void init(float sampleRate);
    void handleEvent(const Event& e);
    // Stereo int16 przeplatane; frames musi być wielokrotnością kBlock.
    void render(int16_t* stereo, int frames);
    uint32_t activeVoiceMask() const { return voiceMask_; }

private:
    struct Env {
        enum : uint8_t { kIdle, kAttack, kDecay, kRelease };
        struct Coefs {
            float att, dec, sus, rel;
        };
        uint8_t stage = kIdle;
        float level = 0.f;
        void gateOn() { stage = kAttack; }
        void gateOff() {
            if (stage != kIdle) stage = kRelease;
        }
        inline float tick(const Coefs& c) {
            switch (stage) {
                case kAttack:
                    level += c.att * (1.25f - level);
                    if (level >= 1.f) {
                        level = 1.f;
                        stage = kDecay;
                    }
                    break;
                case kDecay:
                    level += c.dec * (c.sus - level);
                    if (c.sus < 1e-4f && level < 1e-4f) {
                        level = 0.f;
                        stage = kIdle;
                    }
                    break;
                case kRelease:
                    level -= c.rel * level;
                    if (level < 1e-4f) {
                        level = 0.f;
                        stage = kIdle;
                    }
                    break;
                default: break;
            }
            return level;
        }
    };

    struct Voice {
        int note = -1;
        bool gate = false;      // klawisz trzymany
        bool pedal = false;     // podtrzymany pedałem
        uint32_t age = 0;
        float vel = 0.f, gain = 0.f, drift = 0.f;
        float ph1 = 0.f, ph2 = 0.f, phM = 0.f;
        float ic1 = 0.f, ic2 = 0.f;
        float a1 = 0.f, a2 = 0.f, a3 = 0.f;
        float modEnv = 0.f, fmIdx = 0.f;
        bool fresh = true;
        float panL = 0.7f, panR = 0.7f;
        Env amp, fenv;
        bool active() const { return amp.stage != Env::kIdle; }
    };

    struct VoiceCtx {
        float inc, invInc, inc2, invInc2, incM;
        float na1, na2, na3;
        float fmIdx;
        float* L;
        float* R;
    };

    void noteOn(int note, int vel);
    void noteOff(int note);
    void setParam(int id, float v);
    void loadPreset(int idx);
    void renderBlock(int16_t* out);
    void renderVoice(Voice& v, float* L, float* R);
    template <int K>
    __attribute__((always_inline)) inline void voiceLoop(Voice& v, const VoiceCtx& c);  // wklejane do renderVoice (RAM)
    void effects(float* L, float* R, int16_t* out);

    float fs_ = 48000.f, invFs_ = 1.f / 48000.f;
    float params_[kParamCount] = {};
    Engine engine_ = Engine::VA;
    uint8_t wave_ = kSaw;
    float fmRatio_ = 1.f, fmDecayCoef_ = 0.1f, fmSustain_ = 0.f, fmIndex_ = 1.f;
    float detuneRatio_ = 1.f;

    // Wartości docelowe i wygładzone
    float cutoffOctT_ = 10.f, cutoffOct_ = 10.f;
    float resoKT_ = 2.f, resoK_ = 2.f;
    float fenvOct_ = 0.f;
    Env::Coefs ampC_{}, fenvC_{};
    float bend_ = 0.f;
    bool pedal_ = false;
    float volT_ = 0.5f, vol_ = 0.5f;

    Voice voices_[kMaxVoices];
    uint32_t ageCounter_ = 0;
    uint32_t voiceMask_ = 0;
    uint32_t rng_ = 0x1234567u;

    // --- Chorus
    static constexpr int kChorusSize = 2048;
    static float chBuf_[kChorusSize];
    int chW_ = 0;
    float chPh_ = 0.f, chInc_ = 0.f, chMix_ = 0.f;

    // --- Delay ping-pong (int16, by oszczędzić RAM)
    static constexpr int kDelaySize = 32768;
    static int16_t dlL_[kDelaySize];
    static int16_t dlR_[kDelaySize];
    int dlW_ = 0;
    float dlTime_ = 0.f, dlTimeT_ = 0.f, dlMix_ = 0.f, dlFb_ = 0.f, dlLpL_ = 0.f, dlLpR_ = 0.f;

    // --- Reverb FDN 4x4
    static constexpr int kRevLen[4] = {2423, 2791, 3109, 3449};
    static constexpr int kApLen[2] = {241, 337};
    // Duże bufory jako statyczne (sekcja .bss - nie zajmują flasha). Jedna instancja Synth.
    static float rev0_[2423], rev1_[2791], rev2_[3109], rev3_[3449];
    static float ap0_[241], ap1_[337];
    int revIdx_[4] = {}, apIdx_[2] = {};
    float revLp_[4] = {};
    float revFb_ = 0.8f, revWet_ = 0.f;
};

}  // namespace synth
