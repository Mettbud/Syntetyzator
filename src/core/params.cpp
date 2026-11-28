#include "params.h"

#include <cmath>
#include <cstdio>

namespace synth {
namespace {

const ParamInfo kInfo[kParamCount] = {
    {"CUTOFF", 74}, {"RESO", 71},  {"F.ENV", 79},  {"ATTACK", 73}, {"DECAY", 75},
    {"SUSTN", 70},  {"RELEAS", 72}, {"TIMBRE", 76}, {"CHORUS", 93}, {"REVERB", 91},
    {"DELAY", 92},  {"D.TIME", 12}, {"SPEED", 13},  {"VOLUME", 7},
};

const PotPage kPages[kPotPageCount] = {
    {"TONE", kCutoff, kReverb},       {"MOTION", kSpeed, kDelayMix},  {"COLOR", kTimbre, kChorus},
    {"SHAPE", kAttack, kRelease},     {"FILTER", kResonance, kFilterEnv},
    {"AMP", kDecay, kSustain},        {"MASTER", kDelayTime, kVolume},
};

void fmtTime(float s, char* b, int n) {
    if (s < 1.f)
        snprintf(b, n, "%dms", (int)(s * 1000.f + 0.5f));
    else
        snprintf(b, n, "%d.%02ds", (int)s, (int)((s - (int)s) * 100.f));
}

}  // namespace

const ParamInfo& paramInfo(int id) { return kInfo[id]; }

int paramForCC(uint8_t cc) {
    for (int i = 0; i < kParamCount; ++i)
        if (kInfo[i].cc == cc) return i;
    return -1;
}

const PotPage& potPage(int i) { return kPages[i]; }

namespace map {
float cutoffOct(float v) { return 4.907f + v * 9.229f; }  // 30 Hz .. 18 kHz
float resonanceK(float v) { return 2.f - 1.9f * v; }
float filterEnvOct(float v) { return v * 6.f; }
float attackSec(float v) { return 0.001f * std::pow(3000.f, v); }  // 1 ms .. 3 s
float decaySec(float v) { return 0.01f * std::pow(1000.f, v); }    // 10 ms .. 10 s
float delaySec(float v) { return 0.05f * std::pow(13.f, v); }      // 50 .. 650 ms
float arpStepSec(float v) { return 0.5f * std::pow(0.08f, v); }    // 500 .. 40 ms
float strumSec(float v) { return 0.12f * std::pow(0.08f, v); }     // 120 .. 10 ms
float volumeGain(float v) { return v * v; }
}  // namespace map

void formatParam(int id, float v, char* b, int n) {
    switch (id) {
        case kCutoff: {
            int hz = (int)std::exp2(map::cutoffOct(v));
            if (hz < 1000)
                snprintf(b, n, "%dHz", hz);
            else
                snprintf(b, n, "%d.%dk", hz / 1000, (hz % 1000) / 100);
            break;
        }
        case kAttack: fmtTime(map::attackSec(v), b, n); break;
        case kDecay:
        case kRelease: fmtTime(map::decaySec(v), b, n); break;
        case kDelayTime: fmtTime(map::delaySec(v), b, n); break;
        case kSpeed: snprintf(b, n, "%dbpm", (int)(15.f / map::arpStepSec(v) + 0.5f)); break;
        default: snprintf(b, n, "%d%%", (int)(v * 100.f + 0.5f)); break;
    }
}

}  // namespace synth
