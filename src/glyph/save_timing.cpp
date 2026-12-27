#include "glyph/save_timing.h"

namespace glyph
{

Menu SaveTiming::update(Menu menu, bool pressed, bool console, uint64_t nowUs)
{
    if (pressed || menu != Menu::Closed || lastPressedUs == 0)
        lastPressedUs = nowUs;
    allowed = !console || nowUs - lastPressedUs >= kIdleUs;

    if (menu != Menu::Closing) {
        closing = false;
    } else if (!closing) {
        closing = true;
        closedAtUs = 0;
        allowed = true; // for this pass
    } else if (closedAtUs == 0) { // after the save, which may have taken long
        closedAtUs = nowUs + kWrittenUs;
    } else if (nowUs >= closedAtUs) {
        return Menu::Closed;
    }
    return menu;
}

} // namespace glyph
