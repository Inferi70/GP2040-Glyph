#include "drivers/switchpro/SwitchProDescriptors.h"
#include "glyph/stick_output.h"

#include <fstream>
#include <initializer_list>
#include <iterator>
#include <regex>
#include <set>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <string.h>

using namespace glyph;

static int failures = 0;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); \
            failures++; \
        } \
    } while (0)

// What each driver does with an axis of upstream's state, copied from src/drivers. Up is positive in the result.
static int byteX(uint16_t v) { return v >> 8; }
static int byteY(uint16_t v) { return 255 - (v >> 8); } // sent as v >> 8, which points down
static int ps3X(uint16_t v) { return v == 0x7FFF ? 0x80 : v >> 8; }
static int ps3Y(uint16_t v) { return 255 - (v == 0x7FFF ? 0x80 : v >> 8); }
static int wheel(uint16_t v) { return v == 0x7FFF ? 0x200 : v >> 6; }
static int xinputX(uint16_t v) { return v == 0x7FFF ? 0 : static_cast<int16_t>(v + INT16_MIN); }
static int xboxX(uint16_t v) { return static_cast<int16_t>(static_cast<int16_t>(v) + INT16_MIN); }
static int xboxY(uint16_t v) { return static_cast<int16_t>(static_cast<int16_t>(~v) + INT16_MIN); }
static int sinputX(uint16_t v) { return static_cast<int16_t>(v - 0x8000); }
static int sinputY(uint16_t v) { return -static_cast<int16_t>(v - 0x8000); }
static int clampPro(int v) { return v < 348 ? 348 : v > 3748 ? 3748 : v; }
static int proX(uint16_t v) { return clampPro(v >> 4); }
static int proY(uint16_t v) { return -clampPro(v >> 4) & 0xFFF; }
static int proTurned(uint16_t v) { return clampPro((0xFFFF - v) >> 4); }
static int proTurnedY(uint16_t v) { return -clampPro((0xFFFF - v) >> 4) & 0xFFF; }
static int switch2X(uint16_t v) { return v >> 4; }
static int switch2Y(uint16_t v) { return 0xFFF - (v >> 4); }
static int switch2Turned(uint16_t v) { return (0xFFFF - v) >> 4; }
static int switch2TurnedY(uint16_t v) { return 0xFFF - ((0xFFFF - v) >> 4); }

struct Case {
    const char* name;
    InputMode mode;
    uint8_t type;
    StickAxis axis;
    int (*driver)(uint16_t);
    int center, low, high; // what the driver sends at rest and at both ends
    int missing;           // a step upstream can't send; the center if there is none
};

constexpr auto LX = StickAxis::LeftX, LY = StickAxis::LeftY, RX = StickAxis::RightX, RY = StickAxis::RightY;
constexpr uint8_t kGameCube = SWITCH2_PRO_IDENTITY_GAMECUBE, kLeft2 = SWITCH2_PRO_IDENTITY_JOYCON2_LEFT, kRight2 = SWITCH2_PRO_IDENTITY_JOYCON2_RIGHT;
constexpr uint8_t kN64 = SWITCH_PRO_CONTROLLER_TYPE_N64, kPair = SWITCH_PRO_CONTROLLER_TYPE_JOYCON_PAIR;

static const Case kCases[] = {
    {"PS4 x", INPUT_MODE_PS4, 0, LX, byteX, 128, 0, 255, 128},
    {"PS5 right x", INPUT_MODE_PS5, 0, RX, byteX, 128, 0, 255, 128},
    {"Generic x", INPUT_MODE_GENERIC, 0, LX, byteX, 128, 0, 255, 128},
    {"old Switch x", INPUT_MODE_SWITCH, 0, LX, byteX, 128, 0, 255, 128},
    {"PS4 y", INPUT_MODE_PS4, 0, LY, byteY, 127, 0, 255, 127},
    {"PS5 right y", INPUT_MODE_PS5, 0, RY, byteY, 127, 0, 255, 127},
    {"PS3 x", INPUT_MODE_PS3, 0, LX, ps3X, 128, 0, 255, 128},
    {"PS3 y", INPUT_MODE_PS3, 0, RY, ps3Y, 127, 0, 255, 127},
    {"PS3 wheel", INPUT_MODE_PS3, INPUT_MODE_DEVICE_TYPE_WHEEL, LX, wheel, 512, 0, 1023, 512},
    {"XInput x", INPUT_MODE_XINPUT, 0, LX, xinputX, 0, -32768, 32767, -1},
    {"XInput y", INPUT_MODE_XINPUT, 0, LY, xboxY, 0, -32768, 32767, 0},
    {"Xbox One right x", INPUT_MODE_XBONE, 0, RX, xinputX, 0, -32768, 32767, -1},
    {"Xbox One right y", INPUT_MODE_XBONE, 0, RY, xboxY, 0, -32768, 32767, 0},
    {"Original Xbox x", INPUT_MODE_XBOXORIGINAL, 0, LX, xboxX, 0, -32768, 32767, 0},
    {"Original Xbox y", INPUT_MODE_XBOXORIGINAL, 0, LY, xboxY, 0, -32768, 32767, 0},
    {"SInput x", INPUT_MODE_SINPUT, 0, LX, sinputX, 0, -32768, 32767, 0},
    {"SInput y", INPUT_MODE_SINPUT, 0, RY, sinputY, 0, -32767, 32768, 0},
    {"Switch Pro x", INPUT_MODE_SWITCH_PRO, 0, LX, proX, 2048, 348, 3748, 2048},
    {"Switch Pro y", INPUT_MODE_SWITCH_PRO, 0, LY, proY, 2048, 348, 3748, 2048},
    {"N64 x", INPUT_MODE_SWITCH_PRO, kN64, LX, proX, 2048, 348, 3748, 2048},
    {"Joy-Con pair right y", INPUT_MODE_SWITCH_PRO, kPair, RY, proY, 2048, 348, 3748, 2048},
    // Held sideways, so the driver turns the stick: up is the stick's right on the left Joy-Con, its left on the right one
    {"Joy-Con left y", INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_JOYCON_LEFT, LY, proTurned, 2048, 348, 3748, 2048},
    {"Joy-Con left x", INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_JOYCON_LEFT, LX, proY, 2048, 348, 3748, 2048},
    {"Joy-Con right y", INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_JOYCON_RIGHT, LY, proX, 2048, 348, 3748, 2048},
    {"Joy-Con right x", INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_JOYCON_RIGHT, LX, proTurnedY, 2048, 348, 3748, 2048},
    // The centers and ranges in the calibration it reports
    {"Switch 2 left x", INPUT_MODE_SWITCH2_PRO, 0, LX, switch2X, 1980, 1980 - 1582, 1980 + 1615, 1980},
    {"Switch 2 left y", INPUT_MODE_SWITCH2_PRO, 0, LY, switch2Y, 2137, 2137 - 1561, 2137 + 1521, 2137},
    {"Switch 2 right x", INPUT_MODE_SWITCH2_PRO, 0, RX, switch2X, 2163, 2163 - 1578, 2163 + 1525, 2163},
    {"Switch 2 right y", INPUT_MODE_SWITCH2_PRO, 0, RY, switch2Y, 2083, 2083 - 1605, 2083 + 1541, 2083},
    {"Switch 2 as GameCube", INPUT_MODE_SWITCH2_PRO, kGameCube, LX, switch2X, 1980, 1980 - 1582, 1980 + 1615, 1980},
    {"Joy-Con 2 left y", INPUT_MODE_SWITCH2_PRO, kLeft2, LY, switch2Turned, 2045, 2045 - 1210, 2045 + 1190, 2045},
    {"Joy-Con 2 left x", INPUT_MODE_SWITCH2_PRO, kLeft2, LX, switch2Y, 2130, 2130 - 1222, 2130 + 1188, 2130},
    {"Joy-Con 2 right y", INPUT_MODE_SWITCH2_PRO, kRight2, LY, switch2X, 2059, 2059 - 1202, 2059 + 1163, 2059},
    {"Joy-Con 2 right x", INPUT_MODE_SWITCH2_PRO, kRight2, LX, switch2TurnedY, 1996, 1996 - 1170, 1996 + 1237, 1996},
};

// Upstream's calibration of the Switch Pro Controller is a private member of its driver, so stickRange() has the
// numbers too. This reads them from the driver's file, and fails if upstream changes them or the way they are written.
template <typename Config>
static bool readSwitchPro(const std::string& source, const std::string& name, Config& config)
{
    std::smatch array;
    if (!std::regex_search(source, array, std::regex("uint8_t " + name + "\\[\\w+\\] = \\{([^}]*)\\}")))
        return false;
    const std::string list = std::regex_replace(array[1].str(), std::regex("//[^\n]*|\\s"), "") + ",";
    uint8_t* bytes = reinterpret_cast<uint8_t*>(&config);
    size_t size = 0;
    for (size_t at = 0, end; at < list.size() && size < sizeof(config); at = end + 1, size++) {
        end = list.find(',', at);
        bytes[size] = strtoul(list.c_str() + at, nullptr, 16); // the device type is no number, and not needed here
    }
    return size > offsetof(Config, motionCalibration);
}

template <typename Calibration>
static void testSwitchProStick(Calibration calibration, StickAxis x, StickAxis y)
{
    const Controller& pro = *findController(INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_PRO);
    uint16_t low[2], center[2], high[2];
    calibration.getRealMin(low[0], low[1]);
    calibration.getCenter(center[0], center[1]);
    calibration.getRealMax(high[0], high[1]);
    const StickRange across = stickRange(pro, x), upright = stickRange(pro, y);
    CHECK(across.center == center[0] && across.center - across.back == low[0] && across.center + across.forward == high[0]);
    // The controller counts up, and a StickRange down. Its center is the same from both ends.
    CHECK(upright.center == center[1] && upright.center + upright.back == high[1] && upright.center - upright.forward == low[1]);
}

static void testSwitchProCalibration()
{
    std::ifstream file(SWITCH_PRO_DRIVER);
    const std::string source{std::istreambuf_iterator<char>(file), {}};
    static SwitchFactoryConfig factory;
    static SwitchUserCalibration user;
    CHECK(readSwitchPro(source, "factoryConfigData", factory) && readSwitchPro(source, "userCalibrationData", user));
    testSwitchProStick(factory.leftStickCalibration, StickAxis::LeftX, StickAxis::LeftY);
    testSwitchProStick(factory.rightStickCalibration, StickAxis::RightX, StickAxis::RightY);
    // The console prefers these
    CHECK(user.leftCalibrationMagic[0] == 0xB2 && user.leftCalibrationMagic[1] == 0xA1);
    CHECK(user.rightCalibrationMagic[0] == 0xB2 && user.rightCalibrationMagic[1] == 0xA1);
    testSwitchProStick(user.leftCalibration, StickAxis::LeftX, StickAxis::LeftY);
    testSwitchProStick(user.rightCalibration, StickAxis::RightX, StickAxis::RightY);
}

int main()
{
    testSwitchProCalibration();
    for (const Case& c : kCases) {
        const auto sent = [&](int32_t tilt) { return c.driver(stickOutput(*findController(c.mode, c.type), c.axis, tilt)); };
        // Down is positive in some of the turned ones
        const int up = sent(FullTilt) > c.center ? 1 : -1;
        const bool uneven = c.mode == INPUT_MODE_SWITCH2_PRO; // each side has a range of its own
        const int bySide[] = {up > 0 ? c.high - c.center : c.center - c.low, up > 0 ? c.center - c.low : c.high - c.center};

        std::set<int> reached = {sent(0)};
        CHECK(sent(0) == c.center);
        CHECK(sent(FullTilt) == (up > 0 ? c.high : c.low) && sent(-FullTilt) == (up > 0 ? c.low : c.high));
        int last[] = {0, 0}, wrong = 0;
        for (int32_t tilt = 1; tilt <= FullTilt; tilt++) {
            const int steps[] = {(sent(tilt) - c.center) * up, (c.center - sent(-tilt)) * up};
            for (int side = 0; side < 2; side++) {
                reached.insert(c.center + (side ? -up : up) * steps[side]);
                const bool atRest = c.missing == c.center + (side ? -up : up) && c.missing != c.center && steps[side] == 0;
                wrong += steps[side] < last[side] && !atRest;
                last[side] = steps[side];
                // The nearest step to this part of the range, so both sides are the same part of theirs
                const int range = uneven ? bySide[side] : bySide[0] < bySide[1] ? bySide[0] : bySide[1];
                if (tilt < FullTilt && !atRest)
                    wrong += 2 * llabs(int64_t{steps[side]} * FullTilt - int64_t{tilt} * range) > FullTilt;
            }
        }
        const size_t all = c.high - c.low + 1 - (c.missing != c.center);
        if (wrong || reached.size() != all || *reached.begin() != c.low || *reached.rbegin() != c.high || (c.missing != c.center && reached.count(c.missing))) {
            printf("%s: %d wrong, %d of %d steps, %d to %d\n", c.name, wrong, (int)reached.size(), (int)all, *reached.begin(), *reached.rbegin());
            failures++;
        }
        printf("%-22s %5d steps, %d to %d, center %d\n", c.name, (int)reached.size(), *reached.begin(), *reached.rbegin(), sent(0));
    }

    // Ultimate's ModY + side: step 860 of 1,700 on both sides
    const Controller& pro = *findController(INPUT_MODE_SWITCH_PRO, 0);
    CHECK(proX(stickOutput(pro, LX, 33153)) == 2908 && proX(stickOutput(pro, LX, -33153)) == 1188);
    // Input Modes without a stick get something harmless
    CHECK(stickOutput(*findController(INPUT_MODE_KEYBOARD, 0), LX, 0) == 0x8000);

    printf("%d failures\n", failures);
    return failures != 0;
}
