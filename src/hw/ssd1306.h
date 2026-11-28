// Sterownik OLED SSD1306 128x64 (I2C). Ramka wysyłana przez DMA - nie blokuje programu.
#pragma once
#include <cstdint>

#include "hardware/i2c.h"

class Ssd1306 {
public:
    // Zwraca false, jeśli wyświetlacz nie odpowiada.
    bool init(i2c_inst_t* i2c, uint8_t addr);
    bool present() const { return present_; }
    bool busy() const;
    // fb: 1024 bajty w formacie stron SSD1306 (8 stron x 128 kolumn).
    void startFrame(const uint8_t* fb);

private:
    bool command(const uint8_t* cmds, int n);
    i2c_inst_t* i2c_ = nullptr;
    uint8_t addr_ = 0;
    int dma_ = -1;
    bool present_ = false;
    uint32_t tx_[1025];
};
