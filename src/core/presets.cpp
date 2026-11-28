#include "presets.h"

namespace synth {
namespace {

// Kolejność parametrów:
//  CUTOFF RESO  F.ENV ATTACK DECAY SUSTN RELEAS TIMBRE CHORUS REVERB DELAY D.TIME SPEED VOLUME
const Preset kPresets[kPresetCount] = {
    {"DREAM PAD", Engine::VA, kSaw, 1.f, 1.f, 0.f,
     {0.52f, 0.15f, 0.15f, 0.62f, 0.70f, 0.85f, 0.62f, 0.45f, 0.60f, 0.55f, 0.18f, 0.62f, 0.45f, 0.72f}},
    {"JUNO POLY", Engine::VA, kPulse, 1.f, 1.f, 0.f,
     {0.48f, 0.30f, 0.45f, 0.05f, 0.55f, 0.55f, 0.42f, 0.25f, 0.85f, 0.30f, 0.12f, 0.55f, 0.50f, 0.72f}},
    {"E-PIANO", Engine::FM, kSine, 1.f, 0.45f, 0.08f,
     {0.80f, 0.05f, 0.10f, 0.00f, 0.78f, 0.00f, 0.40f, 0.35f, 0.45f, 0.30f, 0.10f, 0.50f, 0.50f, 0.78f}},
    {"GLASS BELL", Engine::FM, kSine, 3.5f, 1.6f, 0.05f,
     {0.90f, 0.05f, 0.00f, 0.00f, 0.80f, 0.00f, 0.62f, 0.45f, 0.30f, 0.55f, 0.30f, 0.60f, 0.55f, 0.70f}},
    {"STRINGS", Engine::VA, kSaw, 1.f, 1.f, 0.f,
     {0.50f, 0.10f, 0.10f, 0.72f, 0.70f, 0.90f, 0.66f, 0.60f, 0.75f, 0.55f, 0.08f, 0.55f, 0.40f, 0.70f}},
    {"ORGAN", Engine::FM, kSine, 2.f, 0.2f, 0.85f,
     {0.85f, 0.00f, 0.00f, 0.08f, 0.50f, 1.00f, 0.25f, 0.18f, 0.80f, 0.30f, 0.00f, 0.50f, 0.50f, 0.66f}},
    {"PLUCK", Engine::VA, kSaw, 1.f, 1.f, 0.f,
     {0.34f, 0.35f, 0.62f, 0.00f, 0.45f, 0.00f, 0.45f, 0.20f, 0.40f, 0.40f, 0.35f, 0.58f, 0.62f, 0.90f}},
    {"SOFT TRI", Engine::VA, kTri, 1.f, 1.f, 0.f,
     {0.70f, 0.10f, 0.05f, 0.40f, 0.65f, 0.80f, 0.58f, 0.35f, 0.55f, 0.65f, 0.25f, 0.65f, 0.45f, 0.80f}},
};

}  // namespace

const Preset& preset(int i) {
    if (i < 0 || i >= kPresetCount) i = 0;
    return kPresets[i];
}

}  // namespace synth
