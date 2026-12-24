#include "GlyphPlayScreen.h"

#include "drivermanager.h"
#include "glyph/plugs.h"
#include "glyph/profiles.h"
#include "glyph/status.h"
#include "storagemanager.h"

#include <algorithm>
#include <ctype.h>

static constexpr size_t kColumns = 21;

// From the official firmware's button_positions.hpp, a little flatter to leave
// room for the text above and below. The menu buttons have no place there.
static constexpr struct { glyph::Button button; uint8_t x, y; } kPositions[] = {
    {glyph::LF4, 6, 26}, {glyph::LF3, 15, 21}, {glyph::LF2, 25, 20}, {glyph::LF1, 35, 24}, {glyph::LF5, 24, 29},
    {glyph::LF8, 35, 15}, {glyph::LF7, 46, 17}, {glyph::LF6, 55, 22},
    {glyph::RF1, 93, 24}, {glyph::RF2, 102, 21}, {glyph::RF3, 112, 22}, {glyph::RF4, 122, 26},
    {glyph::RF5, 93, 15}, {glyph::RF6, 102, 12}, {glyph::RF7, 112, 13}, {glyph::RF8, 122, 17}, {glyph::RF9, 101, 30},
    {glyph::RF10, 64, 27}, {glyph::RF11, 74, 22}, {glyph::RF12, 84, 22},
    {glyph::RF13, 64, 18}, {glyph::RF14, 74, 14}, {glyph::RF15, 84, 14}, {glyph::RF16, 72, 31},
    {glyph::LT1, 38, 46}, {glyph::LT2, 46, 51}, {glyph::LT3, 46, 41}, {glyph::LT4, 38, 36}, {glyph::LT5, 30, 41},
    {glyph::LT6, 59, 45},
    {glyph::RT1, 90, 46}, {glyph::RT2, 82, 51}, {glyph::RT3, 82, 41}, {glyph::RT4, 90, 36}, {glyph::RT5, 98, 41},
};

void GlyphPlayScreen::drawButtons(GPGFX* renderer, uint64_t shown, uint64_t pressed) {
    for (const auto& position : kPositions) {
        const uint64_t mask = glyph::buttonMask(position.button);
        if (shown & mask)
            renderer->drawEllipse(position.x, position.y, 3, 3, 1, (pressed & mask) != 0);
    }
}

std::string GlyphPlayScreen::upperCase(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return toupper(c); });
    return text;
}

void GlyphPlayScreen::drawScreen() {
    const GlyphOptions& options = Storage::getInstance().getConfig().glyphOptions;
    const GlyphProfile& profile = options.profiles[options.activeProfile];
    const InputMode mode = DriverManager::getInstance().getInputMode();
    const std::string plug = upperCase(glyph::plugName(mode,
        glyph::plugType(Storage::getInstance().getGamepadOptions(), mode))).substr(0, kColumns / 2);

    getRenderer()->drawText(0, 0, upperCase(profile.name).substr(0, kColumns - 1 - plug.size()));
    getRenderer()->drawText(kColumns - plug.size(), 0, plug);

    if (glyph::status.tournament)
        getRenderer()->drawText(0, 7, "TOURNAMENT");

    if (!options.buttonViewer)
        return;
    uint64_t used = 0;
    for (uint8_t button = 0; button < glyph::ButtonCount; button++) {
        if (profile.buttons.bytes[button] != static_cast<uint8_t>(glyph::Function::None))
            used |= glyph::buttonMask(static_cast<glyph::Button>(button));
    }
    const uint64_t pressed = glyph::status.pressed;
    drawButtons(getRenderer(), used | pressed, pressed);
}
