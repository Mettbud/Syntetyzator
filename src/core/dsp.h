// Podstawowe klocki DSP (przenośne, tylko float).
#pragma once
#include <cmath>
#include <cstdint>

#if defined(SYNTH_ON_PICO)
#define SYNTH_HOT __attribute__((section(".time_critical.synth")))
#else
#define SYNTH_HOT
#endif

namespace dsp {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float clamp(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

// Miękkie przesterowanie ~tanh (dokładne na krańcach: ±3 -> ±1).
inline float softClip(float x) {
    if (x > 3.f) return 1.f;
    if (x < -3.f) return -1.f;
    const float x2 = x * x;
    return x * (27.f + x2) / (27.f + 9.f * x2);
}

// PolyBLEP - wygładza skoki fali piłokształtnej/prostokątnej (mniej aliasingu).
inline float polyBlep(float t, float dt, float invDt) {
    if (t < dt) {
        t *= invDt;
        return t + t - t * t - 1.f;
    }
    if (t > 1.f - dt) {
        t = (t - 1.f) * invDt;
        return t * t + t + t + 1.f;
    }
    return 0.f;
}

// sin(2*pi*ph) dla ph w [0,1), przybliżenie paraboliczne (błąd < 0.1%).
inline float sinPhase(float ph) {
    const float x = ph * 2.f - 1.f;
    float y = 4.f * x * (1.f - std::fabs(x));
    y = 0.225f * (y * std::fabs(y) - y) + y;
    return -y;
}

// Prosty generator szumu (xorshift32) -> [-1, 1).
struct Noise {
    uint32_t s = 22222u;
    inline float next() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return (float)(int32_t)s * (1.f / 2147483648.f);
    }
};

// Współczynnik filtra jednobiegunowego dla stałej czasowej `sec`.
inline float onePole(float sec, float rate) {
    if (sec <= 0.f) return 1.f;
    return 1.f - std::exp(-1.f / (sec * rate));
}

inline float midiToHz(float note) { return 440.f * std::exp2((note - 69.f) * (1.f / 12.f)); }

}  // namespace dsp
