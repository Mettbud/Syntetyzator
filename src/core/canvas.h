// Bufor ekranu 128x64 1-bit w formacie stron SSD1306 + rysowanie tekstu i kształtów.
#pragma once
#include <cstdint>

class Canvas {
public:
    static constexpr int W = 128;
    static constexpr int H = 64;

    void clear() {
        for (auto& b : fb_) b = 0;
    }
    void pixel(int x, int y, bool on = true);
    bool get(int x, int y) const;
    void hline(int x, int y, int w, bool on = true);
    void vline(int x, int y, int h, bool on = true);
    void rect(int x, int y, int w, int h, bool on = true);
    void fillRect(int x, int y, int w, int h, bool on = true);
    void invertRect(int x, int y, int w, int h);
    // Zwraca x za ostatnim znakiem. scale = 1 (6x8) lub 2 (12x16).
    int text(int x, int y, const char* s, int scale = 1, bool on = true);
    static int textWidth(const char* s, int scale = 1);
    int textRight(int xRight, int y, const char* s, int scale = 1, bool on = true) {
        return text(xRight - textWidth(s, scale), y, s, scale, on);
    }
    int textCenter(int y, const char* s, int scale = 1, bool on = true) {
        return text((W - textWidth(s, scale)) / 2, y, s, scale, on);
    }

    const uint8_t* data() const { return fb_; }

private:
    uint8_t fb_[W * H / 8] = {};
};
