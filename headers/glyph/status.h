#ifndef GLYPH_STATUS_H_
#define GLYPH_STATUS_H_

#include <stdint.h>

namespace glyph
{

// The screen opens and closes the menu. The game gets nothing from then on, until
// GlyphInput has seen it closing and made it Closed.
enum class Menu : uint8_t { Closed, Open, Closing };

// Shared by GlyphInput and the screen, which run on different cores
struct Status {
    volatile uint64_t pressed = 0;    // debounced buttons, as a mask of buttonMask()
    volatile bool tournament = false; // the Ruleset makes the output right now
    volatile Menu menu = Menu::Closed;
};

extern Status status;

} // namespace glyph

#endif
