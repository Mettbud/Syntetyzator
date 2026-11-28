// Wyjście audio I2S: PIO + 2 kanały DMA w pętli ping-pong (bez przerw w dźwięku).
// audio::run() wywołuj na rdzeniu 1 - nigdy nie wraca.
#pragma once
#include <cstdint>

namespace audio {

// Wypełnij `frames` ramek stereo (int16 L,R przeplatane).
using RenderFn = void (*)(int16_t* stereo, int frames);

struct Stats {
    uint32_t loadPermille;  // ile czasu bufora zajmuje renderowanie (‰)
    uint32_t underruns;     // ile razy nie zdążyliśmy
};

[[noreturn]] void run(RenderFn render);
Stats stats();

}  // namespace audio
