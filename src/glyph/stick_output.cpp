#include "glyph/stick_output.h"

#include "drivers/switch2pro/Switch2ProDescriptors.h"

#include <algorithm>

namespace glyph
{
namespace
{

// A stick's calibration as the Switch 2 driver reports it. y points up.
struct Calibration { uint16_t x, y, right, up, left, down; };

Calibration readCalibration(const uint8_t* flash)
{
    const auto pair = [flash](uint8_t at, uint16_t& first, uint16_t& second) {
        const uint8_t* bytes = flash + 0x28 + at;
        first = bytes[0] | (bytes[1] & 0xF) << 8;
        second = bytes[1] >> 4 | bytes[2] << 4;
    };
    Calibration result;
    pair(0, result.x, result.y);
    pair(3, result.right, result.up);
    pair(6, result.left, result.down);
    return result;
}

StickRange switch2Range(uint8_t type, bool rightStick, bool vertical)
{
    constexpr uint16_t last = SWITCH2_PRO_STICK_MAX;
    // A single Joy-Con 2 is held sideways, so the driver turns its stick
    if (type == SWITCH2_PRO_IDENTITY_JOYCON2_LEFT) {
        const Calibration stick = readCalibration(switch2_joycon2_left_flash_13080);
        if (vertical)
            return {12, static_cast<uint16_t>(last - stick.x), stick.right, stick.left};
        return {12, static_cast<uint16_t>(last - stick.y), stick.up, stick.down};
    }
    if (type == SWITCH2_PRO_IDENTITY_JOYCON2_RIGHT) {
        const Calibration stick = readCalibration(switch2_joycon2_right_flash_13080);
        if (vertical)
            return {12, stick.x, stick.left, stick.right};
        return {12, stick.y, stick.down, stick.up};
    }
    const Calibration stick = readCalibration(rightStick ? switch2pro_flash_130c0 : switch2pro_flash_13080);
    if (vertical)
        return {12, static_cast<uint16_t>(last - stick.y), stick.up, stick.down};
    return {12, stick.x, stick.left, stick.right};
}

} // namespace

StickRange stickRange(InputMode mode, uint8_t type, StickAxis axis)
{
    const bool vertical = axis == StickAxis::LeftY || axis == StickAxis::RightY;
    switch (mode) {
        case INPUT_MODE_SWITCH_PRO: {
            // factoryConfigData in SwitchProDriver.h. The driver turns the stick of a single Joy-Con with
            // 65535 - y on the left one and 65535 - x on the right one, which moves the center by a step.
            const bool turned = type == (vertical ? SWITCH_PRO_CONTROLLER_TYPE_JOYCON_LEFT : SWITCH_PRO_CONTROLLER_TYPE_JOYCON_RIGHT);
            return {12, static_cast<uint16_t>(turned ? 2047 : 2048), 1700, 1700};
        }
        case INPUT_MODE_SWITCH2_PRO:
            return switch2Range(type, axis == StickAxis::RightX || axis == StickAxis::RightY, vertical);
        case INPUT_MODE_XINPUT:
        case INPUT_MODE_XBONE:
        case INPUT_MODE_XBOXORIGINAL:
            if (vertical)
                return {16, 32767, 32767, 32768};
            return {16, 32768, 32768, 32767};
        case INPUT_MODE_SINPUT:
            return {16, 32768, 32768, 32767};
        case INPUT_MODE_PS3:
            if (type == INPUT_MODE_DEVICE_TYPE_WHEEL)
                return {10, 512, 512, 511};
            return {8, 128, 128, 127};
        default: // the others with a stick; the rest ignore it
            return {8, 128, 128, 127};
    }
}

uint16_t stickSteps(const StickRange& range, bool forward)
{
    // A calibration has a range of its own for each side
    const bool calibrated = range.bits == 12;
    return calibrated ? (forward ? range.forward : range.back) : std::min(range.back, range.forward);
}

// Upstream's scaleAxis() in absolute_analog.cpp with finer values, each controller's real range and equal sides
uint16_t stickOutput(InputMode mode, uint8_t type, StickAxis axis, int32_t tilt)
{
    const StickRange range = stickRange(mode, type, axis);
    const bool vertical = axis == StickAxis::LeftY || axis == StickAxis::RightY;
    const bool forward = vertical ? tilt < 0 : tilt > 0;
    const uint32_t size = std::min<uint32_t>(tilt < 0 ? -tilt : tilt, FullTilt);
    const uint16_t steps = size == FullTilt ? (forward ? range.forward : range.back) :
        (size * stickSteps(range, forward) + FullTilt / 2) / FullTilt;
    return (forward ? range.center + steps : range.center - steps) << (16 - range.bits);
}

} // namespace glyph
