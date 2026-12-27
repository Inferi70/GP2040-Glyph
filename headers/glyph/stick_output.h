#ifndef GLYPH_STICK_OUTPUT_H_
#define GLYPH_STICK_OUTPUT_H_

#include "glyph/controllers.h"

#include <stdint.h>

// Turns a stick value for USB into what upstream's driver needs to send exactly
// that part of its controller's range. The only place that knows these ranges.
// No hardware calls, so it also runs in the PC tests.
namespace glyph
{

enum class StickAxis : uint8_t { LeftX, LeftY, RightX, RightY };

// An axis as the driver sends it, before it turns y around: right and down count up
struct StickRange {
    uint8_t bits;
    uint16_t center;
    uint16_t back, forward; // steps to the left or up end, and to the right or down end
};

StickRange stickRange(const Controller& controller, StickAxis axis);

// The steps that a value is a part of. A center between two halves of an even
// range leaves one step more on one side, and only full tilt goes there.
uint16_t stickSteps(const StickRange& range, bool forward);

// `tilt` is -FullTilt to FullTilt, up and right positive. Returns the axis as in GamepadState.
uint16_t stickOutput(const Controller& controller, StickAxis axis, int32_t tilt);

} // namespace glyph

#endif
