// Runs the original HayBox modes, or the official Glyph firmware's copies of
// them, next to ours and requires the same output. Every deliberate difference
// is written out in expected(); anything else fails.
#include "parity_ours.h"

#include "modes/Melee20Button.hpp"
#include "modes/ProjectM.hpp"
#include "modes/RivalsOfAether.hpp"
#include "modes/Ultimate.hpp"

#include <initializer_list>
#include <random>
#include <stdio.h>
#include <stdlib.h>
#include <vector>

// HayBox InputState bits
enum { LF1 = 0, LF2, LF3, LF4, LF6 = 5, LF7, LF8, RF1 = 16, RF2, RF3, RF4, RF5, RF6, RF7, RF8, RF9,
    LT1 = 32, LT2, LT6 = 37, RT1 = 40, RT2, RT3, RT4, RT5, MB4 = 51, MB5, MB6, MB7 };

static bool on(uint64_t buttons, int bit) { return buttons >> bit & 1; }

static Pad run(ControllerMode& mode, uint64_t buttons)
{
    InputState in;
    in.buttons = buttons;
    OutputState out;
#if GLYPH_FIRMWARE
    mode.UpdateOutputs(in, out, COMMS_BACKEND_UNSPECIFIED);
#else
    mode.UpdateOutputs(in, out);
#endif
    const bool digital[] = {out.a, out.b, out.x, out.y, out.buttonL, out.buttonR, out.triggerLDigital, out.triggerRDigital,
        out.select, out.start, out.leftStickClick, out.rightStickClick, out.home, out.capture};
    Pad pad = {out.leftStickX - 128, out.leftStickY - 128, out.rightStickX - 128, out.rightStickY - 128,
        out.triggerLAnalog, out.triggerRAnalog, 0, 0};
    for (size_t i = 0; i < sizeof(digital); i++)
        pad.buttons |= uint32_t{digital[i]} << i;
    pad.dpad = out.dpadUp | out.dpadDown << 1 | out.dpadLeft << 2 | out.dpadRight << 3;
    return pad;
}

static int scaled(int value, int from, int to) { return value == from ? to : value == -from ? -to : value; }

// The original's output with our deliberate changes applied
static Pad expected(int profile, uint64_t b, Pad pad)
{
    if (profile == OursMelee) {
        const bool modX = on(b, LT1), modY = on(b, LT2);
        const bool ledgedash = on(b, LF1) && on(b, LF3) && pad.leftY == 0;
        // The rim is 112 instead of 80
        if ((!modX && !modY) || ledgedash) {
            pad.leftX = scaled(pad.leftX, 80, 112);
            pad.leftY = scaled(pad.leftY, 80, 112);
        }
        pad.cX = scaled(pad.cX, 80, 112);
        pad.cY = scaled(pad.cY, 80, 112);
        // Values the Ruleset forbids
        if (pad.leftX == 0) pad.leftY = scaled(pad.leftY, 43, 42);
        if (abs(pad.leftX) == 39 && abs(pad.leftY) == 63) pad.leftX = scaled(pad.leftX, 39, 41);
        if (abs(pad.leftX) == 42 && abs(pad.leftY) == 68) {
            pad.leftX = scaled(pad.leftX, 42, 43);
            pad.leftY = scaled(pad.leftY, 68, 66);
        }
#if GLYPH_FIRMWARE // it leaves out the analog value of a full press; HayBox and ours send it
        if (on(b, LF4)) pad.leftTrigger = 140;
        if (on(b, RF5)) pad.rightTrigger = 140;
#endif
    }
    if (profile == OursRivals) { // sends the usual analog value with a full press; the original sends 0
        pad.leftTrigger = on(b, LF4) ? 140 : 0;
        pad.rightTrigger = on(b, RF5) ? 140 : 0;
    }
    // Opposite D-pad directions are cleaned too
    if ((pad.dpad & 3) == 3) pad.dpad &= ~3;
    if ((pad.dpad & 12) == 12) pad.dpad &= ~12;
    return pad;
}

static bool same(const Pad& a, const Pad& b)
{
    return a.leftX == b.leftX && a.leftY == b.leftY && a.cX == b.cX && a.cY == b.cY && a.leftTrigger == b.leftTrigger &&
        a.rightTrigger == b.rightTrigger && a.buttons == b.buttons && a.dpad == b.dpad;
}

static int failures = 0;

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
    if (same(want, got))
        return;
    if (failures++ < 20) {
        printf("profile %d buttons %014llx last-wins %d\n", profile, (unsigned long long)buttons, lastInputWins);
        for (const Pad& p : {want, got})
            printf("  %s left %d,%d c %d,%d triggers %d,%d buttons %x dpad %x\n", &p == &got ? "got " : "    ", p.leftX,
                p.leftY, p.cX, p.cY, p.leftTrigger, p.rightTrigger, p.buttons, p.dpad);
    }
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
    mode.SetConfig(config, ProjectMOptions{});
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
        oursStart(profile, lastInputWins);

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
