// Pico Chord Synth - syntezator akordowy na Raspberry Pi Pico 2 W.
//  Rdzeń 1: tylko dźwięk (silnik + I2S/DMA).
//  Rdzeń 0: przyciski, joystick, potencjometry, OLED, USB-MIDI.
#include <atomic>

#include "audio_i2s.h"
#include "canvas.h"
#include "config.h"
#include "controls.h"
#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "hardware/vreg.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"
#include "spsc_queue.h"
#include "ssd1306.h"
#include "synth.h"
#include "ui.h"
#include "usb_midi.h"

namespace {

synth::Synth g_synth;
SpscQueue<synth::Event, 512> g_events;
std::atomic<uint32_t> g_voiceMask{0};

// --- Rdzeń 1 -------------------------------------------------------------
void renderAudio(int16_t* buf, int frames) {
    synth::Event e;
    int n = 0;
    while (n++ < 128 && g_events.pop(e)) g_synth.handleEvent(e);
    g_synth.render(buf, frames);
    g_voiceMask.store(g_synth.activeVoiceMask(), std::memory_order_relaxed);
}

void core1Main() { audio::run(renderAudio); }

// --- Rdzeń 0 -------------------------------------------------------------
struct HwOutput : ui::Output {
    void toSynth(const synth::Event& e) override { g_events.push(e); }
    void midiOut(uint8_t status, uint8_t d1, uint8_t d2) override { usbmidi::send(status, d1, d2); }
};
HwOutput g_out;
ui::Ui g_ui(g_out);

uint32_t nowMs() { return to_ms_since_boot(get_absolute_time()); }

void onMidi(uint8_t status, uint8_t d1, uint8_t d2) {
    switch (status & 0xF0) {
        case 0x90:
            g_events.push(d2 ? synth::Event::noteOn(d1, d2) : synth::Event::noteOff(d1));
            break;
        case 0x80: g_events.push(synth::Event::noteOff(d1)); break;
        case 0xB0: g_ui.onMidiCC(d1, d2, nowMs()); break;
        case 0xE0: {
            const int v = ((d2 << 7) | d1) - 8192;
            g_events.push(synth::Event::pitchBend((float)v / 8192.f * 2.f));
            break;
        }
        default: break;
    }
}

}  // namespace

int main() {
    // Lekkie podkręcenie (230.4 MHz = 75 x zegar I2S 48 kHz) - zapas mocy dla 10 głosów + efektów.
    vreg_set_voltage(VREG_VOLTAGE_1_15);
    sleep_ms(2);
    set_sys_clock_khz(cfg::kSysClockKhz, true);
    stdio_init_all();  // printf na UART (GP0/GP1) - do diagnostyki

    g_synth.init((float)cfg::kSampleRate);
    multicore_launch_core1(core1Main);

    usbmidi::init();
    controls::init();

    i2c_init(i2c0, cfg::kOledI2cHz);
    gpio_set_function(cfg::kPinOledSda, GPIO_FUNC_I2C);
    gpio_set_function(cfg::kPinOledScl, GPIO_FUNC_I2C);
    gpio_pull_up(cfg::kPinOledSda);
    gpio_pull_up(cfg::kPinOledScl);
    static Ssd1306 oled;
    oled.init(i2c0, cfg::kOledAddr);
    static Canvas canvas;

    g_ui.init(nowMs());

    uint32_t lastButtons = 0;
    uint64_t nextScan = time_us_64();
    uint32_t nextDraw = 0;

    for (;;) {
        usbmidi::task(onMidi);

        const uint64_t t = time_us_64();
        if (t < nextScan) continue;
        nextScan += 1000;
        if (t > nextScan + 10000) nextScan = t + 1000;
        const uint32_t now = (uint32_t)(t / 1000);

        controls::scan();
        const uint32_t b = controls::buttons();
        const uint32_t changed = b ^ lastButtons;
        lastButtons = b;
        for (int i = 0; i < controls::kButtonCount; ++i)
            if (changed & (1u << i)) g_ui.onButton(i, (b >> i) & 1u, now);
        if (changed & controls::kJoySwBit) g_ui.onJoySwitch(b & controls::kJoySwBit, now);
        g_ui.onJoystick(controls::joyX(), controls::joyY(), now);
        for (int p = 0; p < 2; ++p) {
            float v;
            if (controls::potChanged(p, v)) g_ui.onPot(p, v, now);
        }
        g_ui.tick(now);

        if ((int32_t)(now - nextDraw) >= 0 && oled.present() && !oled.busy()) {
            nextDraw = now + 33;  // ~30 kl./s
            const audio::Stats st = audio::stats();
            g_ui.setStatus(st.loadPermille, st.underruns, usbmidi::mounted(),
                           g_voiceMask.load(std::memory_order_relaxed));
            g_ui.draw(canvas, now);
            oled.startFrame(canvas.data());
        }
    }
}
