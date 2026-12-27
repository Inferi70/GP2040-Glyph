#include "glyph/matrix.h"

#include "glyph/profiles.h"

#include "hardware/gpio.h"
#include "hardware/timer.h"

namespace glyph
{
namespace
{

constexpr uint8_t kRows = 4, kColumns = 11;
constexpr uint8_t kSettleUs = 5; // the pull-ups need this long to raise the columns after the previous row
constexpr uint8_t kFirstSettleUs = 1; // the row before the first was in the last pass, so only the row's own pin has to fall

// Glyph MK6, from the official firmware's matrix_definition.hpp
constexpr uint8_t kRowPins[kRows] = {26, 25, 24, 23};
constexpr uint8_t kColumnPins[kColumns] = {15, 14, 13, 12, 16, 17, 21, 20, 19, 18, 22};
constexpr Button kMatrix[kRows][kColumns] = { // ButtonCount where there is none
    {MB1, MB2, MB3, MB4, MB5, MB6, MB7, RF16, RF9, ButtonCount, ButtonCount},
    {LF3, LF2, LF8, LF7, RF13, RF14, RF15, RF5, RF6, RF7, RF8},
    {LF4, LF5, LF1, LF6, RF10, RF11, RF12, RF1, RF2, RF3, RF4},
    {LT5, LT4, LT1, LT3, LT2, LT6, RT2, RT3, RT1, RT4, RT5},
};

} // namespace

void setupMatrix()
{
    // gpio_init() makes each pin an input that would output low
    for (const uint8_t pin : kRowPins) {
        gpio_init(pin);
        gpio_pull_up(pin);
    }
    for (const uint8_t pin : kColumnPins) {
        gpio_init(pin);
        gpio_pull_up(pin);
    }
    busy_wait_us_32(kSettleUs);
}

uint64_t scanMatrix()
{
    uint64_t pressed = 0;
    for (uint8_t row = 0; row < kRows; row++) {
        gpio_set_dir(kRowPins[row], GPIO_OUT);
        busy_wait_us_32(row == 0 ? kFirstSettleUs : kSettleUs);
        const uint32_t pins = gpio_get_all();
        gpio_set_dir(kRowPins[row], GPIO_IN);

        for (uint8_t column = 0; column < kColumns; column++) {
            if (!(pins >> kColumnPins[column] & 1) && kMatrix[row][column] != ButtonCount)
                pressed |= buttonMask(kMatrix[row][column]);
        }
    }
    return pressed;
}

} // namespace glyph
