#ifndef GLYPH_PLUGS_H_
#define GLYPH_PLUGS_H_

#include "config.pb.h"
#include "inputmodes.h"

#include <stdint.h>

namespace glyph
{

// What the Glyph can be plugged into. Same names as on the menu.
enum class Machine : uint8_t { Pc, Switch, Switch2, PlayStation, Xbox, GameCube };

struct Plug {
    Machine machine;
    InputMode mode;
    uint8_t type;      // the controller type of a Switch mode, otherwise 0
    const char* label; // in its machine's list
    const char* name;  // on its own, at most 9 characters
};

constexpr Plug kPlugs[] = {
    {Machine::Pc,          INPUT_MODE_XINPUT,       0, "PC", "PC"},
    {Machine::Switch,      INPUT_MODE_SWITCH_PRO,   SWITCH_PRO_CONTROLLER_TYPE_PRO, "Pro Controller", "Switch"},
    {Machine::Switch,      INPUT_MODE_SWITCH_PRO,   SWITCH_PRO_CONTROLLER_TYPE_N64, "N64", "N64"},
    {Machine::Switch,      INPUT_MODE_SWITCH_PRO,   SWITCH_PRO_CONTROLLER_TYPE_SNES, "SNES", "SNES"},
    {Machine::Switch,      INPUT_MODE_SWITCH_PRO,   SWITCH_PRO_CONTROLLER_TYPE_NES, "NES", "NES"},
    {Machine::Switch,      INPUT_MODE_SWITCH_PRO,   SWITCH_PRO_CONTROLLER_TYPE_GENESIS, "Genesis", "Genesis"},
    {Machine::Switch,      INPUT_MODE_SWITCH_PRO,   SWITCH_PRO_CONTROLLER_TYPE_JOYCON_PAIR, "Joy-Con", "Joy-Con"},
    {Machine::Switch2,     INPUT_MODE_SWITCH2_PRO,  SWITCH2_PRO_IDENTITY_PRO, "Switch 2", "Switch 2"},
    {Machine::PlayStation, INPUT_MODE_PS5,          0, "PS5", "PS5"},
    {Machine::PlayStation, INPUT_MODE_PS4,          0, "PS4", "PS4"},
    {Machine::PlayStation, INPUT_MODE_PS3,          0, "PS3", "PS3"},
    {Machine::Xbox,        INPUT_MODE_XBONE,        0, "One / Series", "Xbox"},
    {Machine::Xbox,        INPUT_MODE_XBOXORIGINAL, 0, "Original", "Old Xbox"},
    {Machine::GameCube,    INPUT_MODE_GAMECUBE,     0, "GameCube / Wii", "GameCube"},
};

// The controller type that goes with a mode, as in Plug
inline uint8_t plugType(const GamepadOptions& options, InputMode mode)
{
    if (mode == INPUT_MODE_SWITCH_PRO)
        return options.switchProControllerType;
    return mode == INPUT_MODE_SWITCH2_PRO ? options.switch2ProIdentity : 0;
}

// nullptr for the modes and types that only the web config offers
inline const Plug* findPlug(InputMode mode, uint8_t type)
{
    for (const Plug& plug : kPlugs) {
        if (plug.mode == mode && plug.type == type)
            return &plug;
    }
    return nullptr;
}

inline const char* plugName(InputMode mode, uint8_t type)
{
    if (mode == INPUT_MODE_SWITCH) // upstream's older Switch controller, which only the web config offers
        return "Switch";
    const Plug* plug = findPlug(mode, type);
    return plug != nullptr ? plug->name : inputModeName(mode);
}

// Whether a mode authenticates with a device in the USB port, as it is set now
inline bool usesUsbPort(const GamepadOptions& options, InputMode mode)
{
    const InputModeAttributes* attributes = inputModeAttributes(mode);
    return attributes != nullptr && (attributes->usbHost == INPUT_MODE_USB_HOST_REQUIRED ||
        (attributes->authSetting != nullptr && options.*(attributes->authSetting) == INPUT_MODE_AUTH_TYPE_USB));
}

} // namespace glyph

#endif
