#ifndef GLYPH_STATUS_H_
#define GLYPH_STATUS_H_

#include <stdint.h>

namespace glyph
{

// What GlyphInput tells the screen, which runs on the other core
struct Status {
    volatile uint64_t pressed = 0;    // debounced buttons, as a mask of buttonMask()
    volatile bool tournament = false; // the Ruleset makes the output right now
};

extern Status status;

} // namespace glyph

#endif
