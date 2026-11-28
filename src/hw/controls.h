// Odczyt przycisków (z debouncingiem), joysticka i potencjometrów.
// scan() wołaj co 1 ms na rdzeniu 0.
#pragma once
#include <cstdint>

namespace controls {

constexpr int kButtonCount = 8;
constexpr uint32_t kJoySwBit = 1u << 8;

void init();
void scan();

uint32_t buttons();  // bity 0..7 = K1..K8, bit 8 = przycisk joysticka (1 = wciśnięty)
float joyX();        // -1..1 (0 = środek, z martwą strefą)
float joyY();        // -1..1 (dodatnie = w górę)
// Zwraca true, jeśli potencjometr się zmienił od ostatniego wywołania (wartość 0..1 w `out`).
bool potChanged(int idx, float& out);

}  // namespace controls
