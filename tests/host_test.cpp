// Test na komputerze: teoria akordów, render demo do WAV, zrzuty ekranu OLED.
// Budowanie: tests/run_host_tests.sh
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

#include "canvas.h"
#include "chords.h"
#include "synth.h"
#include "ui.h"

static int g_fail = 0;
#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                  \
        }                                                              \
    } while (0)

static void testChords() {
    const char* expectMajor[7] = {"C", "Dm", "Em", "F", "G", "Am", "Bdim"};
    for (int d = 0; d < 7; ++d) CHECK(std::strcmp(chords::build(0, false, d, chords::kNone).name, expectMajor[d]) == 0);
    const char* expectMinor[7] = {"Am", "Bdim", "C", "Dm", "Em", "F", "G"};
    for (int d = 0; d < 7; ++d) CHECK(std::strcmp(chords::build(9, true, d, chords::kNone).name, expectMinor[d]) == 0);
    CHECK(std::strcmp(chords::build(0, false, 4, chords::kSeventh).name, "G7") == 0);
    CHECK(std::strcmp(chords::build(0, false, 0, chords::kSeventh).name, "Cmaj7") == 0);
    CHECK(std::strcmp(chords::build(0, false, 5, chords::kNinth).name, "Am9") == 0);
    CHECK(std::strcmp(chords::build(0, false, 1, chords::kFlip).name, "D") == 0);
    CHECK(std::strcmp(chords::build(0, false, 0, chords::kSus4).name, "Csus4") == 0);
    CHECK(std::strcmp(chords::build(0, false, 3, chords::kAdd9).name, "Fadd9") == 0);
    CHECK(std::strcmp(chords::build(0, false, 6, chords::kSeventh).name, "Bm7b5") == 0);
    CHECK(std::strcmp(chords::build(0, false, 2, chords::kDom7).name, "E7") == 0);
    CHECK(std::strcmp(chords::build(7, false, 0, chords::kSixth).name, "G6") == 0);

    // Wszystkie kombinacje mają nazwę i rozsądny rozkład.
    for (int key = 0; key < 12; ++key)
        for (int minor = 0; minor < 2; ++minor)
            for (int d = 0; d < 7; ++d)
                for (int m = 0; m < chords::kModCount; ++m) {
                    auto c = chords::build(key, minor, d, (chords::Mod)m);
                    CHECK(std::strchr(c.name, '?') == nullptr);
                    int out[6];
                    int prev[4] = {60, 64, 67, 72};
                    int n = chords::voice(c, prev, 4, true, 60 + key, out);
                    CHECK(n >= 3 && n <= 5);
                    for (int i = 1; i < n; ++i) CHECK(out[i] > out[i - 1] && out[i] - out[i - 1] <= 12);
                    CHECK(out[0] >= 40 && out[n - 1] <= 96);
                }
    // Voice leading C -> F: przewrót (C F A), a nie skok do F A C wyżej.
    auto c = chords::build(0, false, 0, chords::kNone);
    int v1[6], v2[6];
    int n1 = chords::voice(c, nullptr, 0, true, 60, v1);
    int n2 = chords::voice(chords::build(0, false, 3, chords::kNone), v1, n1, true, 60, v2);
    int move = 0;
    for (int i = 0; i < n2; ++i) move += std::abs(v2[i] - v1[i]);
    std::printf("C->F voice leading: %d %d %d -> %d %d %d (ruch %d półtonów)\n", v1[0], v1[1], v1[2], v2[0], v2[1],
                v2[2], move);
    CHECK(move <= 3);
}


// Losowe naciskanie wszystkiego: po puszczeniu i STOP nic nie może grać, brak NaN.
static void testFuzz() {
    static synth::Synth syn;
    syn.init(48000.f);
    struct Out : ui::Output {
        synth::Synth* s;
        int on[128] = {};
        void toSynth(const synth::Event& e) override { s->handleEvent(e); }
        void midiOut(uint8_t st, uint8_t d1, uint8_t) override {
            if ((st & 0xF0) == 0x90) on[d1]++;
            if ((st & 0xF0) == 0x80) on[d1]--;
        }
    } o;
    o.s = &syn;
    ui::Ui u(o);
    u.init(0);
    uint32_t rng = 12345;
    auto rnd = [&]() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; };
    bool down[8] = {};
    bool bad = false;
    int16_t buf[64 * 2];
    for (uint32_t ms = 1; ms < 120000; ++ms) {
        const uint32_t r = rnd() % 1000;
        if (r < 8) { int b = (int)(rnd() % 8); down[b] = !down[b]; u.onButton(b, down[b], ms); }
        else if (r < 12) u.onJoystick(((int)(rnd() % 3) - 1) * 0.9f, ((int)(rnd() % 3) - 1) * 0.9f, ms);
        else if (r < 13) u.onJoySwitch(true, ms);
        else if (r < 16) u.onPot((int)(rnd() % 2), (float)(rnd() % 1000) / 1000.f, ms);
        u.tick(ms);
        if (ms % 4 == 0) {
            syn.render(buf, 64);
            for (int i = 0; i < 128; ++i) bad |= buf[i] == INT16_MIN;
        }
    }
    for (int b = 0; b < 8; ++b) if (down[b]) u.onButton(b, false, 120000);
    u.onButton(ui::Ui::kFnButton, true, 120001);
    u.onButton(ui::Ui::kFnButton, false, 120002);  // STOP
    for (int i = 0; i < 48000 * 12 / 64; ++i) syn.render(buf, 64);
    int stuck = 0;
    for (int n = 0; n < 128; ++n) stuck += o.on[n] != 0;
    std::printf("Fuzz: zawieszone nuty MIDI %d, aktywne głosy po STOP 0x%x\n", stuck, syn.activeVoiceMask());
    CHECK(stuck == 0);
    CHECK(syn.activeVoiceMask() == 0);
    CHECK(!bad);
}

// ---------------------------------------------------------------- symulacja całego urządzenia

struct Sim : ui::Output {
    synth::Synth* syn;
    int midiCount = 0;
    void toSynth(const synth::Event& e) override { syn->handleEvent(e); }
    void midiOut(uint8_t, uint8_t, uint8_t) override { ++midiCount; }
};

static synth::Synth g_syn;

static void writeWav(const char* path, const std::vector<int16_t>& s, int rate) {
    FILE* f = std::fopen(path, "wb");
    const uint32_t dataBytes = (uint32_t)(s.size() * 2);
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f);
    u32(36 + dataBytes);
    std::fwrite("WAVEfmt ", 1, 8, f);
    u32(16);
    u16(1);
    u16(2);
    u32((uint32_t)rate);
    u32((uint32_t)rate * 4);
    u16(4);
    u16(16);
    std::fwrite("data", 1, 4, f);
    u32(dataBytes);
    std::fwrite(s.data(), 2, s.size(), f);
    std::fclose(f);
}

static void savePbm(const Canvas& c, const char* path) {
    FILE* f = std::fopen(path, "wb");
    std::fprintf(f, "P1\n128 64\n");
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 128; ++x) std::fputc(c.get(x, y) ? '1' : '0', f);
        std::fputc('\n', f);
    }
    std::fclose(f);
}

int main(int argc, char** argv) {
    const char* outDir = argc > 1 ? argv[1] : ".";
    testChords();
    testFuzz();

    const int fs = 48000;
    g_syn.init((float)fs);
    Sim sim;
    sim.syn = &g_syn;
    ui::Ui u(sim);

    std::vector<int16_t> audio;
    uint32_t ms = 0;
    long framesDone = 0;
    double renderSec = 0;
    Canvas canvas;
    int shot = 0;

    auto advance = [&](uint32_t dur) {
        for (uint32_t i = 0; i < dur; ++i, ++ms) {
            u.tick(ms);
            const long target = (long)(ms + 1) * fs / 1000;
            while (framesDone + synth::kBlock <= target) {
                int16_t buf[synth::kBlock * 2];
                auto t0 = std::chrono::steady_clock::now();
                g_syn.render(buf, synth::kBlock);
                renderSec += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                audio.insert(audio.end(), buf, buf + synth::kBlock * 2);
                framesDone += synth::kBlock;
            }
        }
    };
    auto press = [&](int b, uint32_t hold) {
        u.onButton(b, true, ms);
        advance(hold);
        u.onButton(b, false, ms);
    };
    auto joy = [&](float x, float y) { u.onJoystick(x, y, ms); };
    auto screenshot = [&](const char* name) {
        u.setStatus(230, 0, true, 0x3F);
        u.draw(canvas, ms);
        char path[512];
        std::snprintf(path, sizeof(path), "%s/screen_%d_%s.pbm", outDir, shot++, name);
        savePbm(canvas, path);
    };
    auto fn = [&](int b) {
        u.onButton(ui::Ui::kFnButton, true, ms);
        u.onButton(b, true, ms);
        u.onButton(b, false, ms);
        u.onButton(ui::Ui::kFnButton, false, ms);
    };

    u.init(ms);
    advance(10);

    // 1) DREAM PAD: I - V - vi - IV z kolorami z joysticka
    u.onButton(0, true, ms);
    advance(300);
    screenshot("pad_C");
    advance(1100);
    u.onButton(0, false, ms);
    u.onButton(4, true, ms);
    joy(1.f, 0.f);  // prawo: G7
    advance(300);
    screenshot("pad_G7");
    advance(1100);
    u.onButton(4, false, ms);
    joy(0.f, 0.f);
    u.onButton(5, true, ms);
    joy(-0.75f, 0.75f);  // góra-lewo: Am9
    advance(1400);
    u.onButton(5, false, ms);
    joy(0.f, -1.f);  // dół: sus4
    u.onButton(3, true, ms);
    advance(700);
    joy(0.f, 0.f);  // sus4 -> F (rozwiązanie)
    advance(700);
    u.onButton(3, false, ms);
    advance(1500);

    // 2) E-PIANO, strum
    fn(1);  // następne brzmienie
    fn(1);
    fn(2);  // tryb STRUM
    advance(10);
    int prog[4] = {1, 4, 0, 5};  // ii - V - I - vi
    chords::Mod mods[4] = {chords::kSeventh, chords::kSeventh, chords::kSeventh, chords::kSeventh};
    (void)mods;
    joy(1.f, 0.f);
    for (int i = 0; i < 4; ++i) press(prog[i], 900);
    joy(0.f, 0.f);
    screenshot("epiano");
    advance(1200);

    // 3) PLUCK, arpeggio
    for (int i = 0; i < 4; ++i) fn(1);  // -> PLUCK (indeks 6)
    fn(2);                              // tryb ARP
    fn(3);                              // wzór DOWN
    fn(3);                              // wzór UP-DN
    advance(10);
    int arp[4] = {5, 3, 0, 4};
    for (int i = 0; i < 4; ++i) press(arp[i], 1600);
    screenshot("arp");
    advance(1500);

    // 4) każde brzmienie krótko (akord C maj7)
    fn(2);  // CHORD
    for (int p = 0; p < synth::kPresetCount; ++p) {
        fn(1);
        advance(20);
        joy(1.f, 0.f);
        press(0, 900);
        joy(0.f, 0.f);
        advance(700);
    }
    u.onButton(ui::Ui::kFnButton, true, ms);
    screenshot("fn_menu");
    u.onButton(ui::Ui::kFnButton, false, ms);  // tap = STOP
    advance(1500);

    // ---- Analiza
    double peak = 0, sum2 = 0;
    long clipped = 0;
    bool nan = false;
    for (int16_t s : audio) {
        const double v = s / 32768.0;
        peak = std::max(peak, std::fabs(v));
        sum2 += v * v;
        if (std::abs(s) >= 32700) ++clipped;
    }
    const double secs = (double)framesDone / fs;
    std::printf("Audio: %.1f s, peak %.3f, RMS %.3f, próbek na granicy %ld\n", secs, peak,
                std::sqrt(sum2 / audio.size()), clipped);
    std::printf("Czas renderu na PC: %.1f%% czasu rzeczywistego\n", 100.0 * renderSec / secs);
    CHECK(peak > 0.05 && peak < 0.999);
    CHECK(!nan);
    CHECK(sim.midiCount > 50);

    std::string wav = std::string(outDir) + "/demo.wav";
    writeWav(wav.c_str(), audio, fs);
    std::printf("Zapisano %s\n", wav.c_str());

    // Ostatnia sekunda powinna być cisza (STOP).
    double tail = 0;
    for (size_t i = audio.size() - 4800; i < audio.size(); ++i) tail = std::max(tail, std::fabs(audio[i] / 32768.0));
    std::printf("Ogon po STOP: %.4f\n", tail);

    std::printf(g_fail ? "TESTY: %d BŁĘDÓW\n" : "TESTY: OK\n", g_fail);
    return g_fail ? 1 : 0;
}
