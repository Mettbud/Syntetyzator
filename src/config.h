// Konfiguracja sprzętu: piny, częstotliwości, opcje.
// Jeżeli podłączysz coś inaczej niż w poradniku (README.md), zmień TYLKO ten plik.
#pragma once
#include <cstdint>

#include "pico/types.h"

namespace cfg {

// ---------------------------------------------------------------- Zegar / audio
// 230.4 MHz = dokładnie 75 x (48 kHz * 64) -> zegar I2S bez jittera z dzielnika ułamkowego.
// (153600 też działa: 50 x, ale mniej zapasu mocy obliczeniowej)
constexpr uint32_t kSysClockKhz = 230400;
constexpr uint32_t kSampleRate = 48000;
constexpr int kAudioBufferFrames = 64;  // 1.33 ms na bufor, 2 bufory -> ~2.7 ms opóźnienia

// ---------------------------------------------------------------- PCM5102A (I2S)
constexpr uint kPinI2sBck = 16;   // BCK  (bit clock)
constexpr uint kPinI2sLrck = 17;  // LCK  (word select) - MUSI być kPinI2sBck + 1
constexpr uint kPinI2sData = 18;  // DIN
// SCK modułu PCM5102 -> GND (DAC sam generuje zegar z BCK)

// ---------------------------------------------------------------- OLED SSD1306 (I2C)
constexpr uint kPinOledSda = 4;
constexpr uint kPinOledScl = 5;
constexpr uint8_t kOledAddr = 0x3C;
constexpr uint32_t kOledI2cHz = 400000;

// ---------------------------------------------------------------- Przyciski K1..K8
// Przycisk zwiera pin do GND (pin G płytki -> GND Pico). Wewnętrzne pull-upy.
constexpr uint kPinButtons[8] = {6, 7, 8, 9, 10, 11, 12, 13};

// ---------------------------------------------------------------- Joystick
constexpr uint kPinJoySw = 14;    // SW -> GPIO14 (zwiera do GND)
constexpr uint kAdcJoyX = 0;      // VRx -> GPIO26 (ADC0)
constexpr uint kAdcJoyY = 1;      // VRy -> GPIO27 (ADC1)
constexpr bool kJoyInvertX = false;
constexpr bool kJoyInvertY = true;  // na typowym module "w górę" daje mniejsze napięcie

// ---------------------------------------------------------------- Potencjometry
// Pico 2 W ma tylko 3 wejścia ADC (GPIO26..28). Oba potencjometry dzielą ADC2 (GPIO28):
// środkowe nóżki obu potencjometrów -> GPIO28, a skrajne nóżki są zasilane z GPIO
// na zmianę (nieużywany potencjometr "wisi w powietrzu" i nie wpływa na pomiar).
constexpr uint kAdcPots = 2;  // GPIO28
constexpr uint kPinPotHigh[2] = {2, 21};  // skrajna nóżka "3.3V" potencjometru 1 i 2
constexpr uint kPinPotLow[2] = {3, 22};   // skrajna nóżka "GND"  potencjometru 1 i 2

}  // namespace cfg
