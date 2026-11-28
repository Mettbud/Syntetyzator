#include "audio_i2s.h"

#include <atomic>
#include <cstring>

#include "audio_i2s.pio.h"
#include "config.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/pio.h"
#include "hardware/sync.h"
#include "pico/time.h"

namespace audio {
namespace {

constexpr int kFrames = cfg::kAudioBufferFrames;

// Jedno słowo 32-bit = jedna ramka stereo.
uint32_t g_buf[2][kFrames] __attribute__((aligned(8)));
int g_dma[2];
volatile uint32_t g_pending = 0;  // bufory do ponownego wypełnienia (bit 0/1)

std::atomic<uint32_t> g_load{0};
std::atomic<uint32_t> g_underruns{0};

void __isr __not_in_flash_func(dmaIrq)() {
    for (int b = 0; b < 2; ++b) {
        if (dma_irqn_get_channel_status(1, g_dma[b])) {
            dma_irqn_acknowledge_channel(1, g_dma[b]);
            // Kanał b skończył: drugi już gra (chain). Przygotuj b na kolejne wyzwolenie.
            dma_channel_set_read_addr(g_dma[b], g_buf[b], false);
            g_pending |= 1u << b;
        }
    }
    __sev();  // obudź pętlę z __wfe() - bez wyścigu
}

}  // namespace

void run(RenderFn render) {
    PIO pio = pio0;
    uint sm = pio_claim_unused_sm(pio, true);
    uint offset = pio_add_program(pio, &audio_i2s_program);
    pio_gpio_init(pio, cfg::kPinI2sData);
    pio_gpio_init(pio, cfg::kPinI2sBck);
    pio_gpio_init(pio, cfg::kPinI2sLrck);
    audio_i2s_program_init(pio, sm, offset, cfg::kPinI2sData, cfg::kPinI2sBck);

    const float div = (float)clock_get_hz(clk_sys) / (float)(cfg::kSampleRate * 64u);
    pio_sm_set_clkdiv(pio, sm, div);

    // Na start: dwa pełne bufory.
    for (auto& b : g_buf) render(reinterpret_cast<int16_t*>(b), kFrames);

    g_dma[0] = dma_claim_unused_channel(true);
    g_dma[1] = dma_claim_unused_channel(true);
    for (int b = 0; b < 2; ++b) {
        dma_channel_config c = dma_channel_get_default_config(g_dma[b]);
        channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
        channel_config_set_read_increment(&c, true);
        channel_config_set_write_increment(&c, false);
        channel_config_set_dreq(&c, pio_get_dreq(pio, sm, true));
        channel_config_set_chain_to(&c, g_dma[b ^ 1]);
        dma_channel_configure(g_dma[b], &c, &pio->txf[sm], g_buf[b], kFrames, false);
        dma_irqn_set_channel_enabled(1, g_dma[b], true);
    }
    // Handler rejestrowany na rdzeniu 1 -> przerwanie obsługuje rdzeń 1.
    irq_set_exclusive_handler(DMA_IRQ_1, dmaIrq);
    irq_set_priority(DMA_IRQ_1, 0);
    irq_set_enabled(DMA_IRQ_1, true);

    dma_channel_start(g_dma[0]);
    pio_sm_set_enabled(pio, sm, true);

    const uint32_t budgetUs = (uint32_t)kFrames * 1000000u / cfg::kSampleRate;
    uint32_t loadAcc = 0;
    int loadCount = 0;

    for (;;) {
        uint32_t pending;
        for (;;) {
            uint32_t s = save_and_disable_interrupts();
            pending = g_pending;
            g_pending = 0;
            restore_interrupts(s);
            if (pending) break;
            __wfe();
        }
        if (pending == 3u) g_underruns.fetch_add(1, std::memory_order_relaxed);

        for (int b = 0; b < 2; ++b) {
            if (!(pending & (1u << b))) continue;
            uint32_t t0 = time_us_32();
            render(reinterpret_cast<int16_t*>(g_buf[b]), kFrames);
            loadAcc += time_us_32() - t0;
            if (++loadCount == 64) {
                g_load.store(loadAcc * 1000u / (budgetUs * 64u), std::memory_order_relaxed);
                loadAcc = 0;
                loadCount = 0;
            }
        }
    }
}

Stats stats() {
    return {g_load.load(std::memory_order_relaxed), g_underruns.load(std::memory_order_relaxed)};
}

}  // namespace audio
