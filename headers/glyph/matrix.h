#ifndef GLYPH_MATRIX_H_
#define GLYPH_MATRIX_H_

#include <stdint.h>

namespace glyph
{

void setupMatrix();

// The buttons held right now, without debouncing, as a mask of buttonMask()
uint64_t scanMatrix();

} // namespace glyph

#endif
