// Zdarzenia wysyłane z rdzenia 0 (UI/MIDI) do silnika audio na rdzeniu 1.
#pragma once
#include <cstdint>

namespace synth {

enum class EvType : uint8_t { NoteOn, NoteOff, Param, Preset, PitchBend, Sustain, AllNotesOff };

struct Event {
    EvType type = EvType::AllNotesOff;
    uint8_t a = 0;
    uint8_t b = 0;
    float value = 0.f;

    static Event noteOn(uint8_t note, uint8_t vel) { return {EvType::NoteOn, note, vel, 0.f}; }
    static Event noteOff(uint8_t note) { return {EvType::NoteOff, note, 0, 0.f}; }
    static Event param(uint8_t id, float v) { return {EvType::Param, id, 0, v}; }
    static Event preset(uint8_t idx) { return {EvType::Preset, idx, 0, 0.f}; }
    static Event pitchBend(float semis) { return {EvType::PitchBend, 0, 0, semis}; }
    static Event sustain(bool on) { return {EvType::Sustain, 0, (uint8_t)on, 0.f}; }
    static Event allNotesOff() { return {EvType::AllNotesOff, 0, 0, 0.f}; }
};

}  // namespace synth
