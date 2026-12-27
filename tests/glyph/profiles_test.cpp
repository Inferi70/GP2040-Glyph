#include "glyph/menu_buttons.h"
#include "glyph/profiles.h"
#include "glyph/save_timing.h"
#include "glyph/stick_output.h"

#include "gamepad/GamepadState.h"
#include "pb_decode.h"
#include "pb_encode.h"

#include <algorithm>
#include <initializer_list>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utility>

using namespace glyph;

static int failures = 0;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); \
            failures++; \
        } \
    } while (0)

enum { MeleeIndex, BrawlIndex, UltimateIndex, RivalsIndex, Rivals2Index, Smash64Index, SplitFgcIndex, FgcIndex };

static uint64_t press(std::initializer_list<Button> buttons)
{
    uint64_t pressed = 0;
    for (const Button button : buttons)
        pressed |= buttonMask(button);
    return pressed;
}

static Output once(const GlyphProfile& profile, std::initializer_list<Button> buttons)
{
    return ProfileResolver().resolve(profile, press(buttons));
}

static Output onceUsb(const GlyphProfile& profile, std::initializer_list<Button> buttons)
{
    return ProfileResolver().resolve(profile, press(buttons), StickList::Usb);
}

static StickValues gameCubeSticks(const GlyphProfile& profile)
{
    StickValues sticks;
    memcpy(&sticks, profile.sticks.bytes, sizeof(sticks));
    return sticks;
}

static UsbStickValues usbSticks(const GlyphProfile& profile)
{
    UsbStickValues sticks;
    memcpy(&sticks, profile.usbSticks.bytes, sizeof(sticks));
    return sticks;
}

static void setFunction(GlyphProfile& profile, Button button, Function function)
{
    profile.buttons.bytes[button] = static_cast<uint8_t>(function);
}

static bool left(const Output& output, int x, int y) { return output.leftX == x && output.leftY == y; }

static void testRemaps()
{
    GlyphProfile melee = builtInProfile(MeleeIndex);
    CHECK(once(melee, {RT1}).buttons == GAMEPAD_MASK_B1);
    CHECK(once(melee, {LF5}).buttons == 0);

    // A swap
    setFunction(melee, RT1, Function::B2);
    setFunction(melee, RF1, Function::B1);
    CHECK(once(melee, {RT1}).buttons == GAMEPAD_MASK_B2);
    CHECK(once(melee, {RF1}).buttons == GAMEPAD_MASK_B1);
    // Stick values follow the function, not the button: ModY with B
    CHECK(left(once(melee, {LT2, LF1, RT1}), 80, 0));
    CHECK(left(once(melee, {LT2, LF1, RF1}), 27, 0));

    // Two buttons on one function, and one turned off
    setFunction(melee, LF5, Function::ModX);
    setFunction(melee, LT1, Function::None);
    CHECK(left(once(melee, {LF5, LF1}), 53, 0));
    CHECK(left(once(melee, {LT1, LF1}), 112, 0));

    // Every upstream button is reachable with the right mask
    for (uint8_t bit = 0; bit < 32; bit++) {
        if (bit >= 16 && bit < 20)
            continue; // D-pad directions as buttons
        const uint8_t function = static_cast<uint8_t>(bit < 16 ? Function::B1 : Function::E1) + (bit < 16 ? bit : bit - 20);
        setFunction(melee, RF16, static_cast<Function>(function));
        CHECK(once(melee, {RF16}).buttons == uint32_t{1} << bit);
    }

    // Split FGC as its players asked for it
    const GlyphProfile split = builtInProfile(SplitFgcIndex);
    static constexpr struct { Button button; uint32_t sends; } kSplit[] = {
        {RF5, GAMEPAD_MASK_B3}, {RF6, GAMEPAD_MASK_B4}, {RF7, GAMEPAD_MASK_R1}, {RF8, GAMEPAD_MASK_L1},
        {RF1, GAMEPAD_MASK_B1}, {RF2, GAMEPAD_MASK_B2}, {RF3, GAMEPAD_MASK_R2}, {RF4, GAMEPAD_MASK_L2},
        {RT1, GAMEPAD_MASK_L3}, {RT5, GAMEPAD_MASK_R3}, {RF10, GAMEPAD_MASK_A1}, {MB6, GAMEPAD_MASK_S1}, {MB7, GAMEPAD_MASK_S2},
    };
    for (const auto& entry : kSplit)
        CHECK(once(split, {entry.button}).buttons == entry.sends);
    CHECK(once(split, {LT1, LF3}).dpad == (GAMEPAD_MASK_UP | GAMEPAD_MASK_LEFT) && once(split, {LF2, LF1}).dpad == (GAMEPAD_MASK_DOWN | GAMEPAD_MASK_RIGHT));
    CHECK(once(split, {MB5}).fn && once(split, {LF5, RF9, MB4}).buttons == 0);
}

// Which button does what in each built-in Profile, and whether it sends analog triggers. After a change on purpose, put
// the printed number in here.
static void testLayouts()
{
    static constexpr uint32_t kLayouts[] = {
        0xe8b05713, 0xbff573c7, 0x7bd2dcf7, 0x3841ca5e, 0x3841ca5e, 0x39406f38, 0x48eda50e, 0xdc2e1939};
    static_assert(sizeof(kLayouts) / sizeof(kLayouts[0]) == BuiltInProfileCount);
    for (uint8_t i = 0; i < BuiltInProfileCount; i++) {
        const GlyphProfile profile = builtInProfile(i);
        uint32_t sum = profile.analogTriggers;
        for (const uint8_t function : profile.buttons.bytes)
            sum = sum * 16777619 ^ function;
        if (sum != kLayouts[i]) {
            printf("the layout of %s is another one: 0x%08x\n", profile.name, (unsigned)sum);
            failures++;
        }
    }
}

static void testOppositeDirections()
{
    GlyphProfile fgc = builtInProfile(FgcIndex); // each group has its own buttons here
    const struct { SocdAxis axis; Button positive, negative; } axes[] = {
        {DpadVertical, LT1, LF2}, {DpadHorizontal, LF1, LF3},
        {LeftStickVertical, LT6, LF7}, {LeftStickHorizontal, LF6, LF8},
        {CStickVertical, RT4, RT2}, {CStickHorizontal, RT5, RT3},
    };
    const auto value = [](const Output& o, SocdAxis axis) {
        const auto bit = [&o](uint8_t mask) { return (o.dpad & mask) != 0; };
        const int values[] = {bit(GAMEPAD_MASK_UP) - bit(GAMEPAD_MASK_DOWN), bit(GAMEPAD_MASK_RIGHT) - bit(GAMEPAD_MASK_LEFT),
            o.leftY, o.leftX, o.cY, o.cX};
        return (values[axis] > 0) - (values[axis] < 0);
    };

    for (const auto& a : axes) {
        const uint64_t positive = buttonMask(a.positive), both = positive | buttonMask(a.negative);
        const auto held = [&](SOCDAxisMode mode, uint64_t first) {
            GlyphProfile profile = fgc;
            profile.socd.bytes[a.axis] = mode;
            ProfileResolver resolver;
            CHECK(value(resolver.resolve(profile, first), a.axis) == (first == positive ? 1 : -1));
            const int result = value(resolver.resolve(profile, both), a.axis);
            CHECK(value(resolver.resolve(profile, both), a.axis) == result); // stays while held
            CHECK(value(resolver.resolve(profile, first), a.axis) == (first == positive ? 1 : -1));
            CHECK(value(resolver.resolve(profile, 0), a.axis) == 0);
            return result;
        };
        const uint64_t negative = both & ~positive;
        const bool vertical = a.axis % 2 == 0;
        CHECK(held(SOCD_AXIS_MODE_NEUTRAL, positive) == 0);
        CHECK(held(SOCD_AXIS_MODE_LAST_WIN, positive) == -1);
        CHECK(held(SOCD_AXIS_MODE_LAST_WIN, negative) == 1);
        CHECK(held(SOCD_AXIS_MODE_FIRST_WIN, positive) == 1);
        CHECK(held(SOCD_AXIS_MODE_FIRST_WIN, negative) == -1);
        CHECK(held(SOCD_AXIS_MODE_UP_PRIORITY, negative) == (vertical ? 1 : 0));
        CHECK(held(SOCD_AXIS_MODE_OFF, positive) == 0); // a stick cannot point both ways
    }

    // The groups keep separate settings and histories
    fgc.socd.bytes[DpadHorizontal] = SOCD_AXIS_MODE_LAST_WIN;
    fgc.socd.bytes[LeftStickHorizontal] = SOCD_AXIS_MODE_LAST_WIN;
    ProfileResolver resolver;
    resolver.resolve(fgc, press({LF3, LF6})); // D-pad left, stick right
    const Output output = resolver.resolve(fgc, press({LF3, LF1, LF6, LF8, RT3, RT5}));
    CHECK(output.dpad == GAMEPAD_MASK_RIGHT);
    CHECK(output.leftX == -127);
    CHECK(output.cX == 0);

    // A D-pad does send both directions with cleaning off
    fgc.socd.bytes[DpadHorizontal] = SOCD_AXIS_MODE_OFF;
    CHECK(once(fgc, {LF3, LF1}).dpad == (GAMEPAD_MASK_LEFT | GAMEPAD_MASK_RIGHT));
}

static void testSticks()
{
    // Melee, spot checks; the Genesis parity test covers the rest
    const GlyphProfile melee = builtInProfile(MeleeIndex);
    CHECK(left(once(melee, {}), 0, 0));
    CHECK(left(once(melee, {LF3}), -112, 0));
    CHECK(left(once(melee, {LF1, LF3}), 0, 0));
    CHECK(left(once(melee, {LF1, LF2, RF5}), 61, -56)); // shield drop
    CHECK(left(once(melee, {LT1, LF2}), 0, -42));
    CHECK(left(once(melee, {LT2, LF1, RF4, RT3}), 36, 55));
    CHECK(left(once(melee, {LT2, LF1, RF4, RT3, RF1}), 43, 66));
    GlyphProfile wider = melee;
    wider.wavedash = static_cast<uint8_t>(Wavedash::Wider);
    CHECK(left(once(melee, {LT1, LF1, LF2, RF5}), 51, -30));
    CHECK(left(once(wider, {LT1, LF1, LF2, RF5}), 54, -25));
    CHECK(left(once(wider, {LT1, LF1, LF2, RF5, RF1}), 72, -34));
    CHECK(once(melee, {RF7}).rightTrigger == 49);
    CHECK(once(melee, {RF7, RF8}).rightTrigger == 94);
    CHECK(once(melee, {RF8, RF5}).rightTrigger == 140);

    // Both modifiers turn the C buttons into a D-pad
    const Output layer = once(melee, {LT1, LT2, RT4});
    CHECK(layer.dpad == GAMEPAD_MASK_UP && layer.cY == 0);

    // Rivals 2: every coordinate, since no other firmware has these values
    const GlyphProfile rivals2 = builtInProfile(Rivals2Index);
    CHECK(left(once(rivals2, {LF1, RF4}), 127, 127));
    CHECK(left(once(rivals2, {LT1, LF1}), 106, 0));
    CHECK(left(once(rivals2, {LT1, RF4}), 0, 96));
    CHECK(left(once(rivals2, {LT2, LF1}), 66, 0));
    CHECK(left(once(rivals2, {LT2, RF4}), 0, 92));
    const struct { Button c; int modXx, modXy, modYx, modYy; } angles[] = {
        {ButtonCount, 82, 44, 65, 127}, {RT5, 74, 65, 70, 81}, {RT4, 71, 56, 67, 87}, {RT3, 75, 52, 66, 99}, {RT2, 71, 44, 66, 116},
    };
    for (const auto& a : angles) { // ButtonCount is no button
        CHECK(left(once(rivals2, {LT1, LF1, RF4, a.c}), a.modXx, a.modXy));
        CHECK(left(once(rivals2, {LT2, LF3, LF2, a.c}), -a.modYx, -a.modYy));
    }

    // The parity test covers Official. It keeps the player's own values, and the shields stay theirs.
    GlyphProfile official = rivals2;
    official.sticks.bytes[offsetof(StickValues, modX)] = 99;
    official.sticks.bytes[offsetof(StickValues, lightShield)] = 60;
    setFunction(official, RF9, Function::LightShield);
    const GlyphProfile own = official;
    official.rivals2Sticks = static_cast<uint8_t>(Rivals2Sticks::Official);
    ProfileResolver resolver;
    CHECK(left(resolver.resolve(official, press({LT1, LF1})), 85, 0));
    CHECK(resolver.resolve(official, press({RF9})).rightTrigger == 60);
    CHECK(memcmp(official.sticks.bytes, own.sticks.bytes, sizeof(own.sticks.bytes)) == 0);
    official.rivals2Sticks = static_cast<uint8_t>(Rivals2Sticks::Ours);
    CHECK(left(resolver.resolve(official, press({LT1, LF1})), 99, 0));
    // It is for Rivals 2 only, and Rivals 2 has no Wider
    GlyphProfile rivals = builtInProfile(RivalsIndex);
    rivals.rivals2Sticks = 1;
    CHECK(left(once(rivals, {LT1, LF1}), 66, 0));
    official.wavedash = static_cast<uint8_t>(Wavedash::Wider);
    CHECK(left(once(official, {LT1, LF1, LF2, RF5}), 82, -44));

    // Unset values fall back to the plain stick, and each direction has its own
    GlyphProfile custom = builtInProfile(FgcIndex);
    setFunction(custom, LT3, Function::ModX);
    StickValues sticks;
    memcpy(&sticks, custom.sticks.bytes, sizeof(sticks));
    sticks.up = 10;
    sticks.down = 20;
    sticks.left = 30;
    sticks.right = 40;
    memcpy(custom.sticks.bytes, &sticks, sizeof(sticks));
    CHECK(left(once(custom, {LT6, LF6, LT3}), 40, 10));
    CHECK(left(once(custom, {LF7, LF8}), -30, -20));

    // Smash64's D-pad has buttons of its own, and the stick does not press it
    const GlyphProfile smash64 = builtInProfile(Smash64Index);
    CHECK(once(smash64, {LF3, LF2}).dpad == 0 && once(smash64, {LF1, RF4}).dpad == 0);
    CHECK(left(once(smash64, {LF3, LF2}), -127, -127));
    CHECK(once(smash64, {LF8, LF7}).dpad == (GAMEPAD_MASK_LEFT | GAMEPAD_MASK_DOWN));
    CHECK(once(smash64, {LF6, LT6}).dpad == (GAMEPAD_MASK_RIGHT | GAMEPAD_MASK_UP));
    CHECK(left(once(smash64, {LF8, LF7}), 0, 0));

    // L1, L3 and R3 are on the same buttons in both
    for (const uint8_t index : {BrawlIndex, UltimateIndex}) {
        const GlyphProfile profile = builtInProfile(index);
        CHECK(once(profile, {LT5}).buttons == GAMEPAD_MASK_L1);
        CHECK(once(profile, {LT3}).buttons == GAMEPAD_MASK_L3);
        CHECK(once(profile, {LT4}).buttons == GAMEPAD_MASK_R3);
    }
    CHECK(once(builtInProfile(BrawlIndex), {RF3}).buttons == GAMEPAD_MASK_R1);
}

// A Profile value as the part of full tilt it is on a PC now
static int part(int value) { return (value * 65535 + 63) / 127; }

static void testUsbSticks()
{
    // Full directions and the C-stick go all the way, whatever they are on a GameCube
    for (uint8_t i = 0; i < BuiltInProfileCount; i++) {
        const GlyphProfile profile = builtInProfile(i);
        const UsbStickValues usb = usbSticks(profile);
        CHECK(usb.up == 65535 && usb.down == 65535 && usb.left == 65535 && usb.right == 65535 && usb.cStick == 65535);
        CHECK(usb.lightShield == 0 && usb.midShield == 0); // one list for all consoles
    }
    // The rest keeps the tilt it has on a PC
    const GlyphProfile rivals = builtInProfile(RivalsIndex);
    CHECK(left(onceUsb(rivals, {LF1}), 65535, 0) && left(onceUsb(rivals, {LF3, LF2}), -65535, -65535));
    CHECK(onceUsb(rivals, {RT3}).cX == -65535 && onceUsb(rivals, {RT4}).cY == 65535);
    CHECK(left(onceUsb(rivals, {LT1, LF1}), part(66), 0) && left(onceUsb(rivals, {LT2, LF3, RF4, RT4}), -part(45), part(63)));
    CHECK(left(once(rivals, {LF1}), 100, 0) && left(once(rivals, {LT1, LF1}), 66, 0)); // the GameCube has its own
    CHECK(onceUsb(rivals, {}).leftX == 0 && onceUsb(rivals, {RF5}).rightTrigger == 140);

    // Wider replaces the same two angles
    GlyphProfile melee = builtInProfile(MeleeIndex);
    CHECK(left(onceUsb(melee, {LT1, LF1, LF2, RF5}), part(51), -part(30)));
    melee.wavedash = static_cast<uint8_t>(Wavedash::Wider);
    CHECK(left(onceUsb(melee, {LT1, LF1, LF2, RF5}), part(54), -part(25)) && left(onceUsb(melee, {LT1, LF1, LF2, RF5, RF1}), part(72), -part(34)));

    // Real GameCube mode, Tournament and Official use the GameCube list
    CHECK(!usesUsbSticks(melee, INPUT_MODE_XINPUT) && !usesUsbSticks(melee, INPUT_MODE_SWITCH2_PRO));
    melee.tournament = false;
    CHECK(usesUsbSticks(melee, INPUT_MODE_XINPUT) && usesUsbSticks(melee, INPUT_MODE_SWITCH2_PRO) && !usesUsbSticks(melee, INPUT_MODE_GAMECUBE));
    GlyphProfile rivals2 = builtInProfile(Rivals2Index);
    CHECK(usesUsbSticks(rivals2, INPUT_MODE_PS4) && !usesUsbSticks(rivals2, INPUT_MODE_GAMECUBE));
    rivals2.rivals2Sticks = static_cast<uint8_t>(Rivals2Sticks::Official);
    CHECK(!usesUsbSticks(rivals2, INPUT_MODE_PS4));

    // A list of its own: changing one leaves the other
    GlyphProfile custom = builtInProfile(BrawlIndex);
    UsbStickValues own = usbSticks(custom);
    own.modX.side = 12345;
    memcpy(custom.usbSticks.bytes, &own, sizeof(own));
    CHECK(left(onceUsb(custom, {LT1, LF3}), -12345, 0) && left(once(custom, {LT1, LF3}), -70, 0));
}

// What Ultimate reads, as measured in the game. Below 24 is 0, 120 is the most.
static int readNumber(double value) { return value < 24 ? 0 : value > 120 ? 120 : static_cast<int>(value); }

static void readGameCube(int x, int y, int& readX, int& readY)
{
    const auto scale = [](int value) { return value > 15 ? (value - 15) * 2.314 : 0; };
    const double length = sqrt(scale(x) * scale(x) + scale(y) * scale(y)), pull = length > 129.6 ? 129.6 / length : 1;
    readX = readNumber(scale(x) * pull);
    readY = readNumber(scale(y) * pull);
}

static int readPro(StickAxis axis, int32_t tilt)
{
    const bool cStick = axis == StickAxis::RightX || axis == StickAxis::RightY;
    const int step = abs((stickOutput(*findController(INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_PRO), axis, tilt) >> 4) - 2048);
    return cStick ? readNumber(step / 1700.0 * 136.56 - 6.828) : readNumber(step / 1700.0 * 140.326 - 10.521);
}

// The built-in Ultimate reads the same over a Switch Pro Controller as over a GameCube one, with every combination of buttons
static void testUltimate()
{
    const GlyphProfile ultimate = builtInProfile(UltimateIndex);
    const std::initializer_list<Button> buttons = {LF1, LF2, LF3, RF4, LT1, LT2, RT1, RF1, RF5, RT2, RT3, RT4, RT5};
    int wrong = 0;
    for (uint32_t bits = 0; bits < 1u << buttons.size(); bits++) {
        uint64_t pressed = 0;
        for (size_t i = 0; i < buttons.size(); i++)
            pressed |= bits >> i & 1 ? buttonMask(buttons.begin()[i]) : 0;
        const Output gc = ProfileResolver().resolve(ultimate, pressed), usb = ProfileResolver().resolve(ultimate, pressed, StickList::Usb);
        int x, y, cX, cY;
        readGameCube(abs(gc.leftX), abs(gc.leftY), x, y);
        readGameCube(abs(gc.cX), abs(gc.cY), cX, cY);
        for (const int side : {1, -1}) {
            wrong += readPro(StickAxis::LeftX, side * usb.leftX) != x || readPro(StickAxis::LeftY, side * usb.leftY) != y;
            wrong += readPro(StickAxis::RightX, side * usb.cX) != cX || readPro(StickAxis::RightY, side * usb.cY) != cY;
        }
        wrong += gc.leftX * usb.leftX < 0 || gc.leftY * usb.leftY < 0 || gc.cX * usb.cX < 0 || gc.cY * usb.cY < 0;
    }
    if (wrong) {
        printf("Ultimate: %d positions read differently\n", wrong);
        failures++;
    }
    CHECK(onceUsb(ultimate, {LT2, LF1}).leftX == 33153 && onceUsb(ultimate, {LT2, LF3}).leftX == -33153); // reads 60
    CHECK(readPro(StickAxis::LeftX, 33153) == 60 && readPro(StickAxis::LeftX, -33153) == 60);
}

// Settings from before the USB list: it is made from the Profile's own GameCube values
static void testUsbConversion()
{
    static GlyphOptions options = GlyphOptions_init_zero;
    options = GlyphOptions_init_zero;
    initOptions(options);
    const auto change = [](GlyphProfile& profile, void (*edit)(StickValues&)) {
        StickValues sticks = gameCubeSticks(profile);
        edit(sticks);
        memcpy(profile.sticks.bytes, &sticks, sizeof(sticks));
    };
    change(options.profiles[BrawlIndex], [](StickValues& s) { s.up = 90; s.modX.side = 71; s.cStick = 101; });
    change(options.profiles[UltimateIndex], [](StickValues& s) { s.right = 101; s.modY.side = 42; s.modX.diagonalA.y = 30; s.diagonalDown = {80, 80}; });
    for (pb_size_t i = 0; i < options.profiles_count; i++)
        options.profiles[i].has_usbSticks = false;
    options.profiles[FgcIndex].has_usbSticks = true;
    options.profiles[FgcIndex].usbSticks.size = 5; // damaged
    initOptions(options);

    for (const uint8_t same : {MeleeIndex, RivalsIndex, Rivals2Index, Smash64Index, FgcIndex}) {
        const GlyphProfile fresh = builtInProfile(same);
        CHECK(options.profiles[same].has_usbSticks && options.profiles[same].usbSticks.size == sizeof(UsbStickValues));
        CHECK(memcmp(options.profiles[same].usbSticks.bytes, fresh.usbSticks.bytes, sizeof(fresh.usbSticks.bytes)) == 0);
    }
    const UsbStickValues brawl = usbSticks(options.profiles[BrawlIndex]);
    CHECK(brawl.up == part(90) && brawl.down == 65535 && brawl.modX.side == part(71) && brawl.cStick == part(101) && brawl.modY.side == part(35));
    CHECK(brawl.modX.sideA == 0); // not set stays not set

    // Ultimate's own USB values, only where the player changed nothing. A point counts as one value.
    const UsbStickValues ultimate = usbSticks(options.profiles[UltimateIndex]), builtIn = usbSticks(builtInProfile(UltimateIndex));
    CHECK(ultimate.right == part(101) && ultimate.left == 65535 && ultimate.modY.side == part(42) && ultimate.modY.sideA == builtIn.modY.sideA);
    CHECK(ultimate.modX.diagonalA.x == part(36) && ultimate.modX.diagonalA.y == part(30));
    CHECK(ultimate.diagonalDown.x == part(80) && ultimate.diagonalUp.x == builtIn.diagonalUp.x && builtIn.diagonalUp.x != 0);

    // Only once: a USB value the player set stays when the GameCube value changes
    UsbStickValues own = brawl;
    own.modX.side = 1;
    memcpy(options.profiles[BrawlIndex].usbSticks.bytes, &own, sizeof(own));
    change(options.profiles[BrawlIndex], [](StickValues& s) { s.modX.side = 72; });
    initOptions(options);
    CHECK(usbSticks(options.profiles[BrawlIndex]).modX.side == 1);
}

// The largest settings a Glyph can have. The firmware checks the same at build time.
static void testRoom()
{
    CHECK(sizeof(StickValues) == 85 && sizeof(UsbStickValues) == 170);
    CHECK(sizeof(GlyphOptions{}.profiles) / sizeof(GlyphProfile) == 20);
    CHECK(Config_size - HETriggerOptions_size + 20 <= 32768);
}

static void testSettings()
{
    static GlyphOptions options = GlyphOptions_init_zero;
    initOptions(options);
    CHECK(options.profiles_count == BuiltInProfileCount);
    CHECK(options.activeProfile == 0);
    CHECK(strcmp(options.profiles[0].name, "Melee") == 0);
    CHECK(options.profiles[0].tournament && !options.profiles[1].tournament);
    CHECK(options.profiles[Smash64Index].lastInputMode == INPUT_MODE_SWITCH_PRO);
    CHECK(options.profiles[Smash64Index].lastInputType == SWITCH_PRO_CONTROLLER_TYPE_N64);
    CHECK(options.profiles[0].lastInputMode == INPUT_MODE_CONFIG); // never used
    CHECK(options.buttonViewer);

    // The Ruleset allows one button per output, so a second one turns Tournament off
    CHECK(buttonsFollowRuleset(options.profiles[0]) && hasRuleset(options.profiles[0]) && !hasRuleset(options.profiles[1]));
    static GlyphOptions remapped = options;
    setFunction(remapped.profiles[0], RF16, Function::Turbo); // MB2 has it too, but it does nothing
    initOptions(remapped);
    CHECK(remapped.profiles[0].tournament);
    setFunction(remapped.profiles[0], RF16, Function::B1);
    initOptions(remapped);
    CHECK(!remapped.profiles[0].tournament);

    // Edits survive saving and loading
    options.activeProfile = 3;
    options.profiles[2].sticks.bytes[0] = 77;
    options.profiles[0].tournament = false;
    options.profiles[0].wavedash = static_cast<uint8_t>(Wavedash::Wider);
    options.profiles[Rivals2Index].rivals2Sticks = static_cast<uint8_t>(Rivals2Sticks::Official);
    static uint8_t buffer[GlyphOptions_size];
    pb_ostream_t out = pb_ostream_from_buffer(buffer, sizeof(buffer));
    CHECK(pb_encode(&out, GlyphOptions_fields, &options));
    static GlyphOptions loaded = GlyphOptions_init_zero;
    pb_istream_t in = pb_istream_from_buffer(buffer, out.bytes_written);
    CHECK(pb_decode(&in, GlyphOptions_fields, &loaded));
    initOptions(loaded);
    static uint8_t again[GlyphOptions_size];
    pb_ostream_t out2 = pb_ostream_from_buffer(again, sizeof(again));
    CHECK(pb_encode(&out2, GlyphOptions_fields, &loaded));
    CHECK(out2.bytes_written == out.bytes_written && memcmp(again, buffer, out.bytes_written) == 0);
    CHECK(loaded.activeProfile == 3 && loaded.profiles[2].sticks.bytes[0] == 77 && !loaded.profiles[0].tournament);
    CHECK(loaded.profiles[0].wavedash == static_cast<uint8_t>(Wavedash::Wider));
    CHECK(loaded.profiles[Rivals2Index].rivals2Sticks == static_cast<uint8_t>(Rivals2Sticks::Official));

    // A Profile saved before Official existed gets Ours, also if it was a Melee Profile with Wider once
    static GlyphOptions old = GlyphOptions_init_zero;
    old = options;
    GlyphProfile& oldRivals2 = old.profiles[Rivals2Index];
    oldRivals2.has_rivals2Sticks = false;
    oldRivals2.wavedash = static_cast<uint8_t>(Wavedash::Wider);
    oldRivals2.sticks.bytes[offsetof(StickValues, modX)] = 99;
    pb_ostream_t oldOut = pb_ostream_from_buffer(again, sizeof(again));
    CHECK(pb_encode(&oldOut, GlyphOptions_fields, &old));
    old = GlyphOptions_init_zero;
    pb_istream_t oldIn = pb_istream_from_buffer(again, oldOut.bytes_written);
    CHECK(pb_decode(&oldIn, GlyphOptions_fields, &old));
    CHECK(!oldRivals2.has_rivals2Sticks);
    initOptions(old);
    CHECK(oldRivals2.has_rivals2Sticks && oldRivals2.rivals2Sticks == static_cast<uint8_t>(Rivals2Sticks::Ours));
    CHECK(left(once(oldRivals2, {LT1, LF1}), 99, 0));

    // Damaged settings are replaced, the rest is kept
    GlyphProfile& damaged = loaded.profiles[2];
    damaged.buttons.bytes[RT1] = 255;
    damaged.socd.bytes[0] = 99;
    damaged.sticks.bytes[1] = 200;
    damaged.palette.size = 0;
    damaged.wavedash = 9;
    damaged.rivals2Sticks = 9;
    damaged.tournament = true; // Ultimate has no Ruleset
    loaded.profiles[1].game = 99;
    loaded.activeProfile = 20;
    initOptions(loaded);
    CHECK(damaged.buttons.bytes[RT1] == 0);
    CHECK(damaged.socd.bytes[0] == SOCD_AXIS_MODE_NEUTRAL);
    CHECK(damaged.sticks.bytes[0] == 77 && damaged.sticks.bytes[1] == 127);
    CHECK(damaged.palette.size == 48 && damaged.palette.bytes[3] == 0x22);
    CHECK(!damaged.tournament);
    CHECK(damaged.wavedash == static_cast<uint8_t>(Wavedash::Legacy));
    CHECK(damaged.rivals2Sticks == static_cast<uint8_t>(Rivals2Sticks::Ours));
    CHECK(loaded.profiles[1].game == static_cast<uint8_t>(Game::Melee));
    CHECK(loaded.activeProfile == 0);
}

// A field that has grown since the settings were saved: what was saved stays, the rest is as in the built-in Profile
static void testGrownFields()
{
    static GlyphOptions options = GlyphOptions_init_zero;
    initOptions(options);
    GlyphProfile& profile = options.profiles[UltimateIndex];
    const GlyphProfile fresh = profile;
    setFunction(profile, LF1, Function::B3);
    profile.buttons.size -= 2;
    profile.buttons.bytes[ButtonCount - 1] = 0; // what is after the end is not read
    profile.sticks.bytes[GLYPH_STICK_UP] = 77;
    profile.sticks.size -= 2;
    setStickValue(profile, StickList::Usb, GLYPH_STICK_UP, 1234);
    profile.usbSticks.size -= 4;
    memset(profile.usbSticks.bytes + profile.usbSticks.size, 0xFF, 4);
    initOptions(options);
    CHECK(profile.buttons.size == ButtonCount && profile.buttons.bytes[LF1] == static_cast<uint8_t>(Function::B3));
    CHECK(profile.buttons.bytes[ButtonCount - 1] == fresh.buttons.bytes[ButtonCount - 1]);
    CHECK(profile.sticks.size == sizeof(StickValues) && profile.sticks.bytes[GLYPH_STICK_UP] == 77);
    CHECK(stickValue(profile, StickList::Usb, GLYPH_STICK_UP) == 1234);
    CHECK(profile.usbSticks.size == fresh.usbSticks.size);
    CHECK(memcmp(profile.usbSticks.bytes + 2, fresh.usbSticks.bytes + 2, sizeof(fresh.usbSticks.bytes) - 2) == 0);
}

// An older backup or firmware has none of the fields that came later: the first built-in Profile of the game fills them in
static void testMissingFields()
{
    static GlyphOptions options = GlyphOptions_init_zero;
    for (const uint8_t index : {MeleeIndex, BrawlIndex, UltimateIndex, RivalsIndex, Rivals2Index, Smash64Index, SplitFgcIndex}) {
        const GlyphProfile fresh = builtInProfile(index);
        options.profiles[0] = GlyphProfile_init_zero;
        options.profiles[0].has_game = true;
        options.profiles[0].game = fresh.game;
        options.profiles_count = 1;
        initOptions(options);
        const GlyphProfile& filled = options.profiles[0];
        CHECK(strcmp(filled.name, fresh.name) == 0 && filled.tournament == fresh.tournament && filled.analogTriggers == fresh.analogTriggers);
        CHECK(filled.lastInputMode == fresh.lastInputMode && filled.lastInputType == fresh.lastInputType);
        CHECK(filled.has_name && filled.has_tournament && filled.has_analogTriggers && filled.has_lastInputMode && filled.has_lastInputType);
        CHECK(memcmp(filled.buttons.bytes, fresh.buttons.bytes, sizeof(fresh.buttons.bytes)) == 0);
    }

    // What is there but cannot be used is replaced too, so that the web config takes its own settings back
    const GlyphProfile ultimate = builtInProfile(UltimateIndex);
    options.profiles[0] = ultimate;
    for (const char* name : {"", "   ", "caf\xc3\xa9"}) {
        strcpy(options.profiles[0].name, name);
        initOptions(options);
        CHECK(strcmp(options.profiles[0].name, ultimate.name) == 0);
    }
    for (const uint8_t place : {GLYPH_STICK_UP, GLYPH_STICK_DOWN, GLYPH_STICK_LEFT, GLYPH_STICK_RIGHT, GLYPH_STICK_C_STICK, GLYPH_STICK_LIGHT_SHIELD, GLYPH_STICK_MID_SHIELD}) {
        for (const StickList list : {StickList::GameCube, StickList::Usb}) {
            setStickValue(options.profiles[0], list, place, 0);
            CHECK(invalidField(options.profiles[0]) != nullptr);
            initOptions(options);
            CHECK(invalidField(options.profiles[0]) == nullptr && stickValue(options.profiles[0], list, place) == stickValue(ultimate, list, place));
        }
    }
}

static void testReset()
{
    static GlyphOptions options = GlyphOptions_init_zero;
    initOptions(options);
    // Split FGC and FGC are the same game, but each gets its own buttons back
    for (const uint8_t index : {SplitFgcIndex, FgcIndex}) {
        setFunction(options.profiles[index], RF1, Function::Fn);
        resetProfile(options, index);
        const GlyphProfile fresh = builtInProfile(index);
        CHECK(memcmp(options.profiles[index].buttons.bytes, fresh.buttons.bytes, sizeof(fresh.buttons.bytes)) == 0);
    }
    // Also after the web config has moved them
    std::swap(options.profiles[SplitFgcIndex], options.profiles[FgcIndex]);
    setFunction(options.profiles[SplitFgcIndex], RT1, Function::Fn);
    resetProfile(options, SplitFgcIndex);
    CHECK(options.profiles[SplitFgcIndex].buttons.bytes[RT1] == static_cast<uint8_t>(Function::R3));
    // With a name of its own, one that was not moved still gets the buttons of its place
    std::swap(options.profiles[SplitFgcIndex], options.profiles[FgcIndex]);
    strcpy(options.profiles[FgcIndex].name, "Mine");
    resetProfile(options, FgcIndex);
    CHECK(options.profiles[FgcIndex].buttons.bytes[RT1] == static_cast<uint8_t>(Function::R3));
    // Another game's name does not count
    strcpy(options.profiles[BrawlIndex].name, "FGC");
    resetProfile(options, BrawlIndex);
    CHECK(options.profiles[BrawlIndex].game == static_cast<uint8_t>(Game::ProjectM) && options.profiles[BrawlIndex].buttons.bytes[RT1] == static_cast<uint8_t>(Function::B1));
    // The name and the last plug stay
    GlyphProfile& melee = options.profiles[0];
    strcpy(melee.name, "Mine");
    melee.lastInputMode = INPUT_MODE_PS4;
    melee.lastInputType = 3;
    melee.tournament = false;
    melee.wavedash = 1;
    resetProfile(options, 0);
    CHECK(strcmp(melee.name, "Mine") == 0 && melee.lastInputMode == INPUT_MODE_PS4 && melee.lastInputType == 3 && melee.tournament && melee.wavedash == 0);
    options.profiles[Rivals2Index].rivals2Sticks = 1;
    resetProfile(options, Rivals2Index);
    CHECK(options.profiles[Rivals2Index].rivals2Sticks == 0);
    // A custom Profile gets the values of its game
    options.profiles[options.profiles_count++] = builtInProfile(BrawlIndex);
    setFunction(options.profiles[BuiltInProfileCount], RT1, Function::None);
    resetProfile(options, BuiltInProfileCount);
    CHECK(options.profiles[BuiltInProfileCount].buttons.bytes[RT1] == static_cast<uint8_t>(Function::B1));
}

static void testMenuButtons()
{
    using A = GpioAction;
    MenuButtons menu;
    const uint64_t mb1 = buttonMask(MB1), mb2 = buttonMask(MB2), mb3 = buttonMask(MB3), mb4 = buttonMask(MB4);
    // Opens after half a second, once
    CHECK(menu.update(mb1, false, 1000) == A::NONE);
    CHECK(menu.update(mb1, false, 500999) == A::NONE);
    CHECK(menu.update(mb1, false, 501000) == A::MENU_NAVIGATION_TOGGLE);
    CHECK(menu.update(mb1, false, 501001) == A::NONE && menu.update(mb1, false, 5000000) == A::NONE);
    // Still held while the menu opens: not Back
    CHECK(menu.update(mb1, true, 5000001) == A::NONE && menu.update(mb1, true, 9000000) == A::NONE);
    CHECK(menu.update(0, true, 9000001) == A::NONE);
    CHECK(menu.update(mb4, true, 9000002) == A::MENU_NAVIGATION_SELECT && menu.update(mb4, true, 9900000) == A::NONE);
    // Down repeats while it is held, and Up takes over from it
    CHECK(menu.update(mb3, true, 10000000) == A::MENU_NAVIGATION_DOWN);
    CHECK(menu.update(mb3, true, 10399999) == A::NONE && menu.update(mb3, true, 10400000) == A::MENU_NAVIGATION_DOWN);
    CHECK(menu.update(mb3, true, 10479999) == A::NONE && menu.update(mb3, true, 10480000) == A::MENU_NAVIGATION_DOWN);
    CHECK(menu.update(mb3 | mb2, true, 10480001) == A::MENU_NAVIGATION_UP);
    CHECK(menu.update(mb2, true, 10480002) == A::NONE && menu.update(mb2, true, 10880001) == A::MENU_NAVIGATION_UP);
    CHECK(menu.update(0, true, 10880002) == A::NONE && menu.update(0, true, 20000000) == A::NONE);
    // Back closes the menu; holding on does not open it again, nor does a tap or holding MB2
    CHECK(menu.update(mb1, true, 20000001) == A::MENU_NAVIGATION_BACK);
    CHECK(menu.update(mb1, false, 20000002) == A::NONE && menu.update(mb1, false, 30000000) == A::NONE);
    CHECK(menu.update(0, false, 30000001) == A::NONE && menu.update(mb1, false, 30000002) == A::NONE);
    CHECK(menu.update(0, false, 30100000) == A::NONE && menu.update(mb2, false, 30200000) == A::NONE);
    CHECK(menu.update(mb2, false, 40000000) == A::NONE);
}

static void testValues()
{
    GlyphProfile profile = builtInProfile(BrawlIndex);
    const uint8_t side = GLYPH_STICK_MOD_X + int{GLYPH_MODIFIER_SIDE};
    CHECK(stickValue(profile, StickList::GameCube, side) == gameCubeSticks(profile).modX.side);
    CHECK(stickValue(profile, StickList::Usb, side) == usbSticks(profile).modX.side);
    setStickValue(profile, StickList::Usb, side, 40000);
    CHECK(usbSticks(profile).modX.side == 40000 && gameCubeSticks(profile).modX.side != 0);
    setStickValue(profile, StickList::Usb, GLYPH_STICK_MID_SHIELD, 90); // both lists share the shields
    CHECK(gameCubeSticks(profile).midShield == 90 && usbSticks(profile).midShield == 0);

    CHECK(socdModeFits(DpadHorizontal, SOCD_AXIS_MODE_OFF) && !socdModeFits(LeftStickHorizontal, SOCD_AXIS_MODE_OFF));
    CHECK(socdModeFits(CStickVertical, SOCD_AXIS_MODE_UP_PRIORITY) && !socdModeFits(CStickHorizontal, SOCD_AXIS_MODE_UP_PRIORITY));

    // What loads from flash can also be saved from the web config
    static GlyphOptions options = GlyphOptions_init_zero;
    initOptions(options);
    options.profiles[0].socd.bytes[LeftStickHorizontal] = SOCD_AXIS_MODE_UP_PRIORITY;
    initOptions(options);
    CHECK(invalidField(options.profiles[0]) == nullptr);
}

static void testControllers()
{
    // Damaged settings: a type or mode that does not exist
    GamepadOptions options = GamepadOptions_init_zero;
    options.switchProControllerType = static_cast<SwitchProControllerType>(99);
    CHECK(controllerFor(options, INPUT_MODE_SWITCH_PRO).type == SWITCH_PRO_CONTROLLER_TYPE_PRO);
    CHECK(controllerFor(options, static_cast<InputMode>(16)).mode == INPUT_MODE_XINPUT);

    // A Profile remembers a PS3 wheel as a PS3
    options.inputDeviceType = INPUT_MODE_DEVICE_TYPE_WHEEL;
    CHECK(controllerFor(options, INPUT_MODE_PS3).sticks == Sticks::Wheel && controllerType(options, INPUT_MODE_PS3) == 0);
    CHECK(controllerFor(options, INPUT_MODE_XINPUT).sticks == Sticks::Words);

    // What sets each controller apart. A wrong one here has no other test for most of them.
    for (const Controller& controller : kControllers) {
        const InputMode mode = controller.mode;
        const auto isOneOf = [mode](std::initializer_list<InputMode> modes) { return std::find(modes.begin(), modes.end(), mode) != modes.end(); };
        const bool switchPro = mode == INPUT_MODE_SWITCH_PRO, switch2 = mode == INPUT_MODE_SWITCH2_PRO;
        const bool pad = switchPro && controller.type != SWITCH_PRO_CONTROLLER_TYPE_PRO && controller.type != SWITCH_PRO_CONTROLLER_TYPE_N64 &&
            controller.type != SWITCH_PRO_CONTROLLER_TYPE_JOYCON_PAIR && controller.type != SWITCH_PRO_CONTROLLER_TYPE_JOYCON_LEFT &&
            controller.type != SWITCH_PRO_CONTROLLER_TYPE_JOYCON_RIGHT;
        const bool sega = switchPro && (controller.type == SWITCH_PRO_CONTROLLER_TYPE_GENESIS || controller.type == SWITCH_PRO_CONTROLLER_TYPE_MEGA_DRIVE);
        const uint8_t flags =
            (pad || isOneOf({INPUT_MODE_KEYBOARD, INPUT_MODE_MDMINI, INPUT_MODE_NEOGEO, INPUT_MODE_PCEMINI, INPUT_MODE_EGRET,
                INPUT_MODE_ASTRO, INPUT_MODE_PSCLASSIC, INPUT_MODE_CONFIG}) ? 0 : HasStick) |
            (isOneOf({INPUT_MODE_SWITCH_PRO, INPUT_MODE_SWITCH, INPUT_MODE_GENERIC, INPUT_MODE_NEOGEO, INPUT_MODE_PSCLASSIC}) ? 0 : AnalogTriggers) |
            (isOneOf({INPUT_MODE_SWITCH_PRO, INPUT_MODE_SWITCH2_PRO, INPUT_MODE_XBOXORIGINAL}) ? NeedsCenter : 0) |
            (isOneOf({INPUT_MODE_XINPUT, INPUT_MODE_GAMECUBE, INPUT_MODE_GENERIC}) ? Genesis : 0);
        const ButtonOrder order = mode == INPUT_MODE_GENERIC ? ButtonOrder::Generic :
            switchPro && controller.type == SWITCH_PRO_CONTROLLER_TYPE_N64 ? ButtonOrder::N64 :
            (switchPro || switch2 || mode == INPUT_MODE_SWITCH) && !sega ? ButtonOrder::Switch : ButtonOrder::Same;
        if (controller.flags != flags || controller.order != order) {
            printf("controller %d, type %d: another flag or button order\n", mode, controller.type);
            failures++;
        }
    }

    // The name has to fit the playing screen
    for (const Controller& controller : kControllers)
        CHECK(controller.name == nullptr || strlen(controller.name) <= 9);

    const Controller& snes = *findController(INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_SNES);
    const Controller& gameCube = *findController(INPUT_MODE_GAMECUBE, 0);
    CHECK(!worksWith(snes, Game::Melee) && worksWith(snes, Game::Fgc) && worksWith(snes, Game::Smash64));
    CHECK(worksWith(gameCube, Game::Melee) && worksWith(gameCube, Game::Ultimate) && !worksWith(gameCube, Game::Fgc));
}

static void testChoosing()
{
    static Config config = Config_init_zero;
    GamepadOptions& options = config.gamepadOptions;
    const bool& port = config.peripheralOptions.blockUSB0.enabled;
    options.ps5AuthType = INPUT_MODE_AUTH_TYPE_USB;

    CHECK(!chooseController(config, *findController(INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_N64)));
    CHECK(options.inputMode == INPUT_MODE_SWITCH_PRO && options.switchProControllerType == SWITCH_PRO_CONTROLLER_TYPE_N64 && !port);
    CHECK(!chooseController(config, *findController(INPUT_MODE_SWITCH2_PRO, SWITCH2_PRO_IDENTITY_GAMECUBE)));
    CHECK(options.switch2ProIdentity == SWITCH2_PRO_IDENTITY_GAMECUBE && options.switchProControllerType == SWITCH_PRO_CONTROLLER_TYPE_N64);
    CHECK(!chooseMode(config, INPUT_MODE_PS4) && !port); // set not to authenticate
    CHECK(chooseMode(config, INPUT_MODE_PS5) && options.inputMode == INPUT_MODE_PS5 && port);
    CHECK(!chooseMode(config, INPUT_MODE_XBONE) && port); // it was on already
    CHECK(!chooseMode(config, INPUT_MODE_XINPUT) && port); // and stays on
}

static void testProfileHotkeys()
{
    static Config config = Config_init_zero;
    initOptions(config.glyphOptions);
    GlyphOptions& options = config.glyphOptions;
    const int count = options.profiles_count;
    CHECK(count == 8 && hotkeyProfile(options, HOTKEY_NEXT_PROFILE) == 1 && hotkeyProfile(options, HOTKEY_PREVIOUS_PROFILE) == 7);
    options.activeProfile = 7;
    CHECK(hotkeyProfile(options, HOTKEY_NEXT_PROFILE) == 0 && hotkeyProfile(options, HOTKEY_PREVIOUS_PROFILE) == 6);
    CHECK(hotkeyProfile(options, HOTKEY_LOAD_PROFILE_1) == 0 && hotkeyProfile(options, HOTKEY_LOAD_PROFILE_4) == 3);
    CHECK(hotkeyProfile(options, HOTKEY_LOAD_PROFILE_5) == 4 && hotkeyProfile(options, HOTKEY_LOAD_PROFILE_6) == 5);
    CHECK(hotkeyProfile(options, HOTKEY_HOME_BUTTON) == -1 && hotkeyProfile(options, HOTKEY_NONE) == -1);
    options.profiles_count = 2;
    options.activeProfile = 1;
    CHECK(hotkeyProfile(options, HOTKEY_LOAD_PROFILE_3) == 1); // there is none

    // The menu offers what a Profile was last plugged into
    config.gamepadOptions.inputMode = INPUT_MODE_SWITCH_PRO;
    config.gamepadOptions.switchProControllerType = SWITCH_PRO_CONTROLLER_TYPE_N64;
    chooseProfile(config, 0, false);
    CHECK(options.activeProfile == 0 && options.profiles[1].lastInputMode == INPUT_MODE_SWITCH_PRO &&
        options.profiles[1].lastInputType == SWITCH_PRO_CONTROLLER_TYPE_N64);
    chooseProfile(config, 1, true); // on a GameCube
    CHECK(options.activeProfile == 1 && options.profiles[0].lastInputMode == INPUT_MODE_CONFIG);
}

static void testSaveTiming()
{
    const uint64_t start = 1000000, idle = SaveTiming::kIdleUs;
    SaveTiming usb;
    CHECK(usb.canSave());
    usb.update(Menu::Closed, true, false, start);
    CHECK(usb.canSave()); // any time

    SaveTiming console;
    const auto update = [&](Menu menu, bool pressed, uint64_t at) { return console.update(menu, pressed, true, at); };
    update(Menu::Closed, false, start);
    CHECK(!console.canSave()); // not right after the start either
    // A hotkey while playing is saved once nothing has been down for a while
    update(Menu::Closed, true, start + idle);
    CHECK(!console.canSave());
    update(Menu::Closed, false, start + 2 * idle - 1);
    CHECK(!console.canSave());
    update(Menu::Closed, false, start + 2 * idle);
    CHECK(console.canSave());
    update(Menu::Closed, true, start + 2 * idle + 1);
    CHECK(!console.canSave());

    // An open menu may show a value that is not chosen yet
    const uint64_t open = start + 3 * idle, close = start + 6 * idle;
    update(Menu::Open, false, open);
    CHECK(update(Menu::Open, false, open + 2 * idle) == Menu::Open && !console.canSave());
    // Closing: one pass to save, then the flash is written before the game gets the buttons
    CHECK(update(Menu::Closing, true, close) == Menu::Closing && console.canSave());
    CHECK(update(Menu::Closing, true, close + 1) == Menu::Closing && !console.canSave());
    CHECK(update(Menu::Closing, true, close + SaveTiming::kWrittenUs) == Menu::Closing);
    CHECK(update(Menu::Closing, true, close + 1 + SaveTiming::kWrittenUs) == Menu::Closed && !console.canSave());
    update(Menu::Closed, false, close + idle);
    CHECK(!console.canSave());
}

static void testUpstreamOutput()
{
    // Turbo is on MB2 in every built-in Profile; macros can be assigned
    for (uint8_t i = 0; i < BuiltInProfileCount; i++)
        CHECK(once(builtInProfile(i), {MB2}).triggers == 1 && once(builtInProfile(i), {MB2}).buttons == 0);
    GlyphProfile brawl = builtInProfile(BrawlIndex);
    setFunction(brawl, RF13, Function::Macro1);
    setFunction(brawl, RF14, Function::Macro6);
    CHECK(once(brawl, {RF13, RF14}).triggers == (1 << 1 | 1 << 6));

    // A, B, X, Y keep their names on the Switch, where upstream has B1 as B
    const auto pro = SWITCH_PRO_CONTROLLER_TYPE_PRO;
    const auto move = [](uint32_t buttons, InputMode mode, SwitchProControllerType type) {
        return buttonsFor(*findController(mode, mode == INPUT_MODE_SWITCH_PRO ? type : 0), buttons);
    };
    for (const InputMode mode : {INPUT_MODE_SWITCH, INPUT_MODE_SWITCH_PRO, INPUT_MODE_SWITCH2_PRO}) {
        CHECK(move(GAMEPAD_MASK_B1 | GAMEPAD_MASK_L2, mode, pro) == (GAMEPAD_MASK_B2 | GAMEPAD_MASK_L2));
        CHECK(move(GAMEPAD_MASK_B2 | GAMEPAD_MASK_B3, mode, pro) == (GAMEPAD_MASK_B1 | GAMEPAD_MASK_B4));
        CHECK(move(GAMEPAD_MASK_B4, mode, pro) == GAMEPAD_MASK_B3);
    }
    CHECK(move(GAMEPAD_MASK_B1 | GAMEPAD_MASK_B3, INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_N64) ==
        (GAMEPAD_MASK_B2 | GAMEPAD_MASK_B3));
    CHECK(move(GAMEPAD_MASK_B1, INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_GENESIS) == GAMEPAD_MASK_B1);
    CHECK(move(0xFFFFFFFF, INPUT_MODE_XINPUT, pro) == 0xFFFFFFFF);

    // Generic: HayBox's button numbers, through upstream's HIDDriver, which swaps the first three
    const uint32_t haybox[] = {GAMEPAD_MASK_B2, GAMEPAD_MASK_B1, GAMEPAD_MASK_B4, GAMEPAD_MASK_B3, GAMEPAD_MASK_R1,
        GAMEPAD_MASK_R2, GAMEPAD_MASK_L1, GAMEPAD_MASK_L2, GAMEPAD_MASK_S1, GAMEPAD_MASK_S2, GAMEPAD_MASK_R3,
        GAMEPAD_MASK_L3, GAMEPAD_MASK_A1};
    const uint32_t driver[] = {GAMEPAD_MASK_B3, GAMEPAD_MASK_B1, GAMEPAD_MASK_B2, GAMEPAD_MASK_B4, GAMEPAD_MASK_L1,
        GAMEPAD_MASK_R1, GAMEPAD_MASK_L2, GAMEPAD_MASK_R2, GAMEPAD_MASK_S1, GAMEPAD_MASK_S2, GAMEPAD_MASK_L3,
        GAMEPAD_MASK_R3, GAMEPAD_MASK_A1};
    for (size_t i = 0; i < sizeof(haybox) / sizeof(haybox[0]); i++)
        CHECK(move(haybox[i], INPUT_MODE_GENERIC, pro) == driver[i]);


    // Sticks: HayBox's byte exactly, and HayBox's XInput value after upstream's conversion
    for (int value = -126; value <= 126; value++) {
        CHECK(stickX(value) >> 8 == 128 + value && stickY(value) >> 8 == 255 - (128 + value));
        CHECK(static_cast<int16_t>(stickX(value) - 32768) == value * 65535 / 255 + 128);
        CHECK(static_cast<int16_t>(static_cast<int16_t>(~stickY(value)) - 32768) == value * 65535 / 255 + 128);
    }
    CHECK(stickX(-127) == 0 && stickX(127) == 0xFFFF && stickY(-127) == 0xFFFF && stickY(127) == 0);
    CHECK(exactStickX(-127) == 1 * 257 && exactStickX(0) == 128 * 257 && exactStickY(0) == 127 * 257 && exactStickY(-127) == 254 * 257);
}

static void testColors()
{
    // Only what the Profile uses is lit, all in the same color
    GlyphProfile melee = builtInProfile(MeleeIndex);
    CHECK(buttonColor(melee, LF1) == 0x22D3EE && buttonColor(melee, RT5) == 0x22D3EE && buttonColor(melee, MB1) == 0x22D3EE);
    CHECK(buttonColor(melee, LF5) == 0 && buttonColor(melee, RF16) == 0 && buttonColor(melee, MB2) == 0);
    CHECK(hasLight(RT5) && hasLight(MB1) && !hasLight(MB2) && !hasLight(MB7));

    // Two buttons share a byte, and nothing else changes
    CHECK(setButtonColor(melee, LF1, 0xFF8000) && setButtonColor(melee, LF5, 0xFF8000));
    CHECK(buttonColor(melee, LF1) == 0xFF8000 && buttonColor(melee, LF2) == 0x22D3EE);
    CHECK(buttonColor(melee, LF5) == 0xFF8000 && buttonColor(melee, LF6) == 0);
    CHECK(paletteColor(melee, 2) == 0xFF8000 && paletteColor(melee, 3) == 0);
    CHECK(setButtonColor(melee, LF1, 0) && buttonColor(melee, LF1) == 0);

    // 15 colors at most. One that no button uses makes room, black never does.
    for (uint8_t button = 0; button < ButtonCount; button++)
        CHECK(setButtonColor(melee, button, 0));
    for (uint8_t i = 0; i < 15; i++)
        CHECK(setButtonColor(melee, i, i + 1));
    CHECK(!setButtonColor(melee, RT1, 0x123456) && buttonColor(melee, RT1) == 0);
    CHECK(setButtonColor(melee, 4, 1) && setButtonColor(melee, RT1, 0x123456));
    CHECK(buttonColor(melee, RT1) == 0x123456 && buttonColor(melee, 3) == 4 && buttonColor(melee, 5) == 6 && buttonColor(melee, 4) == 1);
    CHECK(paletteColor(melee, 0) == 0);

    // All 15 are in use. A button that has one to itself can still get another, and the rest stay.
    CHECK(setButtonColor(melee, 7, 0xABCDEF) && buttonColor(melee, 7) == 0xABCDEF);
    CHECK(buttonColor(melee, 6) == 7 && buttonColor(melee, 8) == 9 && buttonColor(melee, RT1) == 0x123456);
    CHECK(!setButtonColor(melee, RT2, 0x654321) && buttonColor(melee, RT2) == 0);
    CHECK(paletteColor(melee, 0) == 0);

    static GlyphOptions options = GlyphOptions_init_zero;
    initOptions(options);
    options.profiles[0].palette.bytes[1] = 9;
    initOptions(options);
    CHECK(paletteColor(options.profiles[0], 0) == 0 && buttonColor(options.profiles[0], LF1) == 0x22D3EE);
}

static void testDebounce()
{
    Debouncer debouncer;
    const uint64_t a = buttonMask(LF1), b = buttonMask(MB7);
    CHECK(debouncer.update(a, 100, 5000) == a); // at once, also on the first scan
    CHECK(debouncer.update(0, 5099, 5000) == a); // bounce
    CHECK(debouncer.update(b, 5099, 5000) == (a | b)); // each button on its own
    CHECK(debouncer.update(b, 5100, 5000) == b);
    CHECK(debouncer.update(a | b, 5101, 0) == b);
    CHECK(debouncer.update(a | b, 10100, 0) == (a | b));
    CHECK(debouncer.update(0, 10100, 0) == 0);
}

int main()
{
    testValues();
    testControllers();
    testChoosing();
    testProfileHotkeys();
    testSaveTiming();
    testUpstreamOutput();
    testColors();
    testDebounce();
    testRemaps();
    testLayouts();
    testOppositeDirections();
    testSticks();
    testUsbSticks();
    testUltimate();
    testUsbConversion();
    testRoom();
    testSettings();
    testGrownFields();
    testMissingFields();
    testReset();
    testMenuButtons();
    printf("glyphOptions: up to %d bytes, Config: up to %d bytes\n", (int)GlyphOptions_size, (int)Config_size);
    printf("%d failures\n", failures);
    return failures != 0;
}
