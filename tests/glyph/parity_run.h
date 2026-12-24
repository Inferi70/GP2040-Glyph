// Shared by the parity tests: runs a HayBox mode and reports where ours differs.
#pragma once
#include "parity_ours.h"

#include "core/ControllerMode.hpp"

#include <initializer_list>
#include <stdio.h>

// HayBox InputState bits
enum { LF1 = 0, LF2, LF3, LF4, LF6 = 5, LF7, LF8, RF1 = 16, RF2, RF3, RF4, RF5, RF6, RF7, RF8, RF9,
    LT1 = 32, LT2, LT6 = 37, RT1 = 40, RT2, RT3, RT4, RT5, MB1 = 48, MB2, MB3, MB4, MB5, MB6, MB7 };

static bool on(uint64_t buttons, int bit) { return buttons >> bit & 1; }

static Pad toPad(const OutputState& out)
{
    const bool digital[] = {out.a, out.b, out.x, out.y, out.buttonL, out.buttonR, out.triggerLDigital, out.triggerRDigital,
        out.select, out.start, out.leftStickClick, out.rightStickClick, out.home, out.capture};
    Pad pad = {out.leftStickX - 128, out.leftStickY - 128, out.rightStickX - 128, out.rightStickY - 128,
        out.triggerLAnalog, out.triggerRAnalog, 0, 0};
    for (size_t i = 0; i < sizeof(digital); i++)
        pad.buttons |= uint32_t{digital[i]} << i;
    pad.dpad = out.dpadUp | out.dpadDown << 1 | out.dpadLeft << 2 | out.dpadRight << 3;
    return pad;
}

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
    return toPad(out);
}

static bool same(const Pad& a, const Pad& b)
{
    return a.leftX == b.leftX && a.leftY == b.leftY && a.cX == b.cX && a.cY == b.cY && a.leftTrigger == b.leftTrigger &&
        a.rightTrigger == b.rightTrigger && a.buttons == b.buttons && a.dpad == b.dpad;
}

// CarVac's Start and D-pad buttons as the Glyph has them
static uint64_t onGlyph(uint64_t b)
{
    const uint64_t moved = uint64_t{1} << MB1 | uint64_t{1} << MB2 | uint64_t{1} << MB3;
    return (b & ~moved) | uint64_t{on(b, MB1)} << MB7 | uint64_t{on(b, MB2)} << LF6 | uint64_t{on(b, MB3)} << LF8;
}

static int failures = 0;

static void check(const Pad& want, const Pad& got, uint64_t buttons)
{
    if (same(want, got) || failures++ >= 20)
        return;
    printf("buttons %014llx\n", (unsigned long long)buttons);
    for (const Pad& p : {want, got})
        printf("  %s left %d,%d c %d,%d triggers %d,%d buttons %x dpad %x\n", &p == &got ? "got " : "want", p.leftX,
            p.leftY, p.cX, p.cY, p.leftTrigger, p.rightTrigger, p.buttons, p.dpad);
}
