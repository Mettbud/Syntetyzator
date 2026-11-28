// USB-MIDI: syntezator widziany przez komputer/telefon jako klawiatura + moduł brzmieniowy.
#pragma once
#include <cstdint>

namespace usbmidi {

using MessageFn = void (*)(uint8_t status, uint8_t d1, uint8_t d2);

void init();
void task(MessageFn onMessage);  // wołaj w pętli głównej
bool mounted();
void send(uint8_t status, uint8_t d1, uint8_t d2);

}  // namespace usbmidi
