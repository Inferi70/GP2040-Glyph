// Runs the original HayBox modes, or the official Glyph firmware's copies of
// them, next to ours and requires the same output. Every deliberate difference
// is written out in expected(); anything else fails.
#include "parity_run.h"

#include "modes/Melee20Button.hpp"
#include "modes/ProjectM.hpp"
#include "modes/RivalsOfAether.hpp"
#include "modes/Ultimate.hpp"

#include <initializer_list>
#include <random>
#include <stdlib.h>
#include <vector>

// Melee follows CarVac's build instead, see genesis_parity_test.cpp. Its left
// stick values where they differ from HayBox's, as distances from center:
static const struct { int fromX, fromY, toX, toY; } meleeSticks[] = {
    {80, 0, 112, 0}, {0, 80, 0, 112}, {56, 56, 56, 61}, {56, 55, 61, 56},                       // no modifier
    {0, 43, 0, 42}, {59, 25, 58, 25}, {49, 42, 49, 41}, {56, 41, 51, 37}, {63, 39, 53, 33},     // ModX
    {51, 43, 51, 42}, {59, 43, 58, 42},                                                         // ModX with B
    {25, 59, 26, 61}, {51, 61, 46, 57}, {39, 63, 36, 55},                                       // ModY
    {47, 57, 46, 57}, {47, 64, 46, 63}, {42, 68, 43, 66}, {36, 70, 37, 70},                     // ModY with B
};

static int withSign(int value, int sign) { return sign < 0 ? -value : value; }

// The original's output with our deliberate changes applied
static Pad expected(int profile, uint64_t b, Pad pad)
{
    if (profile == OursMelee) {
        const bool modX = on(b, LT1), modY = on(b, LT2);
        if ((modX || modY) && on(b, LF1) && on(b, LF3) && pad.leftY == 0) // left and right together keep the modifier
            pad.leftX = withSign(!modY ? 53 : on(b, RF1) ? 80 : 27, pad.leftX) * (pad.leftX != 0);
        else if (modX && !modY && on(b, RF1) && abs(pad.leftX) == 51 && abs(pad.leftY) == 30) // B extends the shield angle
            pad.leftX = withSign(68, pad.leftX), pad.leftY = withSign(41, pad.leftY);
        else if (!(modY && on(b, RF1) && pad.leftY == 0)) // side B with ModY stays at 80
            for (const auto& value : meleeSticks)
                if (abs(pad.leftX) == value.fromX && abs(pad.leftY) == value.fromY) {
                    pad.leftX = withSign(value.toX, pad.leftX);
                    pad.leftY = withSign(value.toY, pad.leftY);
                    break;
                }
        if (abs(pad.cX) == 80) pad.cX = withSign(112, pad.cX);
        if (abs(pad.cY) == 80) pad.cY = withSign(112, pad.cY);
#if GLYPH_FIRMWARE // it leaves out the analog value of a full press; HayBox and ours send it
        if (on(b, LF4)) pad.leftTrigger = 140;
        if (on(b, RF5)) pad.rightTrigger = 140;
#endif
    }
    if (profile == OursRivals) { // sends the usual analog value with a full press; the original sends 0
        pad.leftTrigger = on(b, LF4) ? 140 : 0;
        pad.rightTrigger = on(b, RF5) ? 140 : 0;
    }
    if (profile == OursMelee)
        return pad;
    // Opposite D-pad directions are cleaned too, except in Melee
    if ((pad.dpad & 3) == 3) pad.dpad &= ~3;
    if ((pad.dpad & 12) == 12) pad.dpad &= ~12;
    return pad;
}

static void compare(ControllerMode& mode, int profile, uint64_t buttons, bool lastInputWins)
{
    uint64_t theirs = buttons;
#if !GLYPH_FIRMWARE
    // Original HayBox has Project M's light shield on RF7; the Glyph moved it to RF9
    if (profile == OursProjectM)
        theirs = (buttons & ~(uint64_t{1} << RF9)) | uint64_t{on(buttons, RF9)} << RF7;
#endif
    Pad want = expected(profile, buttons, run(mode, theirs));
    const Pad got = oursResolve(buttons);
#if GLYPH_FIRMWARE
    // The Glyph firmware tests R where HayBox tests light shield for the Project M ledgedash. We follow HayBox.
    if (profile == OursProjectM && on(buttons, LF1) && on(buttons, LF3) && on(buttons, RF5) != on(buttons, RF9))
        want.leftX = got.leftX;
#endif
    if (lastInputWins && ((want.dpad ^ got.dpad) & want.dpad) == 0)
        want.dpad = got.dpad; // expected() assumes neutral cleaning when a D-pad button opposes the C-button layer
    check(want, got, buttons);
}

template <typename Mode>
static Mode makeMode(GameModeConfig& config)
{
    Mode mode;
    mode.SetConfig(config);
    return mode;
}
template <>
Melee20Button makeMode(GameModeConfig& config)
{
    Melee20Button mode;
    mode.SetConfig(config, MeleeOptions{});
    return mode;
}
template <>
ProjectM makeMode(GameModeConfig& config)
{
    ProjectM mode;
    ProjectMOptions options{};
    options.true_z_press = true; // as Jake's newest official firmware does
    mode.SetConfig(config, options);
    return mode;
}

template <typename Mode>
static void compareMode(int profile, std::vector<int> buttons, std::initializer_list<int> plainButtons = {})
{
    // plainButtons change nothing else, so they only join the random part
    unsigned long long states = 0;
    for (const bool lastInputWins : {false, true}) {
        const SocdType type = lastInputWins ? SOCD_2IP : SOCD_NEUTRAL;
        GameModeConfig config = {4, {{BTN_LF3, BTN_LF1, type}, {BTN_LF2, BTN_RF4, type}, {BTN_RT3, BTN_RT5, type},
            {BTN_RT2, BTN_RT4, type}}, 0, {}};
        Mode mode = makeMode<Mode>(config);
        oursStart(profile);
        if (lastInputWins)
            oursLastInputWins();

        if (!lastInputWins) { // every combination
            for (uint64_t bits = 0; bits < uint64_t{1} << buttons.size(); bits++) {
                uint64_t pressed = 0;
                for (size_t i = 0; i < buttons.size(); i++)
                    pressed |= (bits >> i & 1) << buttons[i];
                compare(mode, profile, pressed, lastInputWins);
                states++;
            }
        } else { // the result depends on the order, so press and release at random
            buttons.insert(buttons.end(), plainButtons);
            std::mt19937 random(1);
            uint64_t pressed = 0;
            for (int i = 0; i < 3000000; i++) {
                pressed ^= uint64_t{1} << buttons[random() % buttons.size()];
                compare(mode, profile, pressed, lastInputWins);
                states++;
            }
        }
    }
    printf("profile %d: %llu states compared\n", profile, states);
}

int main(int argc, char** argv)
{
    const int profile = argc > 1 ? atoi(argv[1]) : -1;
    // Buttons that change sticks, triggers or face buttons in every mode
    const std::vector<int> common = {LF1, LF2, LF3, RF4, RT2, RT3, RT4, RT5, LT1, LT2, RT1, RF1, RF2, RF6, RF3, LF4, RF5};
    const auto with = [&](std::vector<int> extra) {
        extra.insert(extra.end(), common.begin(), common.end());
        return extra;
    };
    switch (profile) {
#if GLYPH_FIRMWARE // same button placement as ours, except the Rivals D-pad
        case OursMelee: compareMode<Melee20Button>(profile, with({RF7, RF8}), {LF6, LF7, LF8, LT6, MB4, MB5, MB6, MB7}); break;
        case OursProjectM: compareMode<ProjectM>(profile, with({RF9}), {RF7, RF8, LF6, LF8, MB4, MB5, MB6, MB7}); break;
        case OursUltimate: compareMode<Ultimate>(profile, with({}), {RF7, RF8, LF6, LF8, MB4, MB5, MB6, MB7}); break;
        case OursRivals: compareMode<RivalsOfAether>(profile, with({RF9}), {MB4, MB5, MB6, MB7}); break;
#else // no D-pad buttons, and other menu buttons
        case OursMelee: compareMode<Melee20Button>(profile, with({RF7, RF8})); break;
        case OursProjectM: compareMode<ProjectM>(profile, with({RF9}), {RF8}); break;
        case OursUltimate: compareMode<Ultimate>(profile, with({})); break;
        case OursRivals: compareMode<RivalsOfAether>(profile, with({})); break;
#endif
        default: printf("usage: %s <profile 0 to 3>\n", argv[0]); return 2;
    }
    printf("%d differences\n", failures);
    return failures != 0;
}
