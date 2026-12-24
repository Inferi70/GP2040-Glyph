#ifndef GLYPH_MENU_BUTTONS_H_
#define GLYPH_MENU_BUTTONS_H_

#include "enums.pb.h"

#include <stdint.h>

// Turns MB1 to MB4 into menu actions. No hardware calls, so it also runs in the PC tests.
namespace glyph
{

class MenuButtons
{
public:
    static constexpr uint32_t kOpenUs = 500000; // hold MB1 this long, so a stray tap does nothing
    static constexpr uint32_t kRepeatDelayUs = 400000, kRepeatUs = 80000;

    // Call on every pass with the debounced buttons. `open` is whether the menu shows.
    GpioAction update(uint64_t pressed, bool open, uint64_t nowUs);

private:
    uint64_t previous = 0;
    uint64_t nextUs = 0;                     // when the held button acts next
    GpioAction repeated = GpioAction::NONE;  // what it does then
};

} // namespace glyph

#endif
