// Brzmienia fabryczne.
#pragma once
#include <cstdint>

#include "params.h"

namespace synth {

enum class Engine : uint8_t { VA, FM };
enum Wave : uint8_t { kSaw, kSquare, kPulse, kTri, kSine, kWaveCount };

struct Preset {
    const char* name;
    Engine engine;
    uint8_t wave;        // VA: kształt fali
    float fmRatio;       // FM: stosunek częstotliwości modulatora
    float fmDecaySec;    // FM: jak szybko gaśnie "atak" barwy
    float fmSustain;     // FM: poziom barwy po wybrzmieniu (0..1)
    float params[kParamCount];
};

constexpr int kPresetCount = 8;
const Preset& preset(int i);

}  // namespace synth
