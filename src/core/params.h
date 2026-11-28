// Parametry brzmienia (wszystkie znormalizowane 0..1) i ich mapowanie na jednostki fizyczne.
#pragma once
#include <cstdint>

namespace synth {

enum ParamId : uint8_t {
    kCutoff,      // jasność (filtr)
    kResonance,   // rezonans filtra
    kFilterEnv,   // ile obwiednia otwiera filtr
    kAttack,
    kDecay,
    kSustain,
    kRelease,
    kTimbre,      // VA: rozstrojenie oscylatorów, FM: "ostrość" (indeks modulacji)
    kChorus,
    kReverb,
    kDelayMix,
    kDelayTime,
    kSpeed,       // tempo arpeggio / szybkość strum (obsługiwane w UI)
    kVolume,
    kParamCount
};

struct ParamInfo {
    const char* name;   // max 6 znaków (ekran)
    uint8_t cc;         // numer MIDI CC
};

const ParamInfo& paramInfo(int id);
int paramForCC(uint8_t cc);  // -1 gdy brak

// Strony potencjometrów (klik joysticka przełącza).
struct PotPage {
    const char* name;
    uint8_t a, b;
};
constexpr int kPotPageCount = 7;
const PotPage& potPage(int i);

namespace map {
float cutoffOct(float v);    // log2(Hz)
float resonanceK(float v);   // tłumienie SVF (2 = brak rezonansu)
float filterEnvOct(float v);
float attackSec(float v);
float decaySec(float v);     // także release
float delaySec(float v);
float arpStepSec(float v);
float strumSec(float v);
float volumeGain(float v);
}  // namespace map

// Tekst wartości do wyświetlenia (np. "1.2kHz", "350ms", "45%").
void formatParam(int id, float v, char* buf, int n);

}  // namespace synth
