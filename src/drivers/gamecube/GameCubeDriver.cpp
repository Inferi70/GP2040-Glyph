#include "drivers/gamecube/GameCubeDriver.h"

#include "drivers/gamecube/gamecube_protocol.h"

#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/pio.h"
#include "hardware/sync.h"
#include "hardware/timer.h"
#include "hardware/watchdog.h"

#include "tusb.h"

#include "joybus.pio.h"
#include "ws2812.pio.h"

using namespace gamecube;

// PIO1 also runs the LEDs, on state machine 0. PIO0 belongs to USB host.
#define JOYBUS_PIO pio1
static constexpr uint kStateMachine = 3;
static_assert(sizeof(joybus_program_instructions) + sizeof(ws2812_program_instructions) <=
    PIO_INSTRUCTION_COUNT * sizeof(uint16_t), "no room beside the LED program");

// USB host insists on channel 0 and starts later, so not just any free one
static constexpr uint kDmaChannel = 11;

static constexpr uint kPin = CONSOLE_JOYBUS_DATA_PIN;
static constexpr uint32_t kPinMask = uint32_t{1} << (kPin & 31);
// The last bit is read in its middle. The reply starts after the stop bit that follows.
static constexpr uint32_t kReplyDelayUs = 4;
static constexpr uint32_t kLineHighTimeoutUs = 30;
// Longer than any pause inside a command
static constexpr uint32_t kQuietUs = 100;
// As long as HayBox listens. It delays every USB start; detectLate() finds a console that needs longer.
static constexpr uint32_t kDetectMs = 100;

// Replies as the PIO program takes them, one byte per word. In RAM, because the
// flash may be too slow for the interrupt.
static uint32_t statusWords[StatusSize], originWords[OriginSize], reportWords[ReportSize];

static CommandReader reader;
static volatile uint32_t lastByteUs;
static uint32_t lastFallUs; // as noticed by recover()
static volatile bool consoleSeen;
static bool running;
static bool listening; // in a USB mode, until a USB host answers
static uint programOffset;

template <size_t N>
static void encode(uint32_t (&words)[N], const uint8_t (&bytes)[N]) {
    for (size_t i = 0; i < N; i++)
        words[i] = uint32_t{bytes[i]} << 24 | uint32_t{i == N - 1} << 23; // the last one adds a stop bit
}

// Core 1 sets up the LEDs in the same register, so only our bit may be written. pio_sm_set_enabled() writes them all.
static constexpr uint32_t kEnabled = 1u << (PIO_CTRL_SM_ENABLE_LSB + kStateMachine);

// The state machine starts over at the read or write half of the program
static __force_inline void restart(uint entry) {
    hw_clear_bits(&JOYBUS_PIO->ctrl, kEnabled);
    pio_sm_clear_fifos(JOYBUS_PIO, kStateMachine);
    pio_sm_restart(JOYBUS_PIO, kStateMachine);
    pio_sm_exec(JOYBUS_PIO, kStateMachine, pio_encode_jmp(programOffset + entry));
    hw_set_bits(&JOYBUS_PIO->ctrl, kEnabled);
}

// Everything in here must be in RAM or inlined
static void __no_inline_not_in_flash_func(onByte)() {
    // More than one command piles up while a save holds up interrupts. They are
    // long over, and a reply now could run into the next one.
    if (pio_sm_is_rx_fifo_full(JOYBUS_PIO, kStateMachine)) {
        lastByteUs = timer_hw->timerawl;
        reader.lose();
        restart(joybus_offset_read);
        return;
    }
    while (!pio_sm_is_rx_fifo_empty(JOYBUS_PIO, kStateMachine)) {
        const Reply reply = reader.take(pio_sm_get(JOYBUS_PIO, kStateMachine));
        const uint32_t start = timer_hw->timerawl;
        lastByteUs = start;
        if (reply == Reply::None)
            continue;

        const uint32_t* words = reportWords;
        uint count = ReportSize;
        if (reply == Reply::Status) {
            words = statusWords;
            count = StatusSize;
        } else {
            consoleSeen = true;
            if (reply == Reply::Origin) {
                words = originWords;
                count = OriginSize;
            }
        }

        while (timer_hw->timerawl - start <= kReplyDelayUs) tight_loop_contents();
        while (!gpio_get(kPin)) {
            if (timer_hw->timerawl - start > kLineHighTimeoutUs) { // unplugged
                restart(joybus_offset_read);
                return;
            }
        }
        restart(joybus_offset_write); // goes back to reading by itself
        dma_channel_transfer_from_buffer_now(kDmaChannel, words, count);
    }
}

static void start() {
    encode(statusWords, kStatus);
    encode(originWords, kOrigin);
    encode(reportWords, {0x00, 0x80, 128, 128, 128, 128, 0, 0});
    reader = CommandReader();
    consoleSeen = false;

    pio_sm_claim(JOYBUS_PIO, kStateMachine);
    programOffset = pio_add_program(JOYBUS_PIO, &joybus_program);
    gpio_pull_up(kPin); // an unplugged line that rises later would count as a bit
    // Otherwise the first reply starts with a short low pulse
    pio_sm_set_pins_with_mask(JOYBUS_PIO, kStateMachine, kPinMask, kPinMask);
    pio_sm_config config = joybus_program_get_config(JOYBUS_PIO, kStateMachine, programOffset, kPin);
    joybus_program_receive_init(JOYBUS_PIO, kStateMachine, programOffset, kPin, &config);

    dma_channel_claim(kDmaChannel);
    dma_channel_config dma = dma_channel_get_default_config(kDmaChannel); // 32 bits, moves through memory
    channel_config_set_dreq(&dma, pio_get_dreq(JOYBUS_PIO, kStateMachine, true));
    dma_channel_configure(kDmaChannel, &dma, &JOYBUS_PIO->txf[kStateMachine], nullptr, 0, false);

    irq_set_exclusive_handler(PIO1_IRQ_0, onByte);
    irq_set_priority(PIO1_IRQ_0, PICO_HIGHEST_IRQ_PRIORITY);
    pio_set_irq0_source_enabled(JOYBUS_PIO, pis_sm3_rx_fifo_not_empty, true);
    irq_set_enabled(PIO1_IRQ_0, true);
    running = true;
}

static void stop() {
    irq_set_enabled(PIO1_IRQ_0, false);
    pio_set_irq0_source_enabled(JOYBUS_PIO, pis_sm3_rx_fifo_not_empty, false);
    irq_remove_handler(PIO1_IRQ_0, onByte);
    dma_channel_abort(kDmaChannel);
    dma_channel_unclaim(kDmaChannel);
    hw_clear_bits(&JOYBUS_PIO->ctrl, kEnabled);
    pio_sm_set_consecutive_pindirs(JOYBUS_PIO, kStateMachine, kPin, 1, false);
    pio_remove_program_and_unclaim_sm(&joybus_program, JOYBUS_PIO, kStateMachine, programOffset);
    gpio_deinit(kPin);
    running = false;
}

// After noise or an unknown command, waits for a pause and starts over. Also if core 1 has turned the
// state machine off: it does write the whole register, so it can put back what it read during restart().
static void recover() {
    const uint32_t interrupts = save_and_disable_interrupts();
    // The pin remembers that it fell. Without this, a command that has begun but
    // has no whole byte yet would be read from its middle.
    if (io_bank0_hw->intr[(kPin & 31) / 8] & (GPIO_IRQ_EDGE_FALL << (kPin % 8 * 4))) {
        io_bank0_hw->intr[(kPin & 31) / 8] = GPIO_IRQ_EDGE_FALL << (kPin % 8 * 4);
        lastFallUs = time_us_32();
    }
    const bool off = !(JOYBUS_PIO->ctrl & kEnabled);
    if ((reader.waiting() || off) && time_us_32() - lastByteUs > kQuietUs && time_us_32() - lastFallUs > kQuietUs) {
        if (off)
            dma_channel_abort(kDmaChannel); // or the rest of a reply would go into the next one
        reader = CommandReader();
        restart(joybus_offset_read);
    }
    restore_interrupts(interrupts);
}

// Survives a restart but not unplugging. The SDK uses registers 4 to 7.
static io_rw_32& restartRequest = watchdog_hw->scratch[0];
static constexpr uint32_t kUseAfterRestart = 0x6c79ce01;

void GameCubeDriver::useAfterRestart() {
    restartRequest = kUseAfterRestart;
}

bool GameCubeDriver::detect() {
    if constexpr (CONSOLE_JOYBUS_DATA_PIN < 0)
        return false;

    start();
    if (restartRequest == kUseAfterRestart) {
        restartRequest = 0;
        return true;
    }
    const absolute_time_t end = make_timeout_time_ms(kDetectMs);
    while (!consoleSeen && !time_reached(end))
        recover();
    listening = !consoleSeen;
    return consoleSeen;
}

bool GameCubeDriver::detectLate() {
    if (!listening)
        return false;
    if (tud_mounted()) {
        listening = false;
        stop();
        return false;
    }
    recover();
    listening = !consoleSeen;
    return consoleSeen;
}

void GameCubeDriver::initialize() {
    listening = false;
    if (!running)
        start();
}

bool GameCubeDriver::process(Gamepad * gamepad) {
    recover();

    uint8_t report[ReportSize];
    uint32_t words[ReportSize];
    packReport(gamepad->state, report);
    encode(words, report);

    // While a report is being sent it stays as it is; the next pass updates it
    const uint32_t interrupts = save_and_disable_interrupts();
    if (!dma_channel_is_busy(kDmaChannel))
        memcpy(reportWords, words, sizeof(reportWords));
    restore_interrupts(interrupts);
    return true;
}
