#ifndef GLYPH_PROFILES_H_
#define GLYPH_PROFILES_H_

#include "config.pb.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Turns pressed Glyph buttons into a controller state, using the values of a
// Profile. No hardware calls, so it also runs in the PC tests.
//
// The enums and StickValues are saved in GlyphProfile: only add at the end. The enums with values from
// proto/enums.proto are in there for the web config.
namespace glyph
{

// Physical buttons, named as on the official Glyph layout.
enum Button : uint8_t {
    LF1 = GLYPH_BUTTON_LF1, LF2 = GLYPH_BUTTON_LF2, LF3 = GLYPH_BUTTON_LF3, LF4 = GLYPH_BUTTON_LF4,
    LF5 = GLYPH_BUTTON_LF5, LF6 = GLYPH_BUTTON_LF6, LF7 = GLYPH_BUTTON_LF7, LF8 = GLYPH_BUTTON_LF8,
    RF1 = GLYPH_BUTTON_RF1, RF2 = GLYPH_BUTTON_RF2, RF3 = GLYPH_BUTTON_RF3, RF4 = GLYPH_BUTTON_RF4,
    RF5 = GLYPH_BUTTON_RF5, RF6 = GLYPH_BUTTON_RF6, RF7 = GLYPH_BUTTON_RF7, RF8 = GLYPH_BUTTON_RF8,
    RF9 = GLYPH_BUTTON_RF9, RF10 = GLYPH_BUTTON_RF10, RF11 = GLYPH_BUTTON_RF11, RF12 = GLYPH_BUTTON_RF12,
    RF13 = GLYPH_BUTTON_RF13, RF14 = GLYPH_BUTTON_RF14, RF15 = GLYPH_BUTTON_RF15, RF16 = GLYPH_BUTTON_RF16,
    LT1 = GLYPH_BUTTON_LT1, LT2 = GLYPH_BUTTON_LT2, LT3 = GLYPH_BUTTON_LT3, LT4 = GLYPH_BUTTON_LT4,
    LT5 = GLYPH_BUTTON_LT5, LT6 = GLYPH_BUTTON_LT6, RT1 = GLYPH_BUTTON_RT1, RT2 = GLYPH_BUTTON_RT2,
    RT3 = GLYPH_BUTTON_RT3, RT4 = GLYPH_BUTTON_RT4, RT5 = GLYPH_BUTTON_RT5, MB1 = GLYPH_BUTTON_MB1,
    MB2 = GLYPH_BUTTON_MB2, MB3 = GLYPH_BUTTON_MB3, MB4 = GLYPH_BUTTON_MB4, MB5 = GLYPH_BUTTON_MB5,
    MB6 = GLYPH_BUTTON_MB6, MB7 = GLYPH_BUTTON_MB7,
    ButtonCount = _GlyphButton_ARRAYSIZE,
};

constexpr uint64_t buttonMask(Button button) { return uint64_t{1} << button; }

// What a button does. B1 to E12 are upstream's gamepad buttons in mask order, Turbo and the macros its add-ons.
enum class Function : uint8_t {
    None = GLYPH_FUNCTION_NONE, B1 = GLYPH_FUNCTION_B1, B2 = GLYPH_FUNCTION_B2,
    B3 = GLYPH_FUNCTION_B3, B4 = GLYPH_FUNCTION_B4, L1 = GLYPH_FUNCTION_L1,
    R1 = GLYPH_FUNCTION_R1, L2 = GLYPH_FUNCTION_L2, R2 = GLYPH_FUNCTION_R2,
    S1 = GLYPH_FUNCTION_S1, S2 = GLYPH_FUNCTION_S2, L3 = GLYPH_FUNCTION_L3,
    R3 = GLYPH_FUNCTION_R3, A1 = GLYPH_FUNCTION_A1, A2 = GLYPH_FUNCTION_A2,
    A3 = GLYPH_FUNCTION_A3, A4 = GLYPH_FUNCTION_A4, E1 = GLYPH_FUNCTION_E1,
    E2 = GLYPH_FUNCTION_E2, E3 = GLYPH_FUNCTION_E3, E4 = GLYPH_FUNCTION_E4,
    E5 = GLYPH_FUNCTION_E5, E6 = GLYPH_FUNCTION_E6, E7 = GLYPH_FUNCTION_E7,
    E8 = GLYPH_FUNCTION_E8, E9 = GLYPH_FUNCTION_E9, E10 = GLYPH_FUNCTION_E10,
    E11 = GLYPH_FUNCTION_E11, E12 = GLYPH_FUNCTION_E12, DpadUp = GLYPH_FUNCTION_DPAD_UP,
    DpadDown = GLYPH_FUNCTION_DPAD_DOWN, DpadLeft = GLYPH_FUNCTION_DPAD_LEFT, DpadRight = GLYPH_FUNCTION_DPAD_RIGHT,
    LeftStickUp = GLYPH_FUNCTION_LEFT_STICK_UP, LeftStickDown = GLYPH_FUNCTION_LEFT_STICK_DOWN, LeftStickLeft = GLYPH_FUNCTION_LEFT_STICK_LEFT,
    LeftStickRight = GLYPH_FUNCTION_LEFT_STICK_RIGHT, CStickUp = GLYPH_FUNCTION_C_STICK_UP, CStickDown = GLYPH_FUNCTION_C_STICK_DOWN,
    CStickLeft = GLYPH_FUNCTION_C_STICK_LEFT, CStickRight = GLYPH_FUNCTION_C_STICK_RIGHT, ModX = GLYPH_FUNCTION_MOD_X,
    ModY = GLYPH_FUNCTION_MOD_Y, LightShield = GLYPH_FUNCTION_LIGHT_SHIELD, MidShield = GLYPH_FUNCTION_MID_SHIELD,
    Fn = GLYPH_FUNCTION_FN, Turbo = GLYPH_FUNCTION_TURBO, Macro1 = GLYPH_FUNCTION_MACRO_1,
    Macro2 = GLYPH_FUNCTION_MACRO_2, Macro3 = GLYPH_FUNCTION_MACRO_3, Macro4 = GLYPH_FUNCTION_MACRO_4,
    Macro5 = GLYPH_FUNCTION_MACRO_5, Macro6 = GLYPH_FUNCTION_MACRO_6,
    Count = _GlyphFunction_ARRAYSIZE,
};

// Selects behavior that is not a stick value.
enum class Game : uint8_t {
    Melee = GLYPH_GAME_MELEE, ProjectM = GLYPH_GAME_PROJECT_M, Ultimate = GLYPH_GAME_ULTIMATE,
    Rivals = GLYPH_GAME_RIVALS, Rivals2 = GLYPH_GAME_RIVALS_2, Smash64 = GLYPH_GAME_SMASH_64,
    Fgc = GLYPH_GAME_FGC,
    Count = _GlyphGame_ARRAYSIZE,
};

// CarVac's two Melee releases, which differ only in the ModX airdodge angle.
// Legacy is the angle in StickValues; Wider replaces it.
enum class Wavedash : uint8_t { Legacy, Wider, Count };

// Ours are the Profile's own values, which the player can change. Official
// replaces all of them but the shields with those of the official Glyph firmware.
enum class Rivals2Sticks : uint8_t { Ours, Official, Count };

// Opposite directions are cleaned separately for each of these.
enum SocdAxis : uint8_t {
    DpadVertical = GLYPH_SOCD_AXIS_DPAD_VERTICAL, DpadHorizontal = GLYPH_SOCD_AXIS_DPAD_HORIZONTAL,
    LeftStickVertical = GLYPH_SOCD_AXIS_LEFT_STICK_VERTICAL, LeftStickHorizontal = GLYPH_SOCD_AXIS_LEFT_STICK_HORIZONTAL,
    CStickVertical = GLYPH_SOCD_AXIS_C_STICK_VERTICAL, CStickHorizontal = GLYPH_SOCD_AXIS_C_STICK_HORIZONTAL,
    SocdAxisCount = _GlyphSocdAxis_ARRAYSIZE,
};

// Index into the diagonals that change with the C-stick direction.
enum CDirection : uint8_t { CNone, CRight, CUp, CLeft, CDown, CDirectionCount };

// Stick values are distances from center. 0 means not set: the next less
// specific value is used instead.
template <typename Value>
struct PointOf { Value x, y; };

template <typename Value>
struct ModifierValuesOf {
    Value side, sideA, sideB, sideShield;      // left or right, alone or while that button is held
    Value vertical, verticalA, verticalShield; // up or down
    PointOf<Value> diagonal[CDirectionCount];
    PointOf<Value> diagonalB[CDirectionCount];
    PointOf<Value> diagonalA;
    PointOf<Value> diagonalShield;
    PointOf<Value> diagonalShieldDown; // not set: diagonalShield
};

template <typename Value>
struct StickValuesOf {
    Value up, down, left, right; // left stick without a modifier
    PointOf<Value> diagonalUp, diagonalDown, diagonalShieldDown;
    ModifierValuesOf<Value> modX, modY;
    Value cStick;
    PointOf<Value> cStickDiagonal;
    PointOf<Value> cStickModX; // C-left or C-right with ModX; y follows the left stick
    Value lightShield, midShield; // triggers, for all consoles; not used in UsbStickValues
    PointOf<Value> modXDiagonalShieldB; // not set: B does not change the angle with shield
};

// A Profile has both. On a GameCube a value is the distance itself, 0 to 127.
// On USB it is a part of full tilt, 0 to 65535, and stick_output.h turns it into
// the steps of the controller that the Glyph acts as.
using ModifierValues = ModifierValuesOf<uint8_t>;
using StickValues = StickValuesOf<uint8_t>;
using UsbStickValues = StickValuesOf<uint16_t>;
enum class StickList : uint8_t { GameCube, Usb };

// A value's place is the same in both lists: a GlyphStick, or GLYPH_STICK_MOD_X or
// GLYPH_STICK_MOD_Y plus a GlyphModifierStick
constexpr bool isShield(size_t place) { return place == GLYPH_STICK_LIGHT_SHIELD || place == GLYPH_STICK_MID_SHIELD; }

constexpr int32_t FullTilt = 65535; // the end of the stick on every console on USB

// The part of full tilt that a GameCube value is
constexpr uint16_t tiltOf(uint8_t value) { return (value * 65535u + 63) / 127; }

constexpr uint8_t PaletteColors = 16; // a black color leaves the button to the LED animation
constexpr uint32_t DefaultColor = 0x22D3EE;

constexpr uint8_t FullPress = 140; // sent with a full L or R press
constexpr int TurboMin = 2, TurboMax = 30; // upstream's TURBO_SHOT_MIN and TURBO_SHOT_MAX, which only turbo.cpp can see

static_assert(sizeof(GlyphProfile::buttons.bytes) == ButtonCount);
static_assert(sizeof(GlyphProfile::socd.bytes) == SocdAxisCount);
static_assert(sizeof(GlyphProfile::sticks.bytes) == sizeof(StickValues));
static_assert(sizeof(GlyphProfile::usbSticks.bytes) == sizeof(UsbStickValues));
static_assert(sizeof(GlyphProfile::palette.bytes) == PaletteColors * 3);
static_assert(sizeof(GlyphProfile::buttonColors.bytes) == (ButtonCount + 1) / 2);

// Takes over the saved bytes of a field. Those from before the field grew are fewer, and the rest stays as it is.
// Returns false, and changes nothing, if there are none, too many, or half a value of `valueSize` bytes.
template <typename Field>
bool takeBytes(Field& field, const void* saved, size_t size, size_t valueSize = 1)
{
    if (size == 0 || size > sizeof(field.bytes) || size % valueSize != 0)
        return false;
    memcpy(field.bytes, saved, size);
    return true;
}

struct Output {
    uint32_t buttons = 0; // GAMEPAD_MASK_*
    uint8_t dpad = 0;     // GAMEPAD_MASK_UP etc.
    bool fn = false;
    uint8_t triggers = 0; // bit 0 is Turbo, bits 1 to 6 are Macro1 to Macro6
    int32_t leftX = 0, leftY = 0, cX = 0, cY = 0; // in the units of the StickList, up and right positive
    uint8_t leftTrigger = 0, rightTrigger = 0;
};

// The functions of the pressed buttons, as bits numbered like Function
uint64_t activeFunctions(const GlyphProfile& profile, uint64_t pressed);

// Applies one Profile. Keeps the opposite-direction history between calls, so
// call reset() when the Profile changes.
class ProfileResolver
{
public:
    Output resolve(const GlyphProfile& profile, uint64_t pressed, StickList list = StickList::GameCube);
    void reset() { *this = ProfileResolver(); }

private:
    int8_t clean(const GlyphProfile& profile, SocdAxis axis, bool positive, bool negative);

    int8_t last[SocdAxisCount] = {};
};

// A stick value as upstream's 16-bit axis, exactly as HayBox sends it.
constexpr uint16_t exactStickX(int8_t value) { return (128 + value) * 257; }
constexpr uint16_t exactStickY(int8_t value) { return (127 - value) * 257; }

// A stick value other than 0 as upstream's 16-bit axis, which points down for y.
// Its upper byte is HayBox's coordinate, so converting back does not round.
constexpr uint16_t stickX(int8_t value) { return (128 + (value == -127 ? -128 : value)) * 257; }
constexpr uint16_t stickY(int8_t value) { return (127 - (value == -127 ? -128 : value)) * 257; }

// HayBox's debounce: a change counts at once, then that button is ignored for a while.
class Debouncer
{
public:
    uint64_t update(uint64_t reading, uint64_t nowUs, uint32_t delayUs);

private:
    uint64_t pressed = 0;
    uint64_t lockedUntil[ButtonCount] = {};
};

constexpr uint8_t BuiltInProfileCount = 8;
GlyphProfile builtInProfile(uint8_t index);
uint8_t firstBuiltIn(uint8_t game); // the game must be valid

// Whether any button does this
bool hasFunction(const GlyphProfile& profile, Function function);

// One stick value, by its place. The shields are the GameCube list's in both.
uint16_t stickValue(const GlyphProfile& profile, StickList list, uint8_t place);
void setStickValue(GlyphProfile& profile, StickList list, uint8_t place, uint16_t value);

// For the web config, which shows them locked. The values that Official uses in every Rivals 2 Profile, with two
// more points at the end, and those that the Wider wavedash replaces in every Melee Profile, or 0 for the others.
constexpr uint8_t kOfficialStickPlaces = sizeof(StickValues) + 4;
uint8_t officialStickValue(uint8_t place);
uint8_t widerStickValue(uint8_t place);

// Up Wins is only for up and down, and only a D-pad can send both directions
bool socdModeFits(SocdAxis axis, uint8_t mode);

// The first field, by its name in config.proto, with a value that a Profile cannot have, or nullptr
const char* invalidField(const GlyphProfile& profile);

// MB2 to MB7 have no light
constexpr bool hasLight(uint8_t button) { return button <= MB1; }

// Colors are 0xRRGGBB, and 0 leaves the button to the LED animation
uint32_t paletteColor(const GlyphProfile& profile, uint8_t index);
uint32_t buttonColor(const GlyphProfile& profile, uint8_t button);

// Puts the color in the palette if it is not there yet. Returns false, and
// changes nothing, if other buttons use the whole palette.
bool setButtonColor(GlyphProfile& profile, uint8_t button, uint32_t color);

inline bool usesOfficialSticks(const GlyphProfile& profile)
{
    return profile.game == static_cast<uint8_t>(Game::Rivals2) && profile.rivals2Sticks == static_cast<uint8_t>(Rivals2Sticks::Official);
}

// Tournament and Official are made of GameCube values, and send the same ones everywhere
inline bool usesUsbSticks(const GlyphProfile& profile, InputMode mode)
{
    return mode != INPUT_MODE_GAMECUBE && !profile.tournament && !usesOfficialSticks(profile);
}

// Makes the USB values of a Profile that has none from its GameCube values. Full directions and the C-stick go
// all the way and Ultimate gets its own, both only where the player has not changed the GameCube value. The
// rest keeps its part of 127.
void convertToUsb(GlyphProfile& profile);

// Only Melee has a Ruleset
inline bool hasRuleset(const GlyphProfile& profile) { return profile.game == static_cast<uint8_t>(Game::Melee); }

// The Ruleset allows one button for each output. Everything else it enforces itself.
bool buttonsFollowRuleset(const GlyphProfile& profile);

// Back to how it came, except its name and what it was last plugged into
void resetProfile(GlyphOptions& options, uint8_t index);

// Printable ASCII, no longer than the field, and not only spaces
bool nameFits(const char* name);

// Adds the built-in Profiles to empty options and replaces anything invalid.
void initOptions(GlyphOptions& options);

} // namespace glyph

#endif
