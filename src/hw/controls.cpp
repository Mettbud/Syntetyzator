#include "controls.h"

#include <cmath>

#include "config.h"
#include "hardware/adc.h"
#include "hardware/gpio.h"
#include "pico/time.h"

namespace controls {
namespace {

constexpr int kDebounceMs = 5;
constexpr float kJoyDeadzone = 0.10f;
constexpr float kPotHysteresis = 0.004f;

uint32_t g_state = 0;
uint8_t g_counter[kButtonCount + 1] = {};

float g_joyCenter[2] = {2048.f, 2048.f};
float g_joyRaw[2] = {2048.f, 2048.f};
float g_joy[2] = {0.f, 0.f};

int g_activePot = 0;
float g_potRaw[2] = {-1.f, -1.f};
float g_potReported[2] = {-1.f, -1.f};
bool g_potDirty[2] = {false, false};

float readAdc(uint input, int samples) {
    adc_select_input(input);
    uint32_t acc = 0;
    for (int i = 0; i < samples; ++i) acc += adc_read();
    return (float)acc / (float)samples;
}

// Pin w stanie wysokiej impedancji: bez pull-upów i z WYŁĄCZONYM buforem wejściowym
// (erratum RP2350-E9: włączone wejście potrafi "podciągać" pin i psułoby pomiar).
void floatPin(uint pin) {
    gpio_set_dir(pin, GPIO_IN);
    gpio_disable_pulls(pin);
    gpio_set_input_enabled(pin, false);
}

void drivePot(int idx) {
    for (int p = 0; p < 2; ++p) {
        if (p == idx) continue;
        floatPin(cfg::kPinPotHigh[p]);
        floatPin(cfg::kPinPotLow[p]);
    }
    gpio_put(cfg::kPinPotHigh[idx], 1);
    gpio_put(cfg::kPinPotLow[idx], 0);
    gpio_set_dir(cfg::kPinPotHigh[idx], GPIO_OUT);
    gpio_set_dir(cfg::kPinPotLow[idx], GPIO_OUT);
}

float mapJoy(float raw, float center, bool invert) {
    float d = raw - center;
    float x = d > 0.f ? d / (4095.f - center) : d / center;
    if (invert) x = -x;
    float a = std::fabs(x);
    if (a < kJoyDeadzone) return 0.f;
    a = (a - kJoyDeadzone) / (1.f - kJoyDeadzone);
    if (a > 1.f) a = 1.f;
    return x < 0.f ? -a : a;
}

}  // namespace

void init() {
    for (uint pin : cfg::kPinButtons) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
        gpio_pull_up(pin);
    }
    gpio_init(cfg::kPinJoySw);
    gpio_set_dir(cfg::kPinJoySw, GPIO_IN);
    gpio_pull_up(cfg::kPinJoySw);

    for (int p = 0; p < 2; ++p) {
        gpio_init(cfg::kPinPotHigh[p]);
        gpio_init(cfg::kPinPotLow[p]);
        floatPin(cfg::kPinPotHigh[p]);
        floatPin(cfg::kPinPotLow[p]);
    }

    adc_init();
    adc_gpio_init(26 + cfg::kAdcJoyX);
    adc_gpio_init(26 + cfg::kAdcJoyY);
    adc_gpio_init(26 + cfg::kAdcPots);

    // Kalibracja środka joysticka (nie ruszaj go przy włączaniu).
    sleep_ms(5);
    g_joyCenter[0] = readAdc(cfg::kAdcJoyX, 64);
    g_joyCenter[1] = readAdc(cfg::kAdcJoyY, 64);
    // Zabezpieczenie przed odłączonym joystickiem.
    for (float& c : g_joyCenter)
        if (c < 1000.f || c > 3100.f) c = 2048.f;
    g_joyRaw[0] = g_joyCenter[0];
    g_joyRaw[1] = g_joyCenter[1];

    drivePot(0);
}

void scan() {
    // --- przyciski (aktywne stanem niskim), debouncing licznikowy
    uint32_t raw = 0;
    for (int i = 0; i < kButtonCount; ++i)
        if (!gpio_get(cfg::kPinButtons[i])) raw |= 1u << i;
    if (!gpio_get(cfg::kPinJoySw)) raw |= kJoySwBit;
    for (int i = 0; i <= kButtonCount; ++i) {
        uint32_t bit = 1u << i;
        if ((raw & bit) == (g_state & bit)) {
            g_counter[i] = 0;
        } else if (++g_counter[i] >= kDebounceMs) {
            g_state ^= bit;
            g_counter[i] = 0;
        }
    }

    // --- joystick: nadpróbkowanie + filtr IIR
    g_joyRaw[0] += 0.35f * (readAdc(cfg::kAdcJoyX, 4) - g_joyRaw[0]);
    g_joyRaw[1] += 0.35f * (readAdc(cfg::kAdcJoyY, 4) - g_joyRaw[1]);
    g_joy[0] = mapJoy(g_joyRaw[0], g_joyCenter[0], cfg::kJoyInvertX);
    g_joy[1] = mapJoy(g_joyRaw[1], g_joyCenter[1], cfg::kJoyInvertY);

    // --- potencjometry: czytamy aktywny (napięcie ustaliło się przez 1 ms), przełączamy na drugi
    {
        int p = g_activePot;
        float v = readAdc(cfg::kAdcPots, 8) / 4095.f;
        // Lekkie marginesy na końcach - by 0 i 1 dało się zawsze osiągnąć.
        v = (v - 0.01f) / 0.97f;
        v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
        if (g_potRaw[p] < 0.f) g_potRaw[p] = v;
        g_potRaw[p] += 0.25f * (v - g_potRaw[p]);
        float diff = std::fabs(g_potRaw[p] - g_potReported[p]);
        bool atEnd = (g_potRaw[p] < 0.002f || g_potRaw[p] > 0.998f) && diff > 0.0005f;
        if (g_potReported[p] < 0.f || diff > kPotHysteresis || atEnd) {
            g_potReported[p] = g_potRaw[p];
            g_potDirty[p] = true;
        }
        g_activePot ^= 1;
        drivePot(g_activePot);
    }
}

uint32_t buttons() { return g_state; }
float joyX() { return g_joy[0]; }
float joyY() { return g_joy[1]; }

bool potChanged(int idx, float& out) {
    if (!g_potDirty[idx]) return false;
    g_potDirty[idx] = false;
    out = g_potReported[idx];
    return true;
}

}  // namespace controls
