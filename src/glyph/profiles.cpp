#include "glyph/profiles.h"

#include "gamepad/GamepadState.h"

#include <algorithm>
#include <initializer_list>
#include <string.h>

namespace glyph
{
namespace
{

// The web config finds the values by these
static_assert(offsetof(StickValues, up) == GLYPH_STICK_UP);
static_assert(offsetof(StickValues, down) == GLYPH_STICK_DOWN);
static_assert(offsetof(StickValues, left) == GLYPH_STICK_LEFT);
static_assert(offsetof(StickValues, right) == GLYPH_STICK_RIGHT);
static_assert(offsetof(StickValues, diagonalUp) == GLYPH_STICK_DIAGONAL_UP);
static_assert(offsetof(StickValues, diagonalDown) == GLYPH_STICK_DIAGONAL_DOWN);
static_assert(offsetof(StickValues, diagonalShieldDown) == GLYPH_STICK_DIAGONAL_SHIELD_DOWN);
static_assert(offsetof(StickValues, modX) == GLYPH_STICK_MOD_X);
static_assert(offsetof(StickValues, modY) == GLYPH_STICK_MOD_Y);
static_assert(offsetof(StickValues, cStick) == GLYPH_STICK_C_STICK);
static_assert(offsetof(StickValues, cStickDiagonal) == GLYPH_STICK_C_STICK_DIAGONAL);
static_assert(offsetof(StickValues, cStickModX) == GLYPH_STICK_C_STICK_MOD_X);
static_assert(offsetof(StickValues, lightShield) == GLYPH_STICK_LIGHT_SHIELD);
static_assert(offsetof(StickValues, midShield) == GLYPH_STICK_MID_SHIELD);
static_assert(offsetof(StickValues, modXDiagonalShieldB) == GLYPH_STICK_MOD_X_DIAGONAL_SHIELD_B);
static_assert(offsetof(ModifierValues, side) == GLYPH_MODIFIER_SIDE);
static_assert(offsetof(ModifierValues, sideA) == GLYPH_MODIFIER_SIDE_A);
static_assert(offsetof(ModifierValues, sideB) == GLYPH_MODIFIER_SIDE_B);
static_assert(offsetof(ModifierValues, sideShield) == GLYPH_MODIFIER_SIDE_SHIELD);
static_assert(offsetof(ModifierValues, vertical) == GLYPH_MODIFIER_VERTICAL);
static_assert(offsetof(ModifierValues, verticalA) == GLYPH_MODIFIER_VERTICAL_A);
static_assert(offsetof(ModifierValues, verticalShield) == GLYPH_MODIFIER_VERTICAL_SHIELD);
static_assert(offsetof(ModifierValues, diagonal) == GLYPH_MODIFIER_DIAGONAL);
static_assert(offsetof(ModifierValues, diagonalB) == GLYPH_MODIFIER_DIAGONAL_B);
static_assert(offsetof(ModifierValues, diagonalA) == GLYPH_MODIFIER_DIAGONAL_A);
static_assert(offsetof(ModifierValues, diagonalShield) == GLYPH_MODIFIER_DIAGONAL_SHIELD);
static_assert(offsetof(ModifierValues, diagonalShieldDown) == GLYPH_MODIFIER_DIAGONAL_SHIELD_DOWN);
static_assert(sizeof(UsbStickValues) == sizeof(StickValues) * sizeof(uint16_t)); // so a place is the same in both

constexpr uint8_t kMaxStickValue = 127;

using F = Function;
using Point = PointOf<uint8_t>;
using UsbPoint = PointOf<uint16_t>;
using UsbModifierValues = ModifierValuesOf<uint16_t>;

struct Binding { Button button; Function function; };

// Movement, face buttons and modifiers shared by the platform fighters
constexpr Binding kPlatform[] = {
    {LF3, F::LeftStickLeft}, {LF2, F::LeftStickDown}, {LF1, F::LeftStickRight}, {RF4, F::LeftStickUp},
    {RT3, F::CStickLeft}, {RT2, F::CStickDown}, {RT5, F::CStickRight}, {RT4, F::CStickUp},
    {RT1, F::B1}, {RF1, F::B2}, {RF2, F::B3}, {RF6, F::B4}, {RF3, F::R1}, {LF4, F::L2}, {RF5, F::R2},
    {LT1, F::ModX}, {LT2, F::ModY},
    {MB2, F::Turbo}, {MB4, F::A2}, {MB5, F::A1}, {MB6, F::S1}, {MB7, F::S2},
};

// Each output has one button only, as the Ruleset requires
constexpr Binding kMelee[] = {
    {RF7, F::LightShield}, {RF8, F::MidShield},
    {LF8, F::DpadLeft}, {LF7, F::DpadDown}, {LF6, F::DpadRight}, {LT6, F::DpadUp},
    {LT4, F::A4}, {LT5, F::A3},
};

constexpr Binding kProjectM[] = {
    {RF9, F::LightShield},
    {LF8, F::DpadLeft}, {RF7, F::DpadDown}, {LF6, F::DpadRight}, {RF8, F::DpadUp},
    {LT3, F::L3}, {LT4, F::R3}, {LT5, F::L1}, {RF16, F::L2},
};

constexpr Binding kUltimate[] = {
    {LF8, F::DpadLeft}, {RF7, F::DpadDown}, {LF6, F::DpadRight}, {RF8, F::DpadUp},
    {LT3, F::L3}, {LT4, F::R3}, {LT5, F::L1}, {RF16, F::L2},
};

constexpr Binding kRivals[] = {
    {RF7, F::DpadDown}, {RF8, F::DpadUp}, {RF9, F::L1},
};

constexpr Binding kSmash64[] = {
    {LF3, F::LeftStickLeft}, {LF2, F::LeftStickDown}, {LF1, F::LeftStickRight}, {RF4, F::LeftStickUp},
    {RF7, F::CStickLeft}, {RF2, F::CStickDown}, {RF8, F::CStickRight}, {RF6, F::CStickUp},
    {LF8, F::DpadLeft}, {LF7, F::DpadDown}, {LF6, F::DpadRight}, {LT6, F::DpadUp},
    {RT1, F::B1}, {RF1, F::B2}, {RF3, F::R1}, {LF4, F::L2}, {RF5, F::R2},
    {LT3, F::A2}, {LT4, F::A4}, {LT5, F::A3}, {RF16, F::L2},
    {MB2, F::Turbo}, {MB4, F::A2}, {MB5, F::A1}, {MB6, F::S1}, {MB7, F::S2},
};

constexpr Binding kSplitFgc[] = {
    {LF3, F::DpadLeft}, {LF2, F::DpadDown}, {LF1, F::DpadRight}, {LT1, F::DpadUp},
    {RF1, F::B1}, {RF2, F::B2}, {RF3, F::R2}, {RF4, F::L2},
    {RF5, F::B3}, {RF6, F::B4}, {RF7, F::R1}, {RF8, F::L1},
    {RT1, F::L3}, {RT5, F::R3}, {RF10, F::A1},
    {MB2, F::Turbo}, {MB5, F::Fn}, {MB6, F::S1}, {MB7, F::S2},
};

constexpr Binding kFgc[] = {
    {LF3, F::DpadLeft}, {LF2, F::DpadDown}, {LF1, F::DpadRight}, {LT1, F::DpadUp},
    {LF8, F::LeftStickLeft}, {LF7, F::LeftStickDown}, {LF6, F::LeftStickRight}, {LT6, F::LeftStickUp},
    {RT3, F::CStickLeft}, {RT2, F::CStickDown}, {RT5, F::CStickRight}, {RT4, F::CStickUp},
    {RF1, F::B1}, {RF2, F::B2}, {RF3, F::R2}, {RF4, F::L2},
    {RF5, F::B3}, {RF6, F::B4}, {RF7, F::R1}, {RF8, F::L1},
    {LT2, F::L3}, {RT1, F::R3},
    {MB2, F::Turbo}, {MB4, F::A2}, {MB5, F::A1}, {MB6, F::S1}, {MB7, F::S2},
};

// Diagonals are listed as: no C button, C-right, C-up, C-left, C-down

// The build Genesis allows: CarVac's HayBox release 23.1 for RP2040 (4c0c1d87)
constexpr StickValues kMeleeSticks = {
    .up = 112, .down = 112, .left = 112, .right = 112,
    .diagonalUp = {56, 61}, .diagonalDown = {56, 61}, .diagonalShieldDown = {61, 56},
    .modX = {
        .side = 53, .sideA = 0, .sideB = 0, .sideShield = 0,
        .vertical = 42, .verticalA = 0, .verticalShield = 0,
        .diagonal = {{58, 25}, {49, 41}, {51, 37}, {53, 33}, {56, 29}},
        .diagonalB = {{73, 31}, {51, 42}, {58, 42}, {68, 42}, {70, 36}},
        .diagonalA = {},
        .diagonalShield = {51, 30},
        .diagonalShieldDown = {},
    },
    .modY = {
        .side = 27, .sideA = 0, .sideB = 80, .sideShield = 0,
        .vertical = 59, .verticalA = 0, .verticalShield = 0,
        .diagonal = {{26, 61}, {46, 57}, {41, 56}, {36, 55}, {29, 56}},
        .diagonalB = {{31, 73}, {46, 57}, {46, 63}, {43, 66}, {37, 70}},
        .diagonalA = {},
        .diagonalShield = {38, 70},
        .diagonalShieldDown = {40, 68},
    },
    .cStick = 112,
    .cStickDiagonal = {42, 68},
    .cStickModX = {68, 42},
    .lightShield = 49, .midShield = 94,
    .modXDiagonalShieldB = {68, 41},
};

// CarVac's "Wider" release of the same build (31430bd3)
constexpr Point kWiderShield = {54, 25};
constexpr Point kWiderShieldB = {72, 34};

// HayBox
constexpr StickValues kProjectMSticks = {
    .up = 100, .down = 100, .left = 100, .right = 100,
    .diagonalUp = {83, 93}, .diagonalDown = {}, .diagonalShieldDown = {},
    .modX = {
        .side = 70, .sideA = 0, .sideB = 0, .sideShield = 0,
        .vertical = 60, .verticalA = 0, .verticalShield = 0,
        .diagonal = {{70, 34}, {72, 61}, {77, 55}, {84, 50}, {82, 36}},
        .diagonalB = {{85, 31}},
        .diagonalA = {},
        .diagonalShield = {82, 35},
        .diagonalShieldDown = {},
    },
    .modY = {
        .side = 35, .sideA = 0, .sideB = 0, .sideShield = 0,
        .vertical = 70, .verticalA = 0, .verticalShield = 0,
        .diagonal = {{28, 58}, {62, 72}, {55, 77}, {40, 84}, {34, 82}},
        .diagonalB = {{28, 85}},
        .diagonalA = {},
        .diagonalShield = {51, 82},
        .diagonalShieldDown = {},
    },
    .cStick = 100,
    .cStickDiagonal = {35, 98},
    .cStickModX = {65, 23},
    .lightShield = 49, .midShield = 94,
    .modXDiagonalShieldB = {},
};

// HayBox
constexpr StickValues kUltimateSticks = {
    .up = 100, .down = 100, .left = 100, .right = 100,
    .diagonalUp = {}, .diagonalDown = {}, .diagonalShieldDown = {},
    .modX = {
        .side = 53, .sideA = 36, .sideB = 0, .sideShield = 51,
        .vertical = 44, .verticalA = 0, .verticalShield = 51,
        .diagonal = {{53, 35}, {53, 28}, {53, 31}, {53, 39}, {53, 43}},
        .diagonalB = {{67, 44}, {67, 35}, {67, 39}, {67, 49}, {67, 55}},
        .diagonalA = {36, 26},
        .diagonalShield = {51, 30},
        .diagonalShieldDown = {},
    },
    .modY = {
        .side = 41, .sideA = 36, .sideB = 0, .sideShield = 0,
        .vertical = 53, .verticalA = 36, .verticalShield = 0,
        .diagonal = {{35, 53}, {28, 53}, {31, 53}, {49, 53}, {43, 53}},
        .diagonalB = {{44, 67}, {35, 67}, {39, 67}, {49, 67}, {55, 67}},
        .diagonalA = {34, 38},
        .diagonalShield = {38, 70},
        .diagonalShieldDown = {40, 68},
    },
    .cStick = 100,
    .cStickDiagonal = {42, 68},
    .cStickModX = {127, 59},
    .lightShield = 49, .midShield = 94,
    .modXDiagonalShieldB = {},
};

// Ultimate reads a Switch Pro Controller differently from a GameCube one. These read as the same in-game numbers
// as the values above. Each is the middle of the steps, of the controller's 1,700, that read as that number.
constexpr uint16_t pro(uint32_t step) { return (step * FullTilt + 850) / 1700; }
constexpr UsbPoint pro(uint32_t x, uint32_t y) { return {pro(x), pro(y)}; }
constexpr UsbStickValues kUltimateUsbSticks = {
    .up = FullTilt, .down = FullTilt, .left = FullTilt, .right = FullTilt,
    // A GameCube stick reads as less on a full diagonal, and this one does not
    .diagonalUp = pro(1236, 1236), .diagonalDown = pro(1236, 1236), .diagonalShieldDown = {},
    .modX = {
        .side = pro(1187), .sideA = pro(715), .sideB = 0, .sideShield = pro(1139),
        .vertical = pro(945), .verticalA = 0, .verticalShield = pro(1139),
        .diagonal = {pro(1187, 690), pro(1187, 497), pro(1187, 581), pro(1187, 799), pro(1187, 908)},
        .diagonalB = {pro(1502, 896), pro(1700, 690), pro(1550, 787), pro(1441, 981), pro(1369, 1090)},
        .diagonalA = pro(715, 436),
        .diagonalShield = pro(1139, 545),
        .diagonalShieldDown = {},
    },
    .modY = {
        .side = pro(860), .sideA = pro(715), .sideB = 0, .sideShield = 0,
        .vertical = pro(1187), .verticalA = pro(715), .verticalShield = 0,
        .diagonal = {pro(690, 1187), pro(497, 1187), pro(581, 1187), pro(1078, 1187), pro(908, 1187)},
        .diagonalB = {pro(896, 1502), pro(690, 1700), pro(787, 1550), pro(981, 1441), pro(1090, 1369)},
        .diagonalA = pro(654, 775),
        .diagonalShield = pro(739, 1575),
        .diagonalShieldDown = pro(799, 1550),
    },
    .cStick = FullTilt,
    .cStickDiagonal = pro(813, 1523),
    .cStickModX = pro(1700, 676),
    .lightShield = 0, .midShield = 0,
    .modXDiagonalShieldB = {},
};

// HayBox
constexpr StickValues kRivalsSticks = {
    .up = 100, .down = 100, .left = 100, .right = 100,
    .diagonalUp = {}, .diagonalDown = {}, .diagonalShieldDown = {},
    .modX = {
        .side = 66, .sideA = 44, .sideB = 0, .sideShield = 0,
        .vertical = 44, .verticalA = 67, .verticalShield = 0,
        .diagonal = {{59, 23}, {51, 43}, {49, 35}, {52, 31}, {49, 24}},
        .diagonalB = {}, .diagonalA = {}, .diagonalShield = {}, .diagonalShieldDown = {},
    },
    .modY = {
        .side = 44, .sideA = 0, .sideB = 0, .sideShield = 0,
        .vertical = 67, .verticalA = 0, .verticalShield = 0,
        .diagonal = {{44, 113}, {47, 57}, {45, 63}, {44, 74}, {44, 90}},
        .diagonalB = {}, .diagonalA = {}, .diagonalShield = {}, .diagonalShieldDown = {},
    },
    .cStick = 100,
    .cStickDiagonal = {},
    .cStickModX = {},
    .lightShield = 49, .midShield = 94,
    .modXDiagonalShieldB = {},
};

// Our own values
constexpr StickValues kRivals2Sticks = {
    .up = 127, .down = 127, .left = 127, .right = 127,
    .diagonalUp = {}, .diagonalDown = {}, .diagonalShieldDown = {},
    .modX = {
        .side = 106, .sideA = 0, .sideB = 0, .sideShield = 0,
        .vertical = 96, .verticalA = 0, .verticalShield = 0,
        .diagonal = {{82, 44}, {74, 65}, {71, 56}, {75, 52}, {71, 44}},
        .diagonalB = {}, .diagonalA = {}, .diagonalShield = {}, .diagonalShieldDown = {},
    },
    .modY = {
        .side = 66, .sideA = 0, .sideB = 0, .sideShield = 0,
        .vertical = 92, .verticalA = 0, .verticalShield = 0,
        .diagonal = {{65, 127}, {70, 81}, {67, 87}, {66, 99}, {66, 116}},
        .diagonalB = {}, .diagonalA = {}, .diagonalShield = {}, .diagonalShieldDown = {},
    },
    .cStick = 127,
    .cStickDiagonal = {},
    .cStickModX = {},
    .lightShield = 49, .midShield = 94,
    .modXDiagonalShieldB = {},
};

// The official Glyph firmware 1.0.8b (7054f8a-DIRTY). Without a modifier its
// shield angle also counts upward, and with one Z has an angle of its own.
constexpr StickValues kOfficialRivals2Sticks = {
    .up = 127, .down = 127, .left = 127, .right = 127,
    .diagonalUp = {105, 110}, .diagonalDown = {105, 110}, .diagonalShieldDown = {105, 105},
    .modX = {
        .side = 85, .sideA = 0, .sideB = 0, .sideShield = 0,
        .vertical = 57, .verticalA = 0, .verticalShield = 0,
        .diagonal = {{75, 44}, {67, 64}, {77, 60}, {78, 55}, {78, 50}},
        .diagonalB = {{123, 55}, {117, 98}, {125, 88}, {115, 77}, {120, 67}},
        .diagonalA = {77, 57},
        .diagonalShield = {90, 42},
        .diagonalShieldDown = {},
    },
    .modY = {
        .side = 57, .sideA = 0, .sideB = 0, .sideShield = 0,
        .vertical = 102, .verticalA = 0, .verticalShield = 0,
        .diagonal = {{44, 75}, {64, 67}, {60, 77}, {55, 78}, {50, 78}},
        .diagonalB = {{55, 123}, {87, 117}, {78, 125}, {77, 115}, {67, 120}},
        .diagonalA = {},
        .diagonalShield = {57, 102},
        .diagonalShieldDown = {},
    },
    .cStick = 127,
    .cStickDiagonal = {},
    .cStickModX = {},
    .lightShield = 0, .midShield = 0, // the Profile's own
    .modXDiagonalShieldB = {},
};
constexpr Point kOfficialModXZ = {57, 44};
constexpr Point kOfficialModYZ = {44, 57};

constexpr StickValues kFullSticks = {
    .up = 127, .down = 127, .left = 127, .right = 127,
    .diagonalUp = {}, .diagonalDown = {}, .diagonalShieldDown = {},
    .modX = {}, .modY = {},
    .cStick = 127,
    .cStickDiagonal = {},
    .cStickModX = {},
    .lightShield = 49, .midShield = 94,
    .modXDiagonalShieldB = {},
};

constexpr uint64_t mask(std::initializer_list<Button> buttons)
{
    uint64_t result = 0;
    for (const Button button : buttons)
        result |= buttonMask(button);
    return result;
}

constexpr uint64_t kPlatformLit = mask({LF1, LF2, LF3, LF4, LT1, LT2, RF1, RF2, RF3, RF4, RF5, RF6, RF7, RF8,
    RT1, RT2, RT3, RT4, RT5, MB1});
constexpr uint64_t kSplitFgcLit = mask({LF1, LF2, LF3, LT1, RF1, RF2, RF3, RF4, RF5, RF6, RF7, RF8, RF10,
    RT1, RT5, MB1});
constexpr uint64_t kFgcLit = mask({LF1, LF2, LF3, LT1, RF1, RF2, RF3, RF4, RF5, RF6, RF7, RF8, MB1});

struct BuiltIn {
    const char* name;
    Game game;
    const Binding* bindings;
    uint8_t bindingCount;
    const StickValues& sticks;
    bool analogTriggers;
    uint64_t litButtons;
};

template <size_t N>
constexpr BuiltIn builtIn(const char* name, Game game, const Binding (&bindings)[N], const StickValues& sticks,
    bool analogTriggers, uint64_t litButtons)
{
    return {name, game, bindings, N, sticks, analogTriggers, litButtons};
}

constexpr BuiltIn kBuiltIns[] = {
    builtIn("Melee",     Game::Melee,    kMelee,    kMeleeSticks,    true,  kPlatformLit),
    builtIn("Brawl",     Game::ProjectM, kProjectM, kProjectMSticks, true,  kPlatformLit),
    builtIn("Ultimate",  Game::Ultimate, kUltimate, kUltimateSticks, false, kPlatformLit),
    builtIn("Rivals",    Game::Rivals,   kRivals,   kRivalsSticks,   false, kPlatformLit),
    builtIn("Rivals 2",  Game::Rivals2,  kRivals,   kRivals2Sticks,  false, kPlatformLit),
    builtIn("Smash64",   Game::Smash64,  kSmash64,  kFullSticks,     false, mask({MB1})),
    builtIn("Split FGC", Game::Fgc,      kSplitFgc, kFullSticks,     false, kSplitFgcLit),
    builtIn("FGC",       Game::Fgc,      kFgc,      kFullSticks,     false, kFgcLit),
};
static_assert(sizeof(kBuiltIns) / sizeof(kBuiltIns[0]) == BuiltInProfileCount);

bool isSet(UsbPoint point) { return point.x != 0 || point.y != 0; }

uint16_t firstSet(std::initializer_list<uint16_t> values)
{
    for (const uint16_t value : values) {
        if (value != 0)
            return value;
    }
    return 0;
}

UsbPoint firstSet(std::initializer_list<UsbPoint> points)
{
    for (const UsbPoint point : points) {
        if (isSet(point))
            return point;
    }
    return {};
}

// The buttons that change stick values while held
struct Held { bool a, b, shield; };

UsbPoint modifiedDiagonal(const UsbModifierValues& values, UsbPoint shieldB, UsbPoint z, Game game, Held held, int8_t x, int8_t y, CDirection c)
{
    UsbPoint shield = {};
    if (held.shield) {
        // HayBox checks left instead of down in Ultimate
        const bool useDown = game == Game::Ultimate ? x < 0 : y < 0;
        shield = firstSet({useDown ? values.diagonalShieldDown : UsbPoint{}, values.diagonalShield});
        if (held.b && values.sideB != 0 && isSet(shield))
            shield.x = values.sideB;
        if (held.b && isSet(shieldB))
            shield = shieldB;
    }
    const UsbPoint withC = c != CNone ? values.diagonal[c] : UsbPoint{};
    // In Brawl and Project M the C buttons also override the airdodge angle
    return firstSet({
        game == Game::ProjectM ? withC : UsbPoint{},
        shield,
        held.a ? values.diagonalA : UsbPoint{},
        z,
        held.b && c != CNone ? values.diagonalB[c] : UsbPoint{},
        withC,
        held.b ? values.diagonalB[CNone] : UsbPoint{},
        values.diagonal[CNone],
    });
}

// Where a value in StickValues is the x of a point. The one after it is its y.
bool startsPoint(size_t index)
{
    if (index >= offsetof(StickValues, modX) && index < offsetof(StickValues, cStick)) {
        const size_t inModifier = (index - offsetof(StickValues, modX)) % sizeof(ModifierValues);
        constexpr size_t points = offsetof(ModifierValues, diagonal);
        return inModifier >= points && (inModifier - points) % 2 == 0;
    }
    return index == offsetof(StickValues, diagonalUp) || index == offsetof(StickValues, diagonalDown) ||
        index == offsetof(StickValues, diagonalShieldDown) || index == offsetof(StickValues, cStickDiagonal) ||
        index == offsetof(StickValues, cStickModX) || index == offsetof(StickValues, modXDiagonalShieldB);
}

uint8_t colorIndex(const GlyphProfile& profile, uint8_t button)
{
    return profile.buttonColors.bytes[button / 2] >> (button % 2 * 4) & 0xF;
}

void setPaletteColor(GlyphProfile& profile, uint8_t index, uint32_t color)
{
    for (uint8_t i = 0; i < 3; i++)
        profile.palette.bytes[index * 3 + i] = color >> (16 - i * 8);
}

int8_t sign(bool positive, bool negative) { return static_cast<int8_t>(positive) - static_cast<int8_t>(negative); }

template <typename Field>
void copyBytes(Field& field, const void* source)
{
    memcpy(field.bytes, source, sizeof(field.bytes));
    field.size = sizeof(field.bytes);
}

// What a loaded byte field does not have comes from the fallback
template <typename Field>
void repairBytes(bool& hasField, Field& field, const Field& fallback, size_t valueSize = 1)
{
    if (!hasField || field.size != sizeof(field.bytes)) {
        const Field saved = field;
        field = fallback;
        if (hasField)
            takeBytes(field, saved.bytes, saved.size, valueSize);
    }
    hasField = true;
}

// These have no less specific value to fall back on
constexpr uint8_t kNeededSticks[] = {GLYPH_STICK_UP, GLYPH_STICK_DOWN, GLYPH_STICK_LEFT, GLYPH_STICK_RIGHT,
    GLYPH_STICK_C_STICK, GLYPH_STICK_LIGHT_SHIELD, GLYPH_STICK_MID_SHIELD};

void repairProfile(GlyphProfile& profile)
{
    if (!profile.has_game || profile.game >= static_cast<uint8_t>(Game::Count))
        profile.game = static_cast<uint8_t>(Game::Melee);
    profile.has_game = true;

    const GlyphProfile fallback = builtInProfile(firstBuiltIn(profile.game));

    if (!profile.has_name || !nameFits(profile.name))
        memcpy(profile.name, fallback.name, sizeof(profile.name));
    profile.has_name = true;
    if (!profile.has_tournament)
        profile.tournament = fallback.tournament;
    profile.has_tournament = true;
    if (!profile.has_lastInputMode)
        profile.lastInputMode = fallback.lastInputMode;
    profile.has_lastInputMode = true;
    if (!profile.has_lastInputType)
        profile.lastInputType = fallback.lastInputType;
    profile.has_lastInputType = true;
    if (!profile.has_analogTriggers)
        profile.analogTriggers = fallback.analogTriggers;
    profile.has_analogTriggers = true;
    if (!profile.has_wavedash || profile.wavedash >= static_cast<uint8_t>(Wavedash::Count))
        profile.wavedash = fallback.wavedash;
    profile.has_wavedash = true;
    if (!profile.has_rivals2Sticks || profile.rivals2Sticks >= static_cast<uint8_t>(Rivals2Sticks::Count))
        profile.rivals2Sticks = fallback.rivals2Sticks;
    profile.has_rivals2Sticks = true;

    repairBytes(profile.has_buttons, profile.buttons, fallback.buttons);
    repairBytes(profile.has_socd, profile.socd, fallback.socd);
    repairBytes(profile.has_sticks, profile.sticks, fallback.sticks);
    repairBytes(profile.has_palette, profile.palette, fallback.palette);
    repairBytes(profile.has_buttonColors, profile.buttonColors, fallback.buttonColors);

    for (uint8_t& function : profile.buttons.bytes) {
        if (function >= static_cast<uint8_t>(Function::Count))
            function = static_cast<uint8_t>(Function::None);
    }
    if (!hasRuleset(profile) || !buttonsFollowRuleset(profile))
        profile.tournament = false;
    setPaletteColor(profile, 0, 0); // so that a button can always go without a color
    for (uint8_t axis = 0; axis < SocdAxisCount; axis++) {
        if (!socdModeFits(static_cast<SocdAxis>(axis), profile.socd.bytes[axis]))
            profile.socd.bytes[axis] = SOCD_AXIS_MODE_NEUTRAL;
    }
    for (uint8_t& value : profile.sticks.bytes)
        value = std::min(value, kMaxStickValue);
    if (!profile.has_usbSticks || profile.usbSticks.size != sizeof(profile.usbSticks.bytes)) { // saved before there were all of them
        GlyphProfile converted = profile;
        convertToUsb(converted);
        repairBytes(profile.has_usbSticks, profile.usbSticks, converted.usbSticks, sizeof(uint16_t));
    }
    for (const StickList list : {StickList::GameCube, StickList::Usb}) {
        for (const uint8_t place : kNeededSticks) {
            if (stickValue(profile, list, place) == 0)
                setStickValue(profile, list, place, stickValue(fallback, list, place));
        }
    }
}

} // namespace

uint8_t firstBuiltIn(uint8_t game)
{
    uint8_t index = 0;
    while (static_cast<uint8_t>(kBuiltIns[index].game) != game)
        index++;
    return index;
}

GlyphProfile builtInProfile(uint8_t index)
{
    const BuiltIn& source = kBuiltIns[index];
    GlyphProfile profile = GlyphProfile_init_zero;

    profile.has_name = true;
    strncpy(profile.name, source.name, sizeof(profile.name) - 1);
    profile.has_game = true;
    profile.game = static_cast<uint8_t>(source.game);
    profile.has_tournament = true;
    profile.tournament = source.game == Game::Melee;
    profile.has_lastInputMode = true;
    profile.lastInputMode = INPUT_MODE_CONFIG;
    profile.has_lastInputType = true;
    if (source.game == Game::Smash64) { // meant for the Switch's N64 controller
        profile.lastInputMode = INPUT_MODE_SWITCH_PRO;
        profile.lastInputType = SWITCH_PRO_CONTROLLER_TYPE_N64;
    }
    profile.has_analogTriggers = true;
    profile.analogTriggers = source.analogTriggers;

    uint8_t functions[ButtonCount] = {};
    if (source.game <= Game::Rivals2) {
        for (const Binding& binding : kPlatform)
            functions[binding.button] = static_cast<uint8_t>(binding.function);
    }
    for (uint8_t i = 0; i < source.bindingCount; i++)
        functions[source.bindings[i].button] = static_cast<uint8_t>(source.bindings[i].function);
    profile.has_buttons = true;
    copyBytes(profile.buttons, functions);

    uint8_t socd[SocdAxisCount] = {}; // SOCD_AXIS_MODE_NEUTRAL
    if (source.game == Game::Melee) // CarVac's build sends opposite D-pad directions as they are
        socd[DpadVertical] = socd[DpadHorizontal] = SOCD_AXIS_MODE_OFF;
    profile.has_socd = true;
    copyBytes(profile.socd, socd);

    profile.has_wavedash = true;
    profile.wavedash = static_cast<uint8_t>(Wavedash::Legacy);
    profile.has_rivals2Sticks = true;
    profile.rivals2Sticks = static_cast<uint8_t>(Rivals2Sticks::Ours);

    profile.has_sticks = true;
    copyBytes(profile.sticks, &source.sticks);
    convertToUsb(profile);

    profile.has_palette = profile.has_buttonColors = true;
    profile.palette.size = sizeof(profile.palette.bytes);
    profile.buttonColors.size = sizeof(profile.buttonColors.bytes);
    for (uint8_t button = 0; button < ButtonCount; button++) {
        if (source.litButtons & buttonMask(static_cast<Button>(button)))
            setButtonColor(profile, button, DefaultColor);
    }

    return profile;
}

void convertToUsb(GlyphProfile& profile)
{
    const uint8_t* own = profile.sticks.bytes;
    const uint8_t* came = reinterpret_cast<const uint8_t*>(&kBuiltIns[firstBuiltIn(profile.game)].sticks);
    uint16_t ultimate[sizeof(StickValues)], usb[sizeof(StickValues)];
    memcpy(ultimate, &kUltimateUsbSticks, sizeof(ultimate));
    for (size_t i = 0, count; i < sizeof(StickValues); i += count) {
        count = startsPoint(i) ? 2 : 1;
        const bool unchanged = memcmp(own + i, came + i, count) == 0;
        const bool full = i < offsetof(StickValues, diagonalUp) || i == offsetof(StickValues, cStick);
        for (size_t k = i; k < i + count; k++) {
            usb[k] = isShield(k) ? 0 :
                unchanged && profile.game == static_cast<uint8_t>(Game::Ultimate) ? ultimate[k] :
                unchanged && full ? FullTilt : tiltOf(own[k]);
        }
    }
    copyBytes(profile.usbSticks, usb);
    profile.has_usbSticks = true;
}

uint32_t paletteColor(const GlyphProfile& profile, uint8_t index)
{
    const uint8_t* color = &profile.palette.bytes[index * 3];
    return color[0] << 16 | color[1] << 8 | color[2];
}

uint32_t buttonColor(const GlyphProfile& profile, uint8_t button)
{
    return paletteColor(profile, colorIndex(profile, button));
}

bool setButtonColor(GlyphProfile& profile, uint8_t button, uint32_t color)
{
    uint16_t used = 1; // the first one stays black
    for (uint8_t i = 0; i < ButtonCount; i++) {
        if (i != button) // its own place is free for the new one
            used |= 1 << colorIndex(profile, i);
    }

    uint8_t index = PaletteColors;
    for (uint8_t i = 0; i < PaletteColors; i++) {
        if (paletteColor(profile, i) == color) {
            index = i;
            break;
        }
        // Rather an empty place than a color nothing uses right now
        if (!(used >> i & 1) && (index == PaletteColors || (paletteColor(profile, index) != 0 && paletteColor(profile, i) == 0)))
            index = i;
    }
    if (index == PaletteColors)
        return false;

    setPaletteColor(profile, index, color);
    uint8_t& pair = profile.buttonColors.bytes[button / 2];
    const uint8_t shift = button % 2 * 4;
    pair = (pair & ~(0xF << shift)) | index << shift;
    return true;
}

bool hasFunction(const GlyphProfile& profile, Function function)
{
    const auto& functions = profile.buttons.bytes;
    return std::find(std::begin(functions), std::end(functions), static_cast<uint8_t>(function)) != std::end(functions);
}

uint16_t stickValue(const GlyphProfile& profile, StickList list, uint8_t place)
{
    if (list == StickList::GameCube || isShield(place))
        return profile.sticks.bytes[place];
    uint16_t value;
    memcpy(&value, profile.usbSticks.bytes + place * sizeof(value), sizeof(value));
    return value;
}

void setStickValue(GlyphProfile& profile, StickList list, uint8_t place, uint16_t value)
{
    if (list == StickList::GameCube || isShield(place))
        profile.sticks.bytes[place] = value;
    else
        memcpy(profile.usbSticks.bytes + place * sizeof(value), &value, sizeof(value));
}

uint8_t officialStickValue(uint8_t place)
{
    static constexpr struct { StickValues sticks; Point modXZ, modYZ; } values = {kOfficialRivals2Sticks, kOfficialModXZ, kOfficialModYZ};
    static_assert(offsetof(decltype(values), modXZ) == GLYPH_STICK_OFFICIAL_MOD_X_Z && offsetof(decltype(values), modYZ) == GLYPH_STICK_OFFICIAL_MOD_Y_Z);
    static_assert(sizeof(values) == kOfficialStickPlaces);
    return reinterpret_cast<const uint8_t*>(&values)[place];
}

uint8_t widerStickValue(uint8_t place)
{
    switch (place) {
        case GLYPH_STICK_MOD_X + int{GLYPH_MODIFIER_DIAGONAL_SHIELD}: return kWiderShield.x;
        case GLYPH_STICK_MOD_X + int{GLYPH_MODIFIER_DIAGONAL_SHIELD} + 1: return kWiderShield.y;
        case GLYPH_STICK_MOD_X_DIAGONAL_SHIELD_B: return kWiderShieldB.x;
        case GLYPH_STICK_MOD_X_DIAGONAL_SHIELD_B + 1: return kWiderShieldB.y;
        default: return 0;
    }
}

bool socdModeFits(SocdAxis axis, uint8_t mode)
{
    const bool vertical = axis % 2 == 0, dpad = axis == DpadVertical || axis == DpadHorizontal;
    return mode <= SOCD_AXIS_MODE_UP_PRIORITY && (mode != SOCD_AXIS_MODE_UP_PRIORITY || vertical) && (mode != SOCD_AXIS_MODE_OFF || dpad);
}

bool nameFits(const char* name)
{
    const size_t length = strlen(name);
    return length < sizeof(GlyphProfile::name) && std::all_of(name, name + length, [](char c) { return c >= ' ' && c <= '~'; }) &&
        !std::all_of(name, name + length, [](char c) { return c == ' '; });
}

const char* invalidField(const GlyphProfile& profile)
{
    for (const uint8_t function : profile.buttons.bytes) {
        if (function >= static_cast<uint8_t>(Function::Count))
            return "buttons";
    }
    for (uint8_t axis = 0; axis < SocdAxisCount; axis++) {
        if (!socdModeFits(static_cast<SocdAxis>(axis), profile.socd.bytes[axis]))
            return "socd";
    }
    const auto lacks = [&profile](StickList list) {
        return std::any_of(std::begin(kNeededSticks), std::end(kNeededSticks), [&](uint8_t place) { return stickValue(profile, list, place) == 0; });
    };
    for (const uint8_t value : profile.sticks.bytes) {
        if (value > kMaxStickValue)
            return "sticks";
    }
    if (lacks(StickList::GameCube))
        return "sticks";
    if (lacks(StickList::Usb))
        return "usbSticks";
    return paletteColor(profile, 0) != 0 ? "palette" : nullptr;
}

bool buttonsFollowRuleset(const GlyphProfile& profile)
{
    uint64_t used = 0;
    for (const uint8_t function : profile.buttons.bytes) {
        // Turbo and macros do nothing with Tournament on
        if (function == static_cast<uint8_t>(Function::None) || function >= static_cast<uint8_t>(Function::Turbo))
            continue;
        if (used >> function & 1)
            return false;
        used |= uint64_t{1} << function;
    }
    return true;
}

void resetProfile(GlyphOptions& options, uint8_t index)
{
    GlyphProfile& profile = options.profiles[index];
    const auto suits = [&](uint8_t i) { return static_cast<uint8_t>(kBuiltIns[i].game) == profile.game; };
    uint8_t source = index < BuiltInProfileCount && suits(index) ? index : firstBuiltIn(profile.game);
    for (uint8_t i = 0; i < BuiltInProfileCount; i++) { // the web config can move Profiles
        if (suits(i) && strcmp(kBuiltIns[i].name, profile.name) == 0)
            source = i;
    }
    GlyphProfile fresh = builtInProfile(source);
    memcpy(fresh.name, profile.name, sizeof(fresh.name));
    fresh.lastInputMode = profile.lastInputMode;
    fresh.lastInputType = profile.lastInputType;
    profile = fresh;
}

void initOptions(GlyphOptions& options)
{
    if (options.profiles_count == 0) {
        for (uint8_t i = 0; i < BuiltInProfileCount; i++)
            options.profiles[i] = builtInProfile(i);
        options.profiles_count = BuiltInProfileCount;
    }
    for (pb_size_t i = 0; i < options.profiles_count; i++)
        repairProfile(options.profiles[i]);

    if (!options.has_activeProfile || options.activeProfile >= options.profiles_count)
        options.activeProfile = 0;
    options.has_activeProfile = true;
    if (!options.has_buttonViewer)
        options.buttonViewer = true;
    options.has_buttonViewer = true;
}

// Returns 1, -1 or 0 for one axis. Upstream's cleaner cannot be used here: it
// keeps a single history for the whole controller.
int8_t ProfileResolver::clean(const GlyphProfile& profile, SocdAxis axis, bool positive, bool negative)
{
    if (!(positive && negative)) {
        last[axis] = sign(positive, negative);
        return last[axis];
    }

    const bool vertical = axis % 2 == 0;
    switch (profile.socd.bytes[axis]) {
        case SOCD_AXIS_MODE_LAST_WIN: return -last[axis];
        case SOCD_AXIS_MODE_FIRST_WIN: return last[axis];
        case SOCD_AXIS_MODE_UP_PRIORITY: return vertical ? 1 : 0;
        default: return 0;
    }
}

uint64_t activeFunctions(const GlyphProfile& profile, uint64_t pressed)
{
    uint64_t active = 0;
    for (uint8_t button = 0; button < ButtonCount; button++) {
        if (pressed & buttonMask(static_cast<Button>(button)))
            active |= uint64_t{1} << profile.buttons.bytes[button];
    }
    return active;
}

Output ProfileResolver::resolve(const GlyphProfile& profile, uint64_t pressed, StickList list)
{
    const Game game = static_cast<Game>(profile.game);
    const bool official = usesOfficialSticks(profile);
    const bool usb = list == StickList::Usb && !official;
    const bool wider = game == Game::Melee && profile.wavedash == static_cast<uint8_t>(Wavedash::Wider);
    // Both lists in one form, so that the buttons below work the same with either. The one for
    // USB has it already, and is only copied to change it: that takes 6 us of every pass.
    UsbStickValues copy;
    if (usb && wider) {
        memcpy(&copy, profile.usbSticks.bytes, sizeof(copy));
    } else if (!usb) {
        const uint8_t* values = official ? reinterpret_cast<const uint8_t*>(&kOfficialRivals2Sticks) : profile.sticks.bytes;
        std::copy(values, values + sizeof(StickValues), reinterpret_cast<uint16_t*>(&copy));
    }
    if (wider) {
        const auto set = [usb](UsbPoint& point, Point wider) {
            point = usb ? UsbPoint{tiltOf(wider.x), tiltOf(wider.y)} : UsbPoint{wider.x, wider.y};
        };
        set(copy.modX.diagonalShield, kWiderShield);
        set(copy.modXDiagonalShieldB, kWiderShieldB);
    }
    static_assert(offsetof(GlyphProfile, usbSticks.bytes) % alignof(UsbStickValues) == 0);
    const UsbStickValues& sticks = usb && !wider ? *reinterpret_cast<const UsbStickValues*>(profile.usbSticks.bytes) : copy;
    const uint8_t lightShield = profile.sticks.bytes[offsetof(StickValues, lightShield)];
    const uint8_t midShield = profile.sticks.bytes[offsetof(StickValues, midShield)];

    const uint64_t active = activeFunctions(profile, pressed);
    const auto on = [active](Function function) { return (active >> static_cast<uint8_t>(function) & 1) != 0; };

    Output output;
    output.fn = on(F::Fn);
    output.triggers = (active >> static_cast<uint8_t>(F::Turbo)) & 0x7F;
    output.buttons = (active >> static_cast<uint8_t>(F::B1)) & 0xFFFF;              // B1 to A4 are bits 0 to 15
    output.buttons |= ((active >> static_cast<uint8_t>(F::E1)) & 0xFFF) * GAMEPAD_MASK_E1; // E1 to E12 are bits 20 to 31

    // Directions. Holding both modifiers turns the C buttons into a D-pad.
    const bool modX = on(F::ModX), modY = on(F::ModY);
    const bool layer = modX && modY;
    const int8_t cX = clean(profile, CStickHorizontal, on(F::CStickRight), on(F::CStickLeft));
    const int8_t cY = clean(profile, CStickVertical, on(F::CStickUp), on(F::CStickDown));
    const bool dpadUp = on(F::DpadUp) || (layer && cY > 0), dpadDown = on(F::DpadDown) || (layer && cY < 0);
    const bool dpadLeft = on(F::DpadLeft) || (layer && cX < 0), dpadRight = on(F::DpadRight) || (layer && cX > 0);

    const int8_t dpadY = clean(profile, DpadVertical, dpadUp, dpadDown);
    const int8_t dpadX = clean(profile, DpadHorizontal, dpadRight, dpadLeft);
    const int8_t x = clean(profile, LeftStickHorizontal, on(F::LeftStickRight), on(F::LeftStickLeft));
    const int8_t y = clean(profile, LeftStickVertical, on(F::LeftStickUp), on(F::LeftStickDown));

    if (dpadY != 0) output.dpad |= dpadY > 0 ? GAMEPAD_MASK_UP : GAMEPAD_MASK_DOWN;
    if (dpadX != 0) output.dpad |= dpadX > 0 ? GAMEPAD_MASK_RIGHT : GAMEPAD_MASK_LEFT;
    if (dpadY == 0 && dpadUp && dpadDown && profile.socd.bytes[DpadVertical] == SOCD_AXIS_MODE_OFF)
        output.dpad |= GAMEPAD_MASK_UP | GAMEPAD_MASK_DOWN;
    if (dpadX == 0 && dpadLeft && dpadRight && profile.socd.bytes[DpadHorizontal] == SOCD_AXIS_MODE_OFF)
        output.dpad |= GAMEPAD_MASK_LEFT | GAMEPAD_MASK_RIGHT;

    // Left stick
    const Held held = {
        on(F::B1),
        on(F::B2),
        on(F::R2) || (game != Game::ProjectM && (on(F::L2) || on(F::LightShield) || on(F::MidShield))),
    };
    // Which C direction counts when two are held differs in Project M
    const CDirection c = cX > 0 ? CRight
        : game == Game::ProjectM ? (cX < 0 ? CLeft : cY < 0 ? CDown : cY > 0 ? CUp : CNone)
        : cY > 0 ? CUp : cX < 0 ? CLeft : cY < 0 ? CDown : CNone;
    const bool diagonal = x != 0 && y != 0;
    UsbPoint left = {x > 0 ? sticks.right : sticks.left, y > 0 ? sticks.up : sticks.down};
    if (modX || modY) {
        const UsbModifierValues& values = modY ? sticks.modY : sticks.modX;
        const bool bothHeld = on(F::LeftStickLeft) && on(F::LeftStickRight);
        if (diagonal) {
            const Point z = !official || !on(F::R1) ? Point{} : modY ? kOfficialModYZ : kOfficialModXZ;
            left = firstSet({modifiedDiagonal(values, modY ? UsbPoint{} : sticks.modXDiagonalShieldB, {z.x, z.y}, game, held, x, y, c), left});
        } else {
            // Left and right together ignore the modifier in Project M, for the longest ledgedash
            const bool ledgedash = bothHeld && y == 0 && game == Game::ProjectM && !on(F::L2) && !on(F::LightShield);
            if (!ledgedash)
                left.x = firstSet({held.a ? values.sideA : uint16_t{0}, held.shield ? values.sideShield : uint16_t{0},
                    held.b ? values.sideB : uint16_t{0}, values.side, left.x});
            left.y = firstSet({held.a ? values.verticalA : uint16_t{0}, held.shield ? values.verticalShield : uint16_t{0},
                values.vertical, left.y});
        }
    } else if (diagonal) {
        left = firstSet({(y < 0 || official) && held.shield ? sticks.diagonalShieldDown : UsbPoint{},
            y < 0 ? sticks.diagonalDown : sticks.diagonalUp, left});
    }
    output.leftX = x * left.x;
    output.leftY = y * left.y;

    // C-stick
    if (!layer) {
        output.cX = cX * sticks.cStick;
        output.cY = cY * sticks.cStick;
        // Ultimate only angles smash attacks on a diagonal without shield
        if (modX && cX != 0 && isSet(sticks.cStickModX) && (game != Game::Ultimate || (diagonal && !held.shield))) {
            output.cX = cX * sticks.cStickModX.x;
            output.cY = y * sticks.cStickModX.y;
        }
        // Project M keeps C-up diagonals at full range
        if (cX != 0 && cY != 0 && isSet(sticks.cStickDiagonal) && !(game == Game::ProjectM && cY > 0)) {
            output.cX = cX * sticks.cStickDiagonal.x;
            output.cY = cY * sticks.cStickDiagonal.y;
        }
    }

    // Triggers
    if (on(F::LightShield)) output.rightTrigger = lightShield;
    if (on(F::MidShield)) output.rightTrigger = std::max(output.rightTrigger, midShield);
    if (on(F::L2)) output.leftTrigger = FullPress;
    if (on(F::R2)) output.rightTrigger = std::max(output.rightTrigger, FullPress);

    return output;
}

uint64_t Debouncer::update(uint64_t reading, uint64_t nowUs, uint32_t delayUs)
{
    if (reading == pressed)
        return pressed;
    for (uint8_t button = 0; button < ButtonCount; button++) {
        const uint64_t mask = buttonMask(static_cast<Button>(button));
        if (((reading ^ pressed) & mask) && nowUs >= lockedUntil[button]) {
            pressed ^= mask;
            lockedUntil[button] = nowUs + delayUs;
        }
    }
    return pressed;
}

} // namespace glyph
