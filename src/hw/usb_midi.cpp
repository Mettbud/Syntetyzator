#include "usb_midi.h"

#include "tusb.h"

namespace usbmidi {

void init() {
    tud_init(0);
}

void task(MessageFn onMessage) {
    tud_task();
    uint8_t packet[4];
    while (tud_midi_available()) {
        if (!tud_midi_packet_read(packet)) break;
        const uint8_t cin = packet[0] & 0x0F;
        if (cin >= 0x8 && cin <= 0xE) onMessage(packet[1], packet[2], packet[3]);
    }
}

bool mounted() { return tud_mounted(); }

void send(uint8_t status, uint8_t d1, uint8_t d2) {
    if (!tud_mounted()) return;
    const uint8_t msg[3] = {status, d1, d2};
    const uint32_t len = ((status & 0xF0) == 0xC0 || (status & 0xF0) == 0xD0) ? 2 : 3;
    tud_midi_stream_write(0, msg, len);
}

}  // namespace usbmidi
