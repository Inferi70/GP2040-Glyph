#ifndef GLYPH_SAVE_TIMING_H_
#define GLYPH_SAVE_TIMING_H_

#include "glyph/status.h"

#include <stdint.h>

// Decides when the settings may be written to flash. That stops everything for
// almost half a second, so on a console it waits until the game misses nothing:
// while the menu closes, or when no button has been down for a while. No hardware
// calls, so it also runs in the PC tests.
namespace glyph
{

class SaveTiming
{
public:
    static constexpr uint32_t kIdleUs = 10000000;
    static constexpr uint32_t kWrittenUs = 55000; // the flash is written by a timer, a moment after the save

    // Call on every pass. Returns the menu's new state: a menu that is closing is
    // closed, and the game gets the buttons back, once its changes are written.
    Menu update(Menu menu, bool pressed, bool console, uint64_t nowUs);

    // Whether a save that waits may go on in this pass
    bool canSave() const { return allowed; }

private:
    bool allowed = true;
    bool closing = false;
    uint64_t closedAtUs = 0;
    uint64_t lastPressedUs = 0;
};

} // namespace glyph

#endif
