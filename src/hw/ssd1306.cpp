#include "ssd1306.h"

#include "hardware/dma.h"

bool Ssd1306::command(const uint8_t* cmds, int n) {
    uint8_t buf[32];
    buf[0] = 0x00;  // Co=0, D/C=0 -> komendy
    for (int i = 0; i < n; ++i) buf[i + 1] = cmds[i];
    return i2c_write_timeout_us(i2c_, addr_, buf, n + 1, false, 20000) == n + 1;
}

bool Ssd1306::init(i2c_inst_t* i2c, uint8_t addr) {
    i2c_ = i2c;
    addr_ = addr;
    static const uint8_t kInit[] = {
        0xAE,        // display off
        0xD5, 0x80,  // clock div
        0xA8, 0x3F,  // multiplex 64
        0xD3, 0x00,  // offset
        0x40,        // start line 0
        0x8D, 0x14,  // charge pump on
        0x20, 0x00,  // horizontal addressing
        0xA1,        // segment remap
        0xC8,        // COM scan dec
        0xDA, 0x12,  // COM pins
        0x81, 0xCF,  // contrast
        0xD9, 0xF1,  // precharge
        0xDB, 0x40,  // VCOMH
        0xA4,        // resume RAM
        0xA6,        // normal (not inverted)
        0x2E,        // no scroll
        0xAF,        // display on
    };
    present_ = command(kInit, sizeof(kInit));
    if (!present_) return false;

    dma_ = dma_claim_unused_channel(true);
    return true;
}

bool Ssd1306::busy() const {
    if (!present_) return true;
    if (dma_channel_is_busy(dma_)) return true;
    const i2c_hw_t* hw = i2c_get_hw(i2c_);
    // Kolejka TX pusta i kontroler bezczynny?
    return !(hw->status & I2C_IC_STATUS_TFE_BITS) || (hw->status & I2C_IC_STATUS_ACTIVITY_BITS);
}

void Ssd1306::startFrame(const uint8_t* fb) {
    if (!present_ || busy()) return;
    i2c_hw_t* hw = i2c_get_hw(i2c_);
    (void)hw->clr_tx_abrt;  // skasuj ewentualny błąd z poprzedniej ramki

    static const uint8_t kWindow[] = {0x21, 0, 127, 0x22, 0, 7};
    if (!command(kWindow, sizeof(kWindow))) return;  // ustawia też adres docelowy (TAR)

    tx_[0] = 0x40;  // Co=0, D/C=1 -> dane
    for (int i = 0; i < 1024; ++i) tx_[i + 1] = fb[i];
    tx_[1024] |= I2C_IC_DATA_CMD_STOP_BITS;

    dma_channel_config c = dma_channel_get_default_config(dma_);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, i2c_get_dreq(i2c_, true));
    dma_channel_configure(dma_, &c, &hw->data_cmd, tx_, 1025, true);
}
