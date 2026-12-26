#include "addons/glyph_input.h"

#include "drivermanager.h"
#include "eventmanager.h"
#include "FlashPROM.h"
#include "gamepad.h"
#include "glyph/matrix.h"
#include "glyph/plugs.h"
#include "glyph/status.h"
#include "glyph/stick_output.h"
#include "storagemanager.h"

glyph::Status glyph::status;

void GlyphInput::setup() {
    if (GLYPH_MATRIX_INPUT_ENABLED)
        glyph::setupMatrix();
    findTriggerPins();
}

// Upstream only starts turbo and macros from pins. Nothing is connected to the
// ones mapped here; preprocess() presses them.
void GlyphInput::findTriggerPins() {
    static constexpr GpioAction actions[] = { GpioAction::BUTTON_PRESS_TURBO,
        GpioAction::BUTTON_PRESS_MACRO_1, GpioAction::BUTTON_PRESS_MACRO_2, GpioAction::BUTTON_PRESS_MACRO_3,
        GpioAction::BUTTON_PRESS_MACRO_4, GpioAction::BUTTON_PRESS_MACRO_5, GpioAction::BUTTON_PRESS_MACRO_6 };

    GpioMappingInfo* pinMappings = Storage::getInstance().getProfilePinMappings();
    allTriggerPins = 0;
    for (uint8_t i = 0; i < 7; i++) {
        triggerPins[i] = 0;
        for (Pin_t pin = 0; pin < (Pin_t)NUM_BANK0_GPIOS; pin++) {
            if (pinMappings[pin].action == actions[i])
                triggerPins[i] |= Mask_t{1} << pin;
        }
        allTriggerPins |= triggerPins[i];
    }
}

// Sends the menu buttons to the screen. Returns the buttons for the game: none while the menu shows.
uint64_t GlyphInput::updateMenu(uint64_t pressed) {
    using glyph::Menu;
    volatile Menu& menu = glyph::status.menu;
    const uint64_t now = getMicro();

    const GpioAction action = menuButtons.update(pressed, menu == Menu::Open, now);
    if (action != GpioAction::NONE)
        EventManager::getInstance().triggerEvent(new GPMenuNavigateEvent(action));

    if (menu != Menu::Closing) {
        closing = Closing::No;
    } else if (closing == Closing::No) {
        closing = Closing::Saving; // for this pass
        closedAt = 0;
    } else {
        // The flash is written by a timer, a moment after the save
        closing = Closing::Waiting;
        if (closedAt == 0)
            closedAt = now + (EEPROM_WRITE_WAIT + 5) * 1000;
        else if (now >= closedAt)
            menu = Menu::Closed;
    }

    ignored = menu == Menu::Closed ? ignored & pressed : ignored | pressed;
    return pressed & ~ignored;
}

void GlyphInput::preprocess() {
    Gamepad * gamepad = Storage::getInstance().GetGamepad();
    const GamepadOptions& options = gamepad->getOptions();
    const GlyphOptions& glyphOptions = Storage::getInstance().getConfig().glyphOptions;
    const GlyphProfile& profile = glyphOptions.profiles[glyphOptions.activeProfile];
    const InputMode mode = DriverManager::getInstance().getInputMode();

    if (activeProfile != glyphOptions.activeProfile) {
        activeProfile = glyphOptions.activeProfile;
        resolver.reset();
    }
    if (profile.tournament && !tournament)
        ruleset = glyph::MeleeRuleset(); // what happened before it was turned off no longer counts
    glyph::status.tournament = tournament = profile.tournament;

    uint64_t pressed = debouncer.update(glyph::scanMatrix(), getMicro(), options.debounceDelay * 1000);
    glyph::status.presses = glyph::status.presses ^ (pressed & ~glyph::status.pressed);
    glyph::status.pressed = pressed;
    if (mode != INPUT_MODE_CONFIG) // it has a screen of its own
        pressed = updateMenu(pressed);
    console = mode == INPUT_MODE_GAMECUBE;
    genesisMode = console || mode == INPUT_MODE_XINPUT || mode == INPUT_MODE_GENERIC; // Generic is HayBox's DInput
    usb = glyph::usesUsbSticks(profile, mode);
    if (tournament)
        output = ruleset.step(profile, pressed, getMicro());
    else
        output = resolver.resolve(profile, pressed, usb ? glyph::StickList::Usb : glyph::StickList::GameCube);
    buttons = glyph::buttonsForMode(output.buttons, mode, options.switchProControllerType);
    gamepad->hasAnalogTriggers = profile.analogTriggers && glyph::sendsAnalogTriggers(mode);

    // Replacing the readings also hides noise on the unconnected pins
    gamepad->debouncedGpio &= ~allTriggerPins;
    if (!tournament) {
        for (uint8_t i = 0; i < 7; i++) {
            if (output.triggers >> i & 1)
                gamepad->debouncedGpio |= triggerPins[i];
        }
    }

    // Gamepad::read() has just centered the sticks for the current driver
    idleLeftX = gamepad->state.lx;
    idleLeftY = gamepad->state.ly;
    idleRightX = gamepad->state.rx;
    idleRightY = gamepad->state.ry;

    if (!tournament)
        writeButtons(gamepad);
}

// The sticks wait until now because upstream centers one when its hotkey has
// set the D-pad to act as that stick
void GlyphInput::process() {
    if (!tournament)
        writeSticks(Storage::getInstance().GetGamepad());
}

void GlyphInput::finish() {
    Gamepad * gamepad = Storage::getInstance().GetGamepad();
    if (tournament) {
        writeButtons(gamepad);
        // HayBox's center is slightly off upstream's, which some drivers take for a press
        gamepad->state.lx = output.leftX != 0 || genesisMode ? glyph::exactStickX(output.leftX) : idleLeftX;
        gamepad->state.ly = output.leftY != 0 || genesisMode ? glyph::exactStickY(output.leftY) : idleLeftY;
        gamepad->state.rx = output.cX != 0 || genesisMode ? glyph::exactStickX(output.cX) : idleRightX;
        gamepad->state.ry = output.cY != 0 || genesisMode ? glyph::exactStickY(output.cY) : idleRightY;
        // Upstream never sends opposite directions in these modes. The setting is the USB mode.
        if (!console && Gamepad::socdRequiresCleaning(gamepad->getOptions())) {
            for (const uint8_t pair : { GAMEPAD_MASK_UP | GAMEPAD_MASK_DOWN, GAMEPAD_MASK_LEFT | GAMEPAD_MASK_RIGHT }) {
                if ((gamepad->state.dpad & pair) == pair)
                    gamepad->state.dpad &= ~pair;
            }
        }
        return;
    }

    // A macro may still be running
    if (glyph::status.menu != glyph::Menu::Closed) {
        writeButtons(gamepad);
        gamepad->state.lx = idleLeftX;
        gamepad->state.ly = idleLeftY;
        gamepad->state.rx = idleRightX;
        gamepad->state.ry = idleRightY;
        return;
    }

    // Turbo and macros only release the button of a trigger
    if ((buttons & GAMEPAD_MASK_L2) && !gamepad->pressedL2()) gamepad->state.lt = 0;
    if ((buttons & GAMEPAD_MASK_R2) && !gamepad->pressedR2()) gamepad->state.rt = 0;
}

void GlyphInput::writeButtons(Gamepad* gamepad) {
    gamepad->state.buttons = buttons;
    gamepad->state.dpad = output.dpad;
    gamepad->state.dpadOriginal = output.dpad;
    gamepad->state.aux = output.fn ? AUX_MASK_FUNCTION : 0;
    gamepad->state.lt = gamepad->hasAnalogTriggers ? output.leftTrigger : 0;
    gamepad->state.rt = gamepad->hasAnalogTriggers ? output.rightTrigger : 0;
}

// Leaves a stick alone if we have nothing for it or upstream has moved it
void GlyphInput::writeSticks(Gamepad* gamepad) {
    using glyph::StickAxis;
    GamepadState& state = gamepad->state;
    if (state.lx == idleLeftX && state.ly == idleLeftY) {
        if (output.leftX != 0) state.lx = usb ? usbAxis(StickAxis::LeftX, output.leftX) : glyph::stickX(output.leftX);
        if (output.leftY != 0) state.ly = usb ? usbAxis(StickAxis::LeftY, output.leftY) : glyph::stickY(output.leftY);
    }
    if (state.rx == idleRightX && state.ry == idleRightY) {
        if (output.cX != 0) state.rx = usb ? usbAxis(StickAxis::RightX, output.cX) : glyph::stickX(output.cX);
        if (output.cY != 0) state.ry = usb ? usbAxis(StickAxis::RightY, output.cY) : glyph::stickY(output.cY);
    }
}

uint16_t GlyphInput::usbAxis(glyph::StickAxis axis, int32_t tilt) const {
    const InputMode mode = DriverManager::getInstance().getInputMode();
    const GamepadOptions& options = Storage::getInstance().getGamepadOptions();
    const uint8_t type = mode == INPUT_MODE_PS3 ? options.inputDeviceType : glyph::plugType(options, mode);
    return glyph::stickOutput(mode, type, axis, tilt);
}

// Upstream has one center for all axes, but a Switch 2 controller has another for each. This waits
// until the driver's turn, because upstream compares with its own center to see whether a stick is used.
void GlyphInput::centerSticks() {
    const InputMode mode = DriverManager::getInstance().getInputMode();
    if (!usb || (mode != INPUT_MODE_SWITCH_PRO && mode != INPUT_MODE_SWITCH2_PRO && mode != INPUT_MODE_XBOXORIGINAL))
        return; // the other drivers send their center
    using glyph::StickAxis;
    GamepadState& state = Storage::getInstance().GetGamepad()->state;
    const bool closed = glyph::status.menu == glyph::Menu::Closed;
    if (state.lx == idleLeftX && (output.leftX == 0 || !closed)) state.lx = usbAxis(StickAxis::LeftX, 0);
    if (state.ly == idleLeftY && (output.leftY == 0 || !closed)) state.ly = usbAxis(StickAxis::LeftY, 0);
    if (state.rx == idleRightX && (output.cX == 0 || !closed)) state.rx = usbAxis(StickAxis::RightX, 0);
    if (state.ry == idleRightY && (output.cY == 0 || !closed)) state.ry = usbAxis(StickAxis::RightY, 0);
}
