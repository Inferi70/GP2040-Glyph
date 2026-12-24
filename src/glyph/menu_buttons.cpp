#include "glyph/menu_buttons.h"

#include "glyph/profiles.h"

namespace glyph
{

// Only a new press starts anything, so a button held while the menu opens or closes is ignored
GpioAction MenuButtons::update(uint64_t pressed, bool open, uint64_t nowUs)
{
    static constexpr struct { Button button; GpioAction action; } kActions[] = {
        {MB1, GpioAction::MENU_NAVIGATION_BACK}, {MB2, GpioAction::MENU_NAVIGATION_UP},
        {MB3, GpioAction::MENU_NAVIGATION_DOWN}, {MB4, GpioAction::MENU_NAVIGATION_SELECT},
    };
    const uint64_t started = pressed & ~previous, ended = previous & ~pressed;
    previous = pressed;

    if (!open) {
        if (started & buttonMask(MB1)) {
            repeated = GpioAction::MENU_NAVIGATION_TOGGLE;
            nextUs = nowUs + kOpenUs;
        }
        if (repeated != GpioAction::MENU_NAVIGATION_TOGGLE || !(pressed & buttonMask(MB1)) || nowUs < nextUs)
            return GpioAction::NONE;
        repeated = GpioAction::NONE;
        return GpioAction::MENU_NAVIGATION_TOGGLE;
    }

    for (const auto& entry : kActions) {
        if (started & buttonMask(entry.button)) {
            const bool repeats = entry.button == MB2 || entry.button == MB3;
            repeated = repeats ? entry.action : GpioAction::NONE;
            nextUs = nowUs + kRepeatDelayUs;
            return entry.action;
        }
        if (ended & buttonMask(entry.button) && repeated == entry.action)
            repeated = GpioAction::NONE;
    }
    if (repeated == GpioAction::NONE || repeated == GpioAction::MENU_NAVIGATION_TOGGLE || nowUs < nextUs)
        return GpioAction::NONE;
    nextUs = nowUs + kRepeatUs;
    return repeated;
}

} // namespace glyph
