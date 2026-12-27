#include "glyph/controllers.h"

#include "gamepad/GamepadState.h"

namespace glyph
{
namespace
{

struct Move { uint32_t from, to; };

// A to Y, by name. The N64's X and Y are C buttons, so it has only the first two.
constexpr Move kSwitch[] = {
    {GAMEPAD_MASK_B1, GAMEPAD_MASK_B2}, {GAMEPAD_MASK_B2, GAMEPAD_MASK_B1},
    {GAMEPAD_MASK_B3, GAMEPAD_MASK_B4}, {GAMEPAD_MASK_B4, GAMEPAD_MASK_B3},
};
constexpr Move kGeneric[] = { // HayBox's DInput order
    {GAMEPAD_MASK_B2, GAMEPAD_MASK_B3}, {GAMEPAD_MASK_B3, GAMEPAD_MASK_B4}, {GAMEPAD_MASK_B4, GAMEPAD_MASK_B2},
    {GAMEPAD_MASK_R1, GAMEPAD_MASK_L1}, {GAMEPAD_MASK_R2, GAMEPAD_MASK_R1},
    {GAMEPAD_MASK_L1, GAMEPAD_MASK_L2}, {GAMEPAD_MASK_L2, GAMEPAD_MASK_R2},
    {GAMEPAD_MASK_L3, GAMEPAD_MASK_R3}, {GAMEPAD_MASK_R3, GAMEPAD_MASK_L3},
};

} // namespace

uint8_t controllerType(const GamepadOptions& options, InputMode mode)
{
    if (mode == INPUT_MODE_SWITCH_PRO)
        return options.switchProControllerType;
    return mode == INPUT_MODE_SWITCH2_PRO ? options.switch2ProIdentity : 0;
}

const Controller& controllerFor(const GamepadOptions& options, InputMode mode)
{
    uint8_t type = controllerType(options, mode);
    if (mode == INPUT_MODE_PS3 && options.inputDeviceType == INPUT_MODE_DEVICE_TYPE_WHEEL)
        type = INPUT_MODE_DEVICE_TYPE_WHEEL;
    const Controller* controller = findController(mode, type);
    if (controller == nullptr) // only damaged settings have such a type or mode
        controller = findController(mode, 0);
    return controller != nullptr ? *controller : kControllers[0];
}

const char* controllerName(const Controller& controller)
{
    return controller.name != nullptr ? controller.name : inputModeName(controller.mode);
}

bool worksWith(const Controller& controller, Game game)
{
    if (controller.mode == INPUT_MODE_GAMECUBE)
        return game == Game::Melee || game == Game::ProjectM || game == Game::Ultimate;
    return controller.flags & HasStick || game == Game::Smash64 || game == Game::Fgc;
}

uint32_t buttonsFor(const Controller& controller, uint32_t buttons)
{
    const Move* moves = kSwitch;
    size_t count = 0;
    switch (controller.order) {
        case ButtonOrder::Same: return buttons;
        case ButtonOrder::Switch: count = std::size(kSwitch); break;
        case ButtonOrder::N64: count = 2; break;
        case ButtonOrder::Generic:
            moves = kGeneric;
            count = std::size(kGeneric);
            break;
    }

    uint32_t result = buttons;
    for (size_t i = 0; i < count; i++)
        result &= ~moves[i].from;
    for (size_t i = 0; i < count; i++) {
        if (buttons & moves[i].from)
            result |= moves[i].to;
    }
    return result;
}

bool usesUsbPort(const GamepadOptions& options, InputMode mode)
{
    const InputModeAttributes* attributes = inputModeAttributes(mode);
    return attributes != nullptr && (attributes->usbHost == INPUT_MODE_USB_HOST_REQUIRED ||
        (attributes->authSetting != nullptr && options.*(attributes->authSetting) == INPUT_MODE_AUTH_TYPE_USB));
}

bool chooseMode(Config& config, InputMode mode)
{
    config.gamepadOptions.inputMode = mode;
    bool& usbPort = config.peripheralOptions.blockUSB0.enabled;
    if (usbPort || !usesUsbPort(config.gamepadOptions, mode))
        return false;
    usbPort = true;
    return true;
}

bool chooseController(Config& config, const Controller& controller)
{
    if (controller.mode == INPUT_MODE_SWITCH_PRO)
        config.gamepadOptions.switchProControllerType = static_cast<SwitchProControllerType>(controller.type);
    else if (controller.mode == INPUT_MODE_SWITCH2_PRO)
        config.gamepadOptions.switch2ProIdentity = static_cast<Switch2ProIdentity>(controller.type);
    return chooseMode(config, controller.mode);
}

void chooseProfile(Config& config, uint8_t index, bool console)
{
    GlyphOptions& options = config.glyphOptions;
    if (!console) {
        GlyphProfile& last = options.profiles[options.activeProfile];
        last.lastInputMode = config.gamepadOptions.inputMode;
        last.lastInputType = controllerType(config.gamepadOptions, config.gamepadOptions.inputMode);
    }
    options.activeProfile = index;
}

int hotkeyProfile(const GlyphOptions& options, GamepadHotkey action)
{
    const int count = options.profiles_count, active = options.activeProfile;
    const auto load = [=](int index) { return index < count ? index : active; };
    switch (action) {
        case HOTKEY_LOAD_PROFILE_1: return load(0);
        case HOTKEY_LOAD_PROFILE_2: return load(1);
        case HOTKEY_LOAD_PROFILE_3: return load(2);
        case HOTKEY_LOAD_PROFILE_4: return load(3);
        case HOTKEY_LOAD_PROFILE_5: return load(4);
        case HOTKEY_LOAD_PROFILE_6: return load(5);
        case HOTKEY_NEXT_PROFILE: return (active + 1) % count;
        case HOTKEY_PREVIOUS_PROFILE: return (active + count - 1) % count;
        default: return -1;
    }
}

} // namespace glyph
