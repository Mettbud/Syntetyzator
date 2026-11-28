#include "canvas.h"

#include "font5x7.h"

void Canvas::pixel(int x, int y, bool on) {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    uint8_t& b = fb_[(y >> 3) * W + x];
    const uint8_t m = (uint8_t)(1u << (y & 7));
    b = on ? (uint8_t)(b | m) : (uint8_t)(b & ~m);
}

bool Canvas::get(int x, int y) const {
    if (x < 0 || y < 0 || x >= W || y >= H) return false;
    return fb_[(y >> 3) * W + x] & (1u << (y & 7));
}

void Canvas::hline(int x, int y, int w, bool on) {
    for (int i = 0; i < w; ++i) pixel(x + i, y, on);
}

void Canvas::vline(int x, int y, int h, bool on) {
    for (int i = 0; i < h; ++i) pixel(x, y + i, on);
}

void Canvas::rect(int x, int y, int w, int h, bool on) {
    hline(x, y, w, on);
    hline(x, y + h - 1, w, on);
    vline(x, y, h, on);
    vline(x + w - 1, y, h, on);
}

void Canvas::fillRect(int x, int y, int w, int h, bool on) {
    for (int j = 0; j < h; ++j) hline(x, y + j, w, on);
}

void Canvas::invertRect(int x, int y, int w, int h) {
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) pixel(x + i, y + j, !get(x + i, y + j));
}

int Canvas::text(int x, int y, const char* s, int scale, bool on) {
    for (; *s; ++s) {
        unsigned char c = (unsigned char)*s;
        if (c < 32 || c > 126) c = '?';
        const uint8_t* g = kFont5x7[c - 32];
        for (int col = 0; col < 5; ++col) {
            uint8_t bits = g[col];
            for (int row = 0; row < 7; ++row) {
                if (!(bits & (1u << row))) continue;
                if (scale == 1)
                    pixel(x + col, y + row, on);
                else
                    fillRect(x + col * scale, y + row * scale, scale, scale, on);
            }
        }
        x += 6 * scale;
    }
    return x;
}

int Canvas::textWidth(const char* s, int scale) {
    int n = 0;
    while (s[n]) ++n;
    return n ? n * 6 * scale - scale : 0;
}
