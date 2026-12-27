#ifndef GLYPH_CONTROLLERS_H_
#define GLYPH_CONTROLLERS_H_

#include "config.pb.h"
#include "glyph/profiles.h"
#include "inputmodes.h"

#include <iterator>
#include <stddef.h>
#include <stdint.h>

// Every controller that the Glyph can act as, and all that differs between them.
// It adds to upstream's INPUT_MODE_ATTRIBUTES what only the Glyph needs. The menu,
// the web config and the output all read it. The build fails if upstream has an
// Input Mode or a Switch controller type that is not in here.
// No hardware calls, so it also runs in the PC tests.
namespace glyph
{

// What the Glyph can be plugged into, in the menu's order
enum class Machine : uint8_t { Pc, Switch, Switch2, PlayStation, Xbox, GameCube, Count, None = Count };
inline constexpr const char* kMachines[] = {"PC", "Switch", "Switch 2", "PlayStation", "Xbox", "GameCube / Wii"};
static_assert(std::size(kMachines) == static_cast<size_t>(Machine::Count));

// Which button reaches the host for A, B, X and Y, or for a button number. HayBox goes by name, upstream by position.
enum class ButtonOrder : uint8_t { Same, Switch, N64, Generic };

// The steps that a controller's sticks have. The web config has a choice for each up to JoyCon2Right.
enum class Sticks : uint8_t { SwitchPro, Switch2, Words, Bytes, JoyCon2Left, JoyCon2Right, Wheel };

enum ControllerFlags : uint8_t {
    HasStick = 1 << 0,
    AnalogTriggers = 1 << 1, // elsewhere upstream's driver turns any analog value into a full press, so only a full press counts, as in HayBox
    NeedsCenter = 1 << 2,    // the driver sends the sticks at rest as they are; the others send their own center
    Genesis = 1 << 3,        // the firmware Genesis allows has this one too
};

struct Controller {
    InputMode mode;
    uint8_t type;      // the controller type of a Switch mode, Wheel for a PS3 wheel, otherwise 0
    Machine machine;   // None: only the web config offers it
    const char* label; // in its machine's list
    const char* name;  // on its own, at most 9 characters. nullptr: upstream's name for the mode
    ButtonOrder order;
    Sticks sticks;
    uint8_t flags;
};

inline constexpr Controller kControllers[] = {
    {INPUT_MODE_XINPUT, 0, Machine::Pc, "PC", "PC", ButtonOrder::Same, Sticks::Words, HasStick | AnalogTriggers | Genesis},
    {INPUT_MODE_SINPUT, 0, Machine::None, nullptr, nullptr, ButtonOrder::Same, Sticks::Words, HasStick | AnalogTriggers},

    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_PRO, Machine::Switch, "Pro Controller", "Switch", ButtonOrder::Switch, Sticks::SwitchPro, HasStick | NeedsCenter},
    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_N64, Machine::Switch, "N64", "N64", ButtonOrder::N64, Sticks::SwitchPro, HasStick | NeedsCenter},
    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_SNES, Machine::Switch, "SNES", "SNES", ButtonOrder::Switch, Sticks::SwitchPro, NeedsCenter},
    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_NES, Machine::Switch, "NES", "NES", ButtonOrder::Switch, Sticks::SwitchPro, NeedsCenter},
    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_GENESIS, Machine::Switch, "Genesis", "Genesis", ButtonOrder::Same, Sticks::SwitchPro, NeedsCenter},
    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_JOYCON_PAIR, Machine::Switch, "Joy-Con", "Joy-Con", ButtonOrder::Switch, Sticks::SwitchPro, HasStick | NeedsCenter},
    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_JOYCON_LEFT, Machine::None, nullptr, nullptr, ButtonOrder::Switch, Sticks::SwitchPro, HasStick | NeedsCenter},
    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_JOYCON_RIGHT, Machine::None, nullptr, nullptr, ButtonOrder::Switch, Sticks::SwitchPro, HasStick | NeedsCenter},
    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_SUPER_FAMICOM, Machine::None, nullptr, nullptr, ButtonOrder::Switch, Sticks::SwitchPro, NeedsCenter},
    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_FAMICOM_I, Machine::None, nullptr, nullptr, ButtonOrder::Switch, Sticks::SwitchPro, NeedsCenter},
    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_FAMICOM_II, Machine::None, nullptr, nullptr, ButtonOrder::Switch, Sticks::SwitchPro, NeedsCenter},
    {INPUT_MODE_SWITCH_PRO, SWITCH_PRO_CONTROLLER_TYPE_MEGA_DRIVE, Machine::None, nullptr, nullptr, ButtonOrder::Same, Sticks::SwitchPro, NeedsCenter},

    {INPUT_MODE_SWITCH2_PRO, SWITCH2_PRO_IDENTITY_PRO, Machine::Switch2, "Switch 2", "Switch 2", ButtonOrder::Switch, Sticks::Switch2, HasStick | AnalogTriggers | NeedsCenter},
    {INPUT_MODE_SWITCH2_PRO, SWITCH2_PRO_IDENTITY_GAMECUBE, Machine::None, nullptr, nullptr, ButtonOrder::Switch, Sticks::Switch2, HasStick | AnalogTriggers | NeedsCenter},
    {INPUT_MODE_SWITCH2_PRO, SWITCH2_PRO_IDENTITY_JOYCON2_LEFT, Machine::None, nullptr, nullptr, ButtonOrder::Switch, Sticks::JoyCon2Left, HasStick | AnalogTriggers | NeedsCenter},
    {INPUT_MODE_SWITCH2_PRO, SWITCH2_PRO_IDENTITY_JOYCON2_RIGHT, Machine::None, nullptr, nullptr, ButtonOrder::Switch, Sticks::JoyCon2Right, HasStick | AnalogTriggers | NeedsCenter},

    {INPUT_MODE_PS5, 0, Machine::PlayStation, "PS5", "PS5", ButtonOrder::Same, Sticks::Bytes, HasStick | AnalogTriggers},
    {INPUT_MODE_PS4, 0, Machine::PlayStation, "PS4", "PS4", ButtonOrder::Same, Sticks::Bytes, HasStick | AnalogTriggers},
    {INPUT_MODE_PS3, 0, Machine::PlayStation, "PS3", "PS3", ButtonOrder::Same, Sticks::Bytes, HasStick | AnalogTriggers},
    {INPUT_MODE_PS3, INPUT_MODE_DEVICE_TYPE_WHEEL, Machine::None, nullptr, nullptr, ButtonOrder::Same, Sticks::Wheel, HasStick | AnalogTriggers},

    {INPUT_MODE_XBONE, 0, Machine::Xbox, "One / Series", "Xbox", ButtonOrder::Same, Sticks::Words, HasStick | AnalogTriggers},
    {INPUT_MODE_XBOXORIGINAL, 0, Machine::Xbox, "Original", "Old Xbox", ButtonOrder::Same, Sticks::Words, HasStick | AnalogTriggers | NeedsCenter},

    // Found by itself. In the menu for when it is not.
    {INPUT_MODE_GAMECUBE, 0, Machine::GameCube, "GameCube / Wii", "GameCube", ButtonOrder::Same, Sticks::Bytes, HasStick | AnalogTriggers | Genesis},

    {INPUT_MODE_GENERIC, 0, Machine::None, nullptr, nullptr, ButtonOrder::Generic, Sticks::Bytes, HasStick | Genesis}, // HayBox's DInput
    {INPUT_MODE_SWITCH, 0, Machine::None, nullptr, "Switch", ButtonOrder::Switch, Sticks::Bytes, HasStick}, // upstream's older one
    {INPUT_MODE_KEYBOARD, 0, Machine::None, nullptr, nullptr, ButtonOrder::Same, Sticks::Bytes, AnalogTriggers},
    {INPUT_MODE_MDMINI, 0, Machine::None, nullptr, nullptr, ButtonOrder::Same, Sticks::Bytes, AnalogTriggers},
    {INPUT_MODE_NEOGEO, 0, Machine::None, nullptr, nullptr, ButtonOrder::Same, Sticks::Bytes, 0},
    {INPUT_MODE_PCEMINI, 0, Machine::None, nullptr, nullptr, ButtonOrder::Same, Sticks::Bytes, AnalogTriggers},
    {INPUT_MODE_EGRET, 0, Machine::None, nullptr, nullptr, ButtonOrder::Same, Sticks::Bytes, AnalogTriggers},
    {INPUT_MODE_ASTRO, 0, Machine::None, nullptr, nullptr, ButtonOrder::Same, Sticks::Bytes, AnalogTriggers},
    {INPUT_MODE_PSCLASSIC, 0, Machine::None, nullptr, nullptr, ButtonOrder::Same, Sticks::Bytes, 0},
    {INPUT_MODE_CONFIG, 0, Machine::None, nullptr, nullptr, ButtonOrder::Same, Sticks::Bytes, AnalogTriggers},
};

// nullptr for a type that upstream does not define
constexpr const Controller* findController(InputMode mode, uint8_t type)
{
    for (const Controller& controller : kControllers) {
        if (controller.mode == mode && controller.type == type)
            return &controller;
    }
    return nullptr;
}

#define GLYPH_HAS_MODE(name, value) && findController(name, 0) != nullptr
static_assert(true InputMode_VALUELIST(GLYPH_HAS_MODE), "an Input Mode is not in kControllers");
#undef GLYPH_HAS_MODE
#define GLYPH_HAS_TYPE(name, value) && findController(INPUT_MODE_SWITCH_PRO, name) != nullptr
static_assert(true SwitchProControllerType_VALUELIST(GLYPH_HAS_TYPE), "a Switch controller is not in kControllers");
#undef GLYPH_HAS_TYPE
#define GLYPH_HAS_TYPE(name, value) && findController(INPUT_MODE_SWITCH2_PRO, name) != nullptr
static_assert(true Switch2ProIdentity_VALUELIST(GLYPH_HAS_TYPE), "a Switch 2 controller is not in kControllers");
#undef GLYPH_HAS_TYPE

// The controller type that is set for a mode, as a Profile remembers it
uint8_t controllerType(const GamepadOptions& options, InputMode mode);

// What the Glyph acts as in a mode, with the settings as they are
const Controller& controllerFor(const GamepadOptions& options, InputMode mode);

const char* controllerName(const Controller& controller);

// Whether the menu offers it for a Profile of this game
bool worksWith(const Controller& controller, Game game);

// Output::buttons, moved to where this controller has them
uint32_t buttonsFor(const Controller& controller, uint32_t buttons);

// Whether a mode authenticates with a device in the USB port, as it is set now
bool usesUsbPort(const GamepadOptions& options, InputMode mode);

// Every way to choose what the Glyph acts as ends in one of these: its menu, a
// button held while plugging in, the web config and PC lighting software. They
// turn the USB port on if the mode needs it, and never off. The caller saves and
// restarts. Return true if the port was off until now.
bool chooseMode(Config& config, InputMode mode); // with the controller type that is set for it
bool chooseController(Config& config, const Controller& controller);

// Switches to another Profile, from the menu or with a hotkey. The one until now remembers what it was plugged
// into, for the menu to offer later. A console is found by itself, so it is not remembered. The caller saves.
void chooseProfile(Config& config, uint8_t index, bool console);

// Where upstream's hotkeys for its own profiles go on a Glyph: the Profiles in the order of the menu.
// The one in use if there is no such Profile, and -1 for every other hotkey.
int hotkeyProfile(const GlyphOptions& options, GamepadHotkey action);

} // namespace glyph

#endif
