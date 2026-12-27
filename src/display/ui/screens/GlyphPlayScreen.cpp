#include "GlyphPlayScreen.h"

#include "drivermanager.h"
#include "glyph/controllers.h"
#include "glyph/profiles.h"
#include "glyph/status.h"
#include "storagemanager.h"

#include <algorithm>
#include <ctype.h>

static constexpr size_t kColumns = 21;

// Measured on a photo of a Glyph, and flatter to leave room for the text above and
// below. The menu buttons have no place here.
static constexpr struct { glyph::Button button; uint8_t x, y, radius; } kPositions[] = {
    {glyph::LF4, 6, 26, 3}, {glyph::LF3, 16, 21, 3}, {glyph::LF2, 26, 20, 3}, {glyph::LF1, 35, 24, 3}, {glyph::LF5, 24, 28, 3},
    {glyph::LF8, 35, 15, 3}, {glyph::LF7, 45, 17, 3}, {glyph::LF6, 54, 22, 3},
    {glyph::RF1, 93, 24, 3}, {glyph::RF2, 102, 20, 3}, {glyph::RF3, 112, 21, 3}, {glyph::RF4, 122, 26, 3},
    {glyph::RF5, 93, 15, 3}, {glyph::RF6, 102, 11, 3}, {glyph::RF7, 112, 12, 3}, {glyph::RF8, 122, 17, 3}, {glyph::RF9, 101, 29, 3},
    {glyph::RF10, 62, 27, 3}, {glyph::RF11, 72, 23, 3}, {glyph::RF12, 82, 23, 3},
    {glyph::RF13, 62, 18, 3}, {glyph::RF14, 72, 14, 3}, {glyph::RF15, 82, 14, 3}, {glyph::RF16, 71, 32, 3},
    {glyph::LT1, 38, 46, 3}, {glyph::LT2, 46, 51, 3}, {glyph::LT3, 47, 42, 3}, {glyph::LT4, 39, 38, 3}, {glyph::LT5, 30, 41, 3},
    {glyph::LT6, 58, 44, 4},
    {glyph::RT1, 90, 46, 3}, {glyph::RT2, 82, 51, 3}, {glyph::RT3, 81, 42, 3}, {glyph::RT4, 89, 38, 3}, {glyph::RT5, 98, 41, 3},
};

void GlyphPlayScreen::drawButtons(GPGFX* renderer, uint64_t shown, uint64_t pressed) {
    for (const auto& position : kPositions) {
        const uint64_t mask = glyph::buttonMask(position.button);
        if (shown & mask)
            renderer->drawEllipse(position.x, position.y, position.radius, position.radius, 1, (pressed & mask) != 0);
    }
}

void GlyphPlayScreen::drawSmallButtons(GPGFX* renderer, uint8_t x, uint8_t y, uint64_t shown) {
    for (const auto& position : kPositions) {
        const uint8_t middleX = x + position.x / 2, middleY = y + position.y / 2;
        const uint8_t reach = shown & glyph::buttonMask(position.button) ? 1 : 0;
        for (uint8_t row = middleY - reach; row <= middleY + reach; row++) {
            for (uint8_t column = middleX - reach; column <= middleX + reach; column++)
                renderer->drawPixel(column, row, 1);
        }
    }
}

uint64_t GlyphPlayScreen::usedButtons(const GlyphProfile& profile) {
    uint64_t used = 0;
    for (uint8_t button = 0; button < glyph::ButtonCount; button++) {
        if (profile.buttons.bytes[button] != static_cast<uint8_t>(glyph::Function::None))
            used |= glyph::buttonMask(static_cast<glyph::Button>(button));
    }
    return used;
}

std::string GlyphPlayScreen::upperCase(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return toupper(c); });
    return text;
}

void GlyphPlayScreen::drawScreen() {
    const GlyphOptions& options = Storage::getInstance().getConfig().glyphOptions;
    const GlyphProfile& profile = options.profiles[options.activeProfile];
    const InputMode mode = DriverManager::getInstance().getInputMode();
    const std::string plug = upperCase(glyph::controllerName(
        glyph::controllerFor(Storage::getInstance().getGamepadOptions(), mode))).substr(0, kColumns / 2);

    getRenderer()->drawText(0, 0, upperCase(profile.name).substr(0, kColumns - 1 - plug.size()));
    getRenderer()->drawText(kColumns - plug.size(), 0, plug);

    if (glyph::status.tournament)
        getRenderer()->drawText(0, 7, "TOURNAMENT");

    if (!options.buttonViewer)
        return;
    const uint64_t pressed = glyph::status.pressed;
    drawButtons(getRenderer(), usedButtons(profile) | pressed, pressed);
}
