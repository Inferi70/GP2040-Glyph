#include "GlyphMenuScreen.h"

#include "GPGFX_UI_screens.h"
#include "GlyphPlayScreen.h"
#include "animationstation.h"
#include "drivermanager.h"
#include "drivers/gamecube/GameCubeDriver.h"
#include "eventmanager.h"
#include "glyph/plugs.h"
#include "glyph/profiles.h"
#include "glyph/status.h"
#include "storagemanager.h"
#include "version.h"

#include <algorithm>
#include <stddef.h>

using namespace glyph;

static constexpr uint8_t kColumns = 21, kVisibleRows = 6;

static constexpr const char* kMachines[] = {"PC", "Switch", "Switch 2", "PlayStation", "Xbox", "GameCube / Wii"};

// In the order the menu shows them
static constexpr struct { SocdAxis axis; const char* label; } kAxes[] = {
    {LeftStickHorizontal, "Stick L/R"}, {LeftStickVertical, "Stick U/D"},
    {CStickHorizontal, "C-Stick L/R"}, {CStickVertical, "C-Stick U/D"},
    {DpadHorizontal, "D-Pad L/R"}, {DpadVertical, "D-Pad U/D"},
};

static constexpr struct { SOCDAxisMode mode; const char* label; const char* name; } kSocdModes[] = {
    {SOCD_AXIS_MODE_NEUTRAL, "Neutral", "Neutral"}, {SOCD_AXIS_MODE_LAST_WIN, "Last One Wins", "Last"},
    {SOCD_AXIS_MODE_FIRST_WIN, "First One Wins", "First"}, {SOCD_AXIS_MODE_UP_PRIORITY, "Up Wins", "Up"},
    {SOCD_AXIS_MODE_OFF, "Send Both", "Both"},
};

static constexpr struct { uint8_t minutes; const char* label; } kSleepTimes[] = {
    {0, "Off"}, {1, "1 min"}, {2, "2 min"}, {5, "5 min"}, {10, "10 min"}, {15, "15 min"}, {30, "30 min"}, {60, "60 min"},
};

// Values changed with Up and Down
enum Number : uint8_t {
    ModXSide, ModXDiagonalX, ModXDiagonalY, ModYSide, ModYDiagonalX, ModYDiagonalY, LightShieldValue, MidShieldValue,
    StickNumbers, // the ones above are in StickValues
    Brightness = StickNumbers, TurboSpeed,
};
static constexpr struct { const char* label; size_t offset; Function button; } kStickNumbers[StickNumbers] = {
    {"ModX Side", offsetof(StickValues, modX) + offsetof(ModifierValues, side), Function::ModX},
    {"ModX Diagonal X", offsetof(StickValues, modX) + offsetof(ModifierValues, diagonal), Function::ModX},
    {"ModX Diagonal Y", offsetof(StickValues, modX) + offsetof(ModifierValues, diagonal) + 1, Function::ModX},
    {"ModY Side", offsetof(StickValues, modY) + offsetof(ModifierValues, side), Function::ModY},
    {"ModY Diagonal X", offsetof(StickValues, modY) + offsetof(ModifierValues, diagonal), Function::ModY},
    {"ModY Diagonal Y", offsetof(StickValues, modY) + offsetof(ModifierValues, diagonal) + 1, Function::ModY},
    {"Light Shield", offsetof(StickValues, lightShield), Function::LightShield},
    {"Mid Shield", offsetof(StickValues, midShield), Function::MidShield},
};
// Upstream's colors, and the one every Profile starts with
static constexpr struct { const char* label; uint32_t color; } kColors[] = {
    {"Animation", 0}, {"Cyan", DefaultColor}, {"White", 0xFFFFFF}, {"Red", 0xFF0000}, {"Orange", 0xFF8000},
    {"Yellow", 0xFFFF00}, {"Lime", 0x80FF00}, {"Green", 0x00FF00}, {"Seafoam", 0x00FF80}, {"Aqua", 0x00FFFF},
    {"Sky Blue", 0x0080FF}, {"Blue", 0x0000FF}, {"Purple", 0x8000FF}, {"Pink", 0xFF00FF}, {"Magenta", 0xFF0080},
};
static constexpr uint8_t kOwnColor = 0x80; // plus its place in the palette
// These work the Paint page
static constexpr uint64_t kMenuButtons = buttonMask(MB1) | buttonMask(MB2) | buttonMask(MB3) | buttonMask(MB4);

static constexpr int kTurboMin = 2, kTurboMax = 30; // as in turbo.cpp

// Filled by one core and emptied by the other
static volatile GpioAction queue[8];
static volatile uint8_t queued = 0, handled = 0;

void GlyphMenuScreen::navigate(GpioAction action) {
    if (static_cast<uint8_t>(queued - handled) == sizeof(queue) / sizeof(queue[0]))
        return;
    queue[queued % (sizeof(queue) / sizeof(queue[0]))] = action;
    queued = queued + 1;
}

static const char* onOff(bool on) { return on ? "On" : "Off"; }
static const char* star(bool chosen) { return chosen ? "*" : ""; }

static bool hasButton(const GlyphProfile& profile, Function function) {
    const auto end = profile.buttons.bytes + sizeof(profile.buttons.bytes);
    return std::find(profile.buttons.bytes, end, static_cast<uint8_t>(function)) != end;
}

static bool usesAxis(const GlyphProfile& profile, SocdAxis axis) {
    switch (axis) {
        case LeftStickHorizontal: return hasButton(profile, Function::LeftStickLeft) || hasButton(profile, Function::LeftStickRight);
        case LeftStickVertical: return hasButton(profile, Function::LeftStickUp) || hasButton(profile, Function::LeftStickDown);
        case CStickHorizontal: return hasButton(profile, Function::CStickLeft) || hasButton(profile, Function::CStickRight);
        case CStickVertical: return hasButton(profile, Function::CStickUp) || hasButton(profile, Function::CStickDown);
        default: return true; // the C buttons and Smash64's stick can move the D-pad too
    }
}

static bool worksWith(const GlyphProfile& profile, const Plug& plug) {
    const Game game = static_cast<Game>(profile.game);
    if (plug.mode == INPUT_MODE_GAMECUBE)
        return game == Game::Melee || game == Game::ProjectM || game == Game::Ultimate;
    // These controllers have no stick
    if (plug.mode == INPUT_MODE_SWITCH_PRO && (plug.type == SWITCH_PRO_CONTROLLER_TYPE_SNES ||
            plug.type == SWITCH_PRO_CONTROLLER_TYPE_NES || plug.type == SWITCH_PRO_CONTROLLER_TYPE_GENESIS))
        return game == Game::Smash64 || game == Game::Fgc;
    return true;
}

// "Switch: N64", or only the machine if there is one way to use it
static std::string plugTitle(const Plug& plug) {
    const std::string machine = kMachines[static_cast<uint8_t>(plug.machine)];
    return machine == plug.label ? machine : machine + ": " + plug.label;
}

static InputMode currentMode() { return DriverManager::getInstance().getInputMode(); }

static const Plug* currentPlug() {
    return findPlug(currentMode(), plugType(Storage::getInstance().getGamepadOptions(), currentMode()));
}

static GlyphOptions& glyphOptions() { return Storage::getInstance().getConfig().glyphOptions; }

GlyphProfile& GlyphMenuScreen::profile() { return glyphOptions().profiles[glyphOptions().activeProfile]; }

void GlyphMenuScreen::init() {
    handled = queued;
    status.menu = Menu::Open;
    open(Page::Main, 0, "Glyph");
}

void GlyphMenuScreen::shutdown() {
    if (top().page == Page::Number) // the screen went to sleep
        save();
    else if (top().page == Page::Paint || top().page == Page::PaletteFull)
        savePaint();
    status.menu = Menu::Closing;
}

int8_t GlyphMenuScreen::update() {
    while (handled != queued && !leaving) {
        const GpioAction action = queue[handled % (sizeof(queue) / sizeof(queue[0]))];
        handled = handled + 1;
        act(action);
    }
    const uint64_t presses = status.presses;
    if (top().page == Page::Paint)
        paint((presses ^ previousPresses) & ~kMenuButtons);
    previousPresses = presses;
    return leaving ? DisplayMode::BUTTONS : -1;
}

void GlyphMenuScreen::open(Page page, uint8_t subject, const char* title) {
    frames[depth++] = {page, subject, 0, title};
    if (page == Page::Number)
        previousNumber = numberValue(subject);
    if (page == Page::Paint) {
        for (uint8_t button = 0; button < ButtonCount; button++)
            previousColors[button] = buttonColor(profile(), button);
    }
    buildRows();
    for (uint8_t row = 0; row < rowCount; row++) { // start on the current choice
        if (rows[row].value == "*")
            top().cursor = row;
    }
}

void GlyphMenuScreen::back() {
    if (depth == 1)
        leaving = true;
    else
        depth--;
}

void GlyphMenuScreen::act(GpioAction action) {
    const bool up = action == GpioAction::MENU_NAVIGATION_UP, down = action == GpioAction::MENU_NAVIGATION_DOWN;
    const Page page = top().page;

    if (page == Page::Resetting)
        return;
    if (page == Page::Number) {
        const uint8_t which = top().subject;
        const int now = numberValue(which);
        if (up || down) {
            changeNumber(which, now + (up ? 1 : -1));
        } else if (action == GpioAction::MENU_NAVIGATION_BACK) {
            changeNumber(which, previousNumber);
            back();
        } else if (action == GpioAction::MENU_NAVIGATION_SELECT) {
            if (now != previousNumber)
                save();
            back();
        }
        return;
    }
    if (action == GpioAction::MENU_NAVIGATION_BACK) {
        if (page == Page::Paint)
            savePaint();
        back();
    } else if (!isList()) {
        if (action == GpioAction::MENU_NAVIGATION_SELECT)
            confirm();
    } else {
        buildRows();
        uint8_t& cursor = top().cursor;
        if (up)
            cursor = cursor == 0 ? rowCount - 1 : cursor - 1;
        else if (down)
            cursor = cursor + 1 >= rowCount ? 0 : cursor + 1;
        else if (action == GpioAction::MENU_NAVIGATION_SELECT)
            choose(rows[cursor]);
    }
}

void GlyphMenuScreen::addRow(const char* label, const std::string& value, Page opens, uint8_t id) {
    rows[rowCount++] = {label, value, opens, id};
}

void GlyphMenuScreen::buildRows() {
    GlyphProfile& current = profile();
    const DisplayOptions& display = Storage::getInstance().getDisplayOptions();
    const AddonOptions& addons = Storage::getInstance().getAddonOptions();
    const uint8_t subject = top().subject;
    const Plug* plug = currentPlug();
    // What the Ruleset controls stays visible, with the way to change it
    const auto addRuled = [&](const char* label, const std::string& value, Page page) {
        if (current.tournament)
            addRow(label, value, Page::SetByTournament, static_cast<uint8_t>(page));
        else
            addRow(label, value, page);
    };

    rowCount = 0;
    switch (top().page) {
        case Page::Main:
            addRow("Profile", current.name, Page::Profiles);
            addRow("Plug Into", plugName(currentMode(), plugType(Storage::getInstance().getGamepadOptions(), currentMode())),
                Page::PlugInto);
            if (hasRuleset(current))
                addRow("Tournament", onOff(current.tournament), Page::None);
            addRow("Edit Profile", "", Page::EditProfile);
            addRow("Controller", "", Page::Controller);
            addRow("Tools", "", Page::Tools);
            break;
        case Page::Profiles:
            for (uint8_t i = 0; i < glyphOptions().profiles_count; i++)
                addRow(glyphOptions().profiles[i].name, star(i == glyphOptions().activeProfile), Page::None, i);
            break;
        case Page::PlugInto:
            for (uint8_t machine = 0; machine < sizeof(kMachines) / sizeof(kMachines[0]); machine++) {
                uint8_t count = 0, first = 0;
                for (uint8_t i = 0; i < sizeof(kPlugs) / sizeof(kPlugs[0]); i++) {
                    if (static_cast<uint8_t>(kPlugs[i].machine) == machine && worksWith(current, kPlugs[i]) && count++ == 0)
                        first = i;
                }
                const char* chosen = star(plug != nullptr && static_cast<uint8_t>(plug->machine) == machine);
                if (count == 1)
                    addRow(kMachines[machine], chosen, Page::None, first);
                else if (count > 1)
                    addRow(kMachines[machine], chosen, Page::PlugType, machine);
            }
            break;
        case Page::PlugType:
            for (uint8_t i = 0; i < sizeof(kPlugs) / sizeof(kPlugs[0]); i++) {
                if (static_cast<uint8_t>(kPlugs[i].machine) == subject && worksWith(current, kPlugs[i]))
                    addRow(kPlugs[i].label, star(&kPlugs[i] == plug), Page::None, i);
            }
            break;
        case Page::EditProfile:
            addRuled("Opposite Dirs", "", Page::OppositeDirs);
            if (hasButton(current, Function::ModX) || hasButton(current, Function::ModY))
                addRuled("Stick Values", "", Page::StickValues);
            if (hasButton(current, Function::LightShield) || hasButton(current, Function::MidShield))
                addRuled("Shields", "", Page::Shields);
            if (current.game == static_cast<uint8_t>(Game::Melee))
                addRow("Wavedash", current.wavedash == static_cast<uint8_t>(Wavedash::Wider) ? "Wider" : "Legacy", Page::Wavedash);
            if (hasButton(current, Function::Turbo))
                addRuled("Turbo", "", Page::Turbo);
            addRow("Colors", "", Page::Colors);
            addRow("Reset Profile", "", Page::ResetProfile);
            break;
        case Page::OppositeDirs:
            for (const auto& entry : kAxes) {
                if (!usesAxis(current, entry.axis))
                    continue;
                for (const auto& mode : kSocdModes) {
                    if (current.socd.bytes[entry.axis] == mode.mode)
                        addRow(entry.label, mode.name, Page::OppositeDirsMode, entry.axis);
                }
            }
            break;
        case Page::OppositeDirsMode:
            for (const auto& mode : kSocdModes) {
                const bool dpad = subject == DpadHorizontal || subject == DpadVertical, vertical = subject % 2 == 0;
                if ((mode.mode != SOCD_AXIS_MODE_UP_PRIORITY || vertical) && (mode.mode != SOCD_AXIS_MODE_OFF || dpad))
                    addRow(mode.label, star(current.socd.bytes[subject] == mode.mode), Page::None, mode.mode);
            }
            break;
        case Page::StickValues:
        case Page::Shields:
            for (uint8_t i = 0; i < StickNumbers; i++) {
                if ((i >= LightShieldValue) == (top().page == Page::Shields) && hasButton(current, kStickNumbers[i].button))
                    addRow(kStickNumbers[i].label, number(i), Page::Number, i);
            }
            break;
        case Page::Wavedash:
            addRow("Legacy", star(current.wavedash == static_cast<uint8_t>(Wavedash::Legacy)), Page::None, static_cast<uint8_t>(Wavedash::Legacy));
            addRow("Wider", star(current.wavedash == static_cast<uint8_t>(Wavedash::Wider)), Page::None, static_cast<uint8_t>(Wavedash::Wider));
            break;
        case Page::Turbo:
            addRow("Turbo", onOff(addons.turboOptions.enabled), Page::ConfirmRestart, static_cast<uint8_t>(Change::Turbo));
            addRow("Speed", number(TurboSpeed), Page::Number, TurboSpeed);
            break;
        case Page::Colors:
            for (uint8_t i = 0; i < std::size(kColors); i++)
                addRow(kColors[i].label, "", Page::Paint, i);
            for (uint8_t i = 1; i < PaletteColors; i++) { // the ones made in the web config
                const uint32_t color = paletteColor(current, i);
                if (std::none_of(std::begin(kColors), std::end(kColors), [&](const auto& entry) { return entry.color == color; })) {
                    char value[8];
                    snprintf(value, sizeof(value), "#%06X", static_cast<unsigned>(color));
                    addRow("Own Color", value, Page::Paint, kOwnColor + i);
                }
            }
            break;
        case Page::ResetProfile:
        case Page::ResetEverything:
            addRow("Cancel", "", Page::None, 0);
            addRow("Reset", "", Page::None, 1);
            break;
        case Page::Controller: {
            const auto time = std::find_if(std::begin(kSleepTimes), std::end(kSleepTimes),
                [&](const auto& entry) { return entry.minutes * 60000 == display.displaySaverTimeout; });
            addRow("Brightness", number(Brightness), Page::Number, Brightness);
            addRow("Screen Sleep", time != std::end(kSleepTimes) ? std::string(time->label) :
                std::to_string(display.displaySaverTimeout / 1000) + " s", Page::ScreenSleep);
            addRow("Button Viewer", onOff(glyphOptions().buttonViewer), Page::None);
            addRow("USB Port", onOff(Storage::getInstance().getPeripheralOptions().blockUSB0.enabled), Page::ConfirmRestart,
                static_cast<uint8_t>(Change::UsbPort));
            const Macro* macros = addons.macroOptions.macroList;
            const bool any = std::any_of(macros, macros + addons.macroOptions.macroList_count,
                [](const Macro& macro) { return macro.macroInputs_count > 0; });
            addRuled("Macros", "", any ? Page::Macros : Page::NoMacros);
            break;
        }
        case Page::ScreenSleep:
            for (const auto& entry : kSleepTimes)
                addRow(entry.label, star(entry.minutes * 60000 == display.displaySaverTimeout), Page::None, entry.minutes);
            break;
        case Page::Macros: {
            static constexpr const char* names[] = {"Macro 1", "Macro 2", "Macro 3", "Macro 4", "Macro 5", "Macro 6"};
            for (uint8_t i = 0; i < addons.macroOptions.macroList_count; i++) {
                const Macro& macro = addons.macroOptions.macroList[i];
                if (macro.macroInputs_count > 0)
                    addRow(macro.macroLabel[0] != '\0' ? macro.macroLabel : names[i], onOff(macro.enabled), Page::None, i);
            }
            break;
        }
        case Page::Tools:
            addRow("Web Config", "", Page::ConfirmRestart, static_cast<uint8_t>(Change::WebConfig));
            addRow("Update Firmware", "", Page::ConfirmRestart, static_cast<uint8_t>(Change::UpdateFirmware));
            addRow("Test Buttons", "", Page::TestButtons);
            addRow("Reset Everything", "", Page::ResetEverything);
            addRow("About", "", Page::About);
            break;
        default:
            break;
    }
}

// OK on a row
void GlyphMenuScreen::choose(const Row& row) {
    if (row.opens != Page::None) {
        open(row.opens, row.id, row.label);
        return;
    }

    GlyphProfile& current = profile();
    const uint8_t id = row.id;
    switch (top().page) {
        case Page::Main: // Tournament
            if (!current.tournament && !buttonsFollowRuleset(current)) {
                open(Page::SharedButton, 0, row.label);
                return;
            }
            current.tournament = !current.tournament;
            save();
            break;
        case Page::Profiles:
            chooseProfile(id);
            break;
        case Page::PlugInto:
        case Page::PlugType:
            choosePlug(id);
            break;
        case Page::OppositeDirsMode:
            current.socd.bytes[top().subject] = id;
            save();
            back();
            break;
        case Page::Wavedash:
            current.wavedash = id;
            save();
            back();
            break;
        case Page::ResetProfile:
            if (id == 1) {
                resetProfile(glyphOptions(), glyphOptions().activeProfile);
                save();
            }
            back();
            break;
        case Page::Controller:
            glyphOptions().buttonViewer = !glyphOptions().buttonViewer;
            save();
            break;
        case Page::ScreenSleep:
            Storage::getInstance().getDisplayOptions().displaySaverTimeout = id * 60000;
            save();
            back();
            break;
        case Page::Macros: {
            Macro& macro = Storage::getInstance().getAddonOptions().macroOptions.macroList[id];
            macro.enabled = !macro.enabled;
            save();
            break;
        }
        case Page::ResetEverything:
            if (id == 0) {
                back();
                break;
            }
            open(Page::Resetting, 0, top().title);
            Storage::getInstance().ResetSettings(); // restarts in two seconds
            break;
        default:
            break;
    }
}

// MB4 on a page without a list
void GlyphMenuScreen::confirm() {
    const uint8_t subject = top().subject;
    const char* title = top().title;
    AddonOptions& addons = Storage::getInstance().getAddonOptions();
    switch (top().page) {
        case Page::SetByTournament:
            profile().tournament = false;
            save();
            back();
            open(static_cast<Page>(subject), 0, title);
            break;
        case Page::Paint:
            paintAll();
            break;
        case Page::OfferPlug:
            usePlug(subject);
            break;
        case Page::ConfirmRestart:
            switch (static_cast<Change>(subject)) {
                case Change::Turbo:
                    addons.turboOptions.enabled = !addons.turboOptions.enabled;
                    save();
                    restart(System::BootMode::GAMEPAD);
                    break;
                case Change::UsbPort: {
                    bool& enabled = Storage::getInstance().getPeripheralOptions().blockUSB0.enabled;
                    enabled = !enabled;
                    save();
                    restart(System::BootMode::GAMEPAD);
                    break;
                }
                case Change::WebConfig:
                    restart(System::BootMode::WEBCONFIG);
                    break;
                case Change::UpdateFirmware:
                    restart(System::BootMode::USB);
                    break;
                default:
                    usePlug(subject - static_cast<uint8_t>(Change::Plug));
                    break;
            }
            break;
        default:
            break;
    }
}

uint32_t GlyphMenuScreen::paintColor() {
    const uint8_t subject = top().subject;
    return subject >= kOwnColor ? paletteColor(profile(), subject - kOwnColor) : kColors[subject].color;
}

// Gives these buttons the color, or takes it away from those that have it
void GlyphMenuScreen::paint(uint64_t buttons) {
    const uint32_t color = paintColor();
    for (uint8_t button = 0; button < ButtonCount; button++) {
        if (!hasLight(button) || !(buttons >> button & 1))
            continue;
        const uint32_t before = previousColors[button] != color ? previousColors[button] : 0;
        if (!setButtonColor(profile(), button, buttonColor(profile(), button) != color ? color : before)) {
            open(Page::PaletteFull, 0, top().title);
            return;
        }
    }
}

void GlyphMenuScreen::paintAll() {
    uint64_t others = 0; // the buttons with another color
    for (uint8_t button = 0; button < ButtonCount; button++) {
        if (hasLight(button) && buttonColor(profile(), button) != paintColor())
            others |= buttonMask(static_cast<Button>(button));
    }
    paint(others != 0 ? others : ~uint64_t{0});
}

void GlyphMenuScreen::savePaint() {
    for (uint8_t button = 0; button < ButtonCount; button++) {
        if (buttonColor(profile(), button) != previousColors[button]) {
            save();
            return;
        }
    }
}

void GlyphMenuScreen::chooseProfile(uint8_t index) {
    GlyphOptions& options = glyphOptions();
    if (index == options.activeProfile) {
        home();
        return;
    }

    const GamepadOptions& gamepadOptions = Storage::getInstance().getGamepadOptions();
    const uint8_t type = plugType(gamepadOptions, gamepadOptions.inputMode);
    // A console is found by itself, so there is nothing to remember or to offer
    const bool usb = currentMode() != INPUT_MODE_GAMECUBE;
    if (usb) {
        profile().lastInputMode = gamepadOptions.inputMode;
        profile().lastInputType = type;
    }
    options.activeProfile = index;
    save();
    home();

    const Plug* last = findPlug(profile().lastInputMode, profile().lastInputType);
    if (usb && last != nullptr && (last->mode != gamepadOptions.inputMode || last->type != type))
        open(Page::OfferPlug, last - kPlugs, profile().name);
}

void GlyphMenuScreen::choosePlug(uint8_t index) {
    if (&kPlugs[index] == currentPlug())
        home();
    else
        open(Page::ConfirmRestart, static_cast<uint8_t>(Change::Plug) + index, "Plug Into");
}

void GlyphMenuScreen::usePlug(uint8_t index) {
    const Plug& plug = kPlugs[index];
    if (plug.mode == INPUT_MODE_GAMECUBE) { // for this session only, never saved
        GameCubeDriver::useAfterRestart();
        EventManager::getInstance().triggerEvent(new GPRestartEvent(System::BootMode::GAMEPAD));
        return;
    }

    GamepadOptions& options = Storage::getInstance().getGamepadOptions();
    options.inputMode = plug.mode;
    if (plug.mode == INPUT_MODE_SWITCH_PRO)
        options.switchProControllerType = static_cast<SwitchProControllerType>(plug.type);
    else if (plug.mode == INPUT_MODE_SWITCH2_PRO)
        options.switch2ProIdentity = static_cast<Switch2ProIdentity>(plug.type);
    if (inputModeAttributes(plug.mode)->usbHost == INPUT_MODE_USB_HOST_REQUIRED)
        Storage::getInstance().getPeripheralOptions().blockUSB0.enabled = true;
    save();
    EventManager::getInstance().triggerEvent(new GPRestartEvent(System::BootMode::GAMEPAD));
}

void GlyphMenuScreen::save() {
    EventManager::getInstance().triggerEvent(new GPStorageSaveEvent(true));
}

// For a change that needs a restart but not another plug, so a GameCube session goes on
void GlyphMenuScreen::restart(System::BootMode mode) {
    if (mode == System::BootMode::GAMEPAD && currentMode() == INPUT_MODE_GAMECUBE)
        GameCubeDriver::useAfterRestart();
    EventManager::getInstance().triggerEvent(new GPRestartEvent(mode));
}

int GlyphMenuScreen::numberValue(uint8_t which) {
    if (which < StickNumbers)
        return profile().sticks.bytes[kStickNumbers[which].offset];
    return which == Brightness ? Storage::getInstance().getAnimationOptions().brightness :
        Storage::getInstance().getAddonOptions().turboOptions.shotCount;
}

std::string GlyphMenuScreen::number(uint8_t which) {
    const int value = numberValue(which);
    if (which == Brightness)
        return std::to_string(value * 100 / AnimationStation::getInstance().getBrightnessSteps()) + "%";
    return std::to_string(value) + (which == TurboSpeed ? "/s" : "");
}

void GlyphMenuScreen::changeNumber(uint8_t which, int value) {
    if (which < StickNumbers) {
        profile().sticks.bytes[kStickNumbers[which].offset] = std::clamp(value, 1, 127);
    } else if (which == Brightness) {
        AnimationStation& leds = AnimationStation::getInstance();
        const uint8_t steps = std::clamp<int>(value, 0, leds.getBrightnessSteps());
        Storage::getInstance().getAnimationOptions().brightness = steps;
        leds.SetBrightnessStepValue(steps);
    } else {
        Storage::getInstance().getAddonOptions().turboOptions.shotCount = std::clamp(value, kTurboMin, kTurboMax);
    }
}

void GlyphMenuScreen::drawScreen() {
    const Frame& frame = top();
    const std::string title = GlyphPlayScreen::upperCase(frame.page == Page::EditProfile ?
        "Edit: " + std::string(profile().name) : std::string(frame.title)).substr(0, kColumns);
    getRenderer()->drawText((kColumns - title.size()) / 2, 0, title);

    const char* const restarts = "Glyph will restart.";
    switch (frame.page) {
        case Page::Number:
            getRenderer()->drawText(kColumns / 2 - 1, 3, number(frame.subject));
            getRenderer()->drawText(0, 7, "Undo  Up  Down     OK");
            break;
        case Page::Paint: {
            uint8_t count = 0;
            for (uint8_t button = 0; button < ButtonCount; button++)
                count += hasLight(button) && buttonColor(profile(), button) == paintColor();
            getRenderer()->drawText(2, 2, "Press a button to");
            getRenderer()->drawText(2, 3, "color it. Press it");
            getRenderer()->drawText(2, 4, "again to undo.");
            getRenderer()->drawText(2, 6, std::to_string(count) + (count == 1 ? " button" : " buttons"));
            getRenderer()->drawText(0, 7, "Done");
            getRenderer()->drawText(kColumns - 3, 7, "All");
            break;
        }
        case Page::PaletteFull:
            drawNotice("15 colors in use.", "Clear one first.", "", "Back", "");
            break;
        case Page::SetByTournament: {
            const Page page = static_cast<Page>(frame.subject);
            drawNotice(page == Page::OppositeDirs ? "Neutral" : page == Page::StickValues || page == Page::Shields ?
                "Genesis values" : "Off", "Set by Tournament", "", "Back", "Turn it off");
            break;
        }
        case Page::SharedButton:
            drawNotice("Two buttons do the", "same. Change one in", "Web Config.", "Back", "");
            break;
        case Page::ConfirmRestart: {
            const PeripheralOptions& peripherals = Storage::getInstance().getPeripheralOptions();
            std::string what;
            switch (static_cast<Change>(frame.subject)) {
                case Change::Turbo:
                    what = std::string("Turn it ") + (Storage::getInstance().getAddonOptions().turboOptions.enabled ? "off" : "on");
                    break;
                case Change::UsbPort:
                    what = std::string("Turn it ") + (peripherals.blockUSB0.enabled ? "off" : "on");
                    break;
                case Change::WebConfig: what = "Plug into a PC"; break;
                case Change::UpdateFirmware: what = "Plug into a PC"; break;
                default: what = plugTitle(kPlugs[frame.subject - static_cast<uint8_t>(Change::Plug)]); break;
            }
            const bool console = frame.subject >= static_cast<uint8_t>(Change::Plug) &&
                kPlugs[frame.subject - static_cast<uint8_t>(Change::Plug)].mode == INPUT_MODE_GAMECUBE;
            drawNotice(what, console ? "Until you unplug it" : "", restarts, "Cancel", "Restart");
            break;
        }
        case Page::OfferPlug:
            drawNotice("Also change to", plugTitle(kPlugs[frame.subject]) + "?", restarts, "Stay", "Restart");
            break;
        case Page::NoMacros:
            drawNotice("There are none yet.", "Make them in", "Web Config.", "Back", "");
            break;
        case Page::TestButtons: {
            const uint64_t pressed = status.pressed;
            GlyphPlayScreen::drawButtons(getRenderer(), ~uint64_t{0}, pressed);
            std::string menuButtons;
            for (uint8_t button = MB1; button <= MB7; button++) {
                if (pressed & buttonMask(static_cast<Button>(button)))
                    menuButtons += " MB" + std::to_string(button - MB1 + 1);
            }
            menuButtons = menuButtons.substr(0, kColumns - 4);
            getRenderer()->drawText(0, 7, "Back");
            getRenderer()->drawText(kColumns - menuButtons.size(), 7, menuButtons);
            break;
        }
        case Page::About:
            drawNotice(BOARD_CONFIG_LABEL, "GP2040-CE " GP2040VERSIONID, "Build " GP2040BUILD, "Back", "");
            break;
        case Page::Resetting:
            drawNotice("Please wait", "", restarts, "", "");
            break;
        default:
            drawList();
            break;
    }
}

void GlyphMenuScreen::drawList() {
    buildRows(); // a hotkey or a restart elsewhere may have changed something
    const uint8_t cursor = std::min<uint8_t>(top().cursor, rowCount - 1);
    // Scrolls a page at a time
    const uint8_t first = cursor / kVisibleRows * kVisibleRows;
    for (uint8_t line = 0; line < kVisibleRows && first + line < rowCount; line++) {
        const Row& row = rows[first + line];
        const std::string label = std::string(row.label).substr(0, kColumns - 2);
        const size_t room = kColumns - 2 - label.size();
        const std::string value = row.value.substr(0, room > 0 ? room - 1 : 0);
        if (first + line == cursor)
            getRenderer()->drawText(0, line + 1, ">");
        getRenderer()->drawText(2, line + 1, label);
        getRenderer()->drawText(kColumns - value.size(), line + 1, value);
    }
    if (rowCount > kVisibleRows) { // where in the list this is
        const uint8_t top = 8 + 48 * first / rowCount;
        const uint8_t bottom = 8 + 48 * std::min<uint8_t>(first + kVisibleRows, rowCount) / rowCount - 1;
        getRenderer()->drawLine(127, top, 127, bottom, 1, 0);
    }
    getRenderer()->drawText(0, 7, "Back  Up  Down     OK");
}

void GlyphMenuScreen::drawNotice(const std::string& first, const std::string& second, const std::string& third,
        const char* left, const char* right) {
    getRenderer()->drawText(2, 2, first);
    getRenderer()->drawText(2, 3, second);
    getRenderer()->drawText(2, right[0] == '\0' ? 4 : 5, third);
    getRenderer()->drawText(0, 7, left);
    getRenderer()->drawText(kColumns - strlen(right), 7, right);
}
