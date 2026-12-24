#include "drivers/gamecube/gamecube_protocol.h"

namespace gamecube
{

namespace
{

// Upstream's center is not a whole coordinate: 127 and a half
uint8_t axisX(uint16_t value) { return value == GAMEPAD_JOYSTICK_MID ? 128 : value >> 8; }
uint8_t axisY(uint16_t value) { return value == GAMEPAD_JOYSTICK_MID ? 128 : 255 - (value >> 8); }

// Some Profiles and macros press L or R without an analog value
uint8_t trigger(uint8_t value, bool pressed) { return pressed && value == 0 ? 255 : value; }

} // namespace

void packReport(const GamepadState& state, uint8_t (&report)[ReportSize])
{
    const auto button = [&state](uint32_t mask) { return (state.buttons & mask) != 0; };
    const auto dpad = [&state](uint8_t mask) { return (state.dpad & mask) != 0; };

    report[0] = button(GAMEPAD_MASK_B1) | button(GAMEPAD_MASK_B2) << 1 | button(GAMEPAD_MASK_B3) << 2 |
        button(GAMEPAD_MASK_B4) << 3 | button(GAMEPAD_MASK_S2) << 4;
    report[1] = (dpad(GAMEPAD_MASK_LEFT) || button(GAMEPAD_MASK_S1)) |
        (dpad(GAMEPAD_MASK_RIGHT) || button(GAMEPAD_MASK_A1)) << 1 | dpad(GAMEPAD_MASK_DOWN) << 2 |
        dpad(GAMEPAD_MASK_UP) << 3 | button(GAMEPAD_MASK_R1) << 4 | button(GAMEPAD_MASK_R2) << 5 |
        button(GAMEPAD_MASK_L2) << 6 | 0x80;
    report[2] = axisX(state.lx);
    report[3] = axisY(state.ly);
    report[4] = axisX(state.rx);
    report[5] = axisY(state.ry);
    report[6] = trigger(state.lt, button(GAMEPAD_MASK_L2));
    report[7] = trigger(state.rt, button(GAMEPAD_MASK_R2));
}

} // namespace gamecube
