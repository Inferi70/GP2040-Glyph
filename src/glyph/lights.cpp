#include "glyph/lights.h"

#include "glyph/profiles.h"
#include "glyph/status.h"
#include "storagemanager.h"

namespace glyph
{
namespace
{

// The button above each pair of LEDs, from the official firmware's
// neopixel_definitions.hpp. BoardConfig.h has their places, in the same order.
constexpr Button kPairs[] = {
    MB1, LF4, LF3, LF5, LF2, LF1, LF8, LF7, LF6,
    RF13, RF14, RF15, RF5, RF6, RF7, RF8, RF4, RF3, RF2, RF9, RF1, RF12, RF11, RF16, RF10,
    RT3, RT4, RT5, RT1, RT1, RT2,
    LT6, LT3, LT4, LT5, LT1, LT1, LT2,
};
constexpr uint8_t kLeds = sizeof(kPairs) / sizeof(kPairs[0]) * 2;
static_assert(kLeds == 76 && kLeds <= FRAME_MAX);

// The official firmware allows 5 V and 200 mA and estimates the use with
// FastLED's numbers, in mW at full brightness
constexpr float kLimit = 1000;
constexpr float kIdle = 125 + kLeds * 5;       // the chip, and LEDs that are dark
constexpr uint8_t kPower[4] = {75, 80, 55, 0}; // blue, red and green, from the lowest byte up

} // namespace

void colorButtons(AnimationStation& station, uint32_t* frame)
{
    // Upstream only knows buttons on pins, so its idle timer would never see one of ours
    if (status.pressed != 0) {
        const bool wasIdle = station.IsInIdleTimeout();
        station.WakeFromIdle();
        if (wasIdle)
            station.SetMode(station.GetMode());
    }
    // Off, asleep, or a preview in the web config
    if (station.GetMode() < 0 || station.IsInIdleTimeout() || station.IsTestModeActive())
        return;

    const GlyphOptions& options = Storage::getInstance().getConfig().glyphOptions;
    const GlyphProfile& profile = options.profiles[options.activeProfile];
    const LEDFormat format = static_cast<LEDFormat>(Storage::getInstance().getLedOptions().ledFormat);
    for (uint8_t led = 0; led < kLeds; led++) {
        const uint32_t color = buttonColor(profile, kPairs[led / 2]);
        if (color != 0)
            frame[led] = RGB(color).value(format, station.GetNormalisedBrightness());
    }
}

// Scales by what the frame would need at 100%, so that every Brightness step
// still makes a difference
void limitPower(AnimationStation& station, uint32_t* frame)
{
    float level = station.GetNormalisedBrightness();
    float highest = station.getBrightnessStepSize() * station.getBrightnessSteps() / 255.0f;
    if (level == 0) // dark, or a PC's own colors, which may ignore Brightness
        level = highest = 1;

    uint32_t power = 0;
    for (uint8_t led = 0; led < kLeds; led++) {
        for (uint8_t i = 0; i < 4; i++)
            power += (frame[led] >> i * 8 & 0xFF) * kPower[i];
    }
    const float factor = kLimit / (highest * (kIdle + power / 255.0f / level));
    if (factor >= 1)
        return;
    const uint32_t scale = factor * 65536;
    for (uint8_t led = 0; led < kLeds; led++) {
        uint32_t scaled = 0;
        for (uint8_t i = 0; i < 4; i++)
            scaled |= ((frame[led] >> i * 8 & 0xFF) * scale >> 16) << i * 8;
        frame[led] = scaled;
    }
}

} // namespace glyph
