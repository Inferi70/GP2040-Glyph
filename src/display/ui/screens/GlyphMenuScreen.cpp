#include "GlyphMenuScreen.h"

#include "GPGFX_UI_screens.h"
#include "GlyphPlayScreen.h"
#include "animationstation.h"
#include "drivermanager.h"
#include "drivers/gamecube/GameCubeDriver.h"
#include "display/fonts/GP_Font_Standard.h"
#include "eventmanager.h"
#include "gamepad.h"
#include "glyph/icons.h"
#include "glyph/plugs.h"
#include "glyph/profiles.h"
#include "glyph/status.h"
#include "glyph/stick_output.h"
#include "storagemanager.h"
#include "version.h"

#include <algorithm>
#include <math.h>
#include <stddef.h>

using namespace glyph;

static constexpr uint8_t kColumns = 21, kVisibleRows = 5;
static constexpr uint8_t kRowHeight = 9, kKeysY = 55; // rows start below the title

enum Icon : uint8_t {
    ProfileIcon, PlugIcon, TrophyIcon, EditIcon, ControllerIcon, ToolsIcon,
    PcIcon, SwitchIcon, Switch2Icon, PlayStationIcon, XboxIcon, GameCubeIcon, // in the order of Machine
    WebIcon, UpdateIcon, TestIcon, ResetIcon, AboutIcon, LockIcon, RestartIcon,
};
static constexpr struct { const uint8_t* large; const uint8_t* small; } kIcons[] = {
    {icons::kProfileLarge, icons::kProfileSmall}, {icons::kPlugLarge, icons::kPlugSmall},
    {icons::kTrophyLarge, icons::kTrophySmall}, {icons::kEditLarge, icons::kEditSmall},
    {icons::kControllerLarge, icons::kControllerSmall}, {icons::kToolsLarge, icons::kToolsSmall},
    {icons::kPcLarge, icons::kPcSmall}, {icons::kSwitchLarge, icons::kSwitchSmall},
    {icons::kSwitch2Large, icons::kSwitch2Small}, {icons::kPlayStationLarge, icons::kPlayStationSmall},
    {icons::kXboxLarge, icons::kXboxSmall}, {icons::kGameCubeLarge, icons::kGameCubeSmall},
    {icons::kWebLarge, icons::kWebSmall}, {icons::kUpdateLarge, icons::kUpdateSmall},
    {icons::kTestLarge, icons::kTestSmall}, {icons::kResetLarge, icons::kResetSmall},
    {icons::kAboutLarge, icons::kAboutSmall}, {icons::kLockLarge, icons::kLockSmall},
    {icons::kRestartLarge, nullptr},
};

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

// The consoles that can ask for authentication
static constexpr struct { InputMode mode; const char* label; } kAuthConsoles[] = {
    {INPUT_MODE_PS5, "PS5"}, {INPUT_MODE_PS4, "PS4"}, {INPUT_MODE_XBONE, "Xbox One/Series"}, {INPUT_MODE_XINPUT, "Xbox 360"},
};
static constexpr struct { InputModeAuthType type; const char* label; const char* name; } kAuthTypes[] = {
    {INPUT_MODE_AUTH_TYPE_USB, "USB Adapter", "USB"}, {INPUT_MODE_AUTH_TYPE_KEYS, "Key Files", "Keys"},
    {INPUT_MODE_AUTH_TYPE_NONE, "None", "None"},
};

// Values changed with MB2 and MB3
enum Number : uint8_t {
    ModXSide, ModXDiagonalX, ModXDiagonalY, ModYSide, ModYDiagonalX, ModYDiagonalY, LightShieldValue, MidShieldValue,
    StickNumbers, // the ones above are in StickValues
    Brightness = StickNumbers, TurboSpeed,
};
static constexpr const char* kNumberTitles[] = {
    "ModX Side", "ModX Diagonal X", "ModX Diagonal Y", "ModY Side", "ModY Diagonal X", "ModY Diagonal Y",
    "Light Shield", "Mid Shield", "Brightness", "Turbo Speed",
};
static constexpr struct { const char* label; size_t offset; Function button; } kStickNumbers[StickNumbers] = {
    {"ModX Side", offsetof(StickValues, modX) + offsetof(ModifierValues, side), Function::ModX},
    {"ModX Diag X", offsetof(StickValues, modX) + offsetof(ModifierValues, diagonal), Function::ModX},
    {"ModX Diag Y", offsetof(StickValues, modX) + offsetof(ModifierValues, diagonal) + 1, Function::ModX},
    {"ModY Side", offsetof(StickValues, modY) + offsetof(ModifierValues, side), Function::ModY},
    {"ModY Diag X", offsetof(StickValues, modY) + offsetof(ModifierValues, diagonal), Function::ModY},
    {"ModY Diag Y", offsetof(StickValues, modY) + offsetof(ModifierValues, diagonal) + 1, Function::ModY},
    {"Light Shield", offsetof(StickValues, lightShield), Function::LightShield},
    {"Mid Shield", offsetof(StickValues, midShield), Function::MidShield},
};
static constexpr int kFullPress = 140; // what a full L or R press sends

// Stick values for USB are shown and changed in tenths of a percent
static int tenthsOf(int tilt) { return (tilt * 1000 + FullTilt / 2) / FullTilt; }
static constexpr uint8_t kSlowRepeats = 10; // while a key is held, before it goes ten times as fast

// Upstream's colors, and the one every Profile starts with
static constexpr struct { const char* label; uint32_t color; } kColors[] = {
    {"White", 0xFFFFFF}, {"Red", 0xFF0000}, {"Orange", 0xFF8000}, {"Yellow", 0xFFFF00}, {"Lime", 0x80FF00},
    {"Green", 0x00FF00}, {"Seafoam", 0x00FF80}, {"Aqua", 0x00FFFF}, {"Sky Blue", 0x0080FF}, {"Blue", 0x0000FF},
    {"Purple", 0x8000FF}, {"Pink", 0xFF00FF}, {"Magenta", 0xFF0080}, {"Cyan", DefaultColor},
};
// The Colors page goes through the ones above, the Profile's palette and the LED animation
static constexpr uint8_t kPaletteStart = std::size(kColors), kAnimation = kPaletteStart + PaletteColors;
// These work the Colors page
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
        default: return true; // the C buttons can move the D-pad too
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

// "Switch: N64", on two lines if it is long, or only the machine if there is one way to use it
static std::vector<std::string> plugLines(const Plug& plug) {
    const std::string machine = kMachines[static_cast<uint8_t>(plug.machine)];
    if (machine == plug.label)
        return {machine};
    if (machine.size() + strlen(plug.label) < 13)
        return {machine + ": " + plug.label};
    return {machine + ":", plug.label};
}

static InputMode currentMode() { return DriverManager::getInstance().getInputMode(); }

static const Plug* currentPlug() {
    return findPlug(currentMode(), plugType(Storage::getInstance().getGamepadOptions(), currentMode()));
}

static InputModeAuthType authType(InputMode mode) {
    return Storage::getInstance().getGamepadOptions().*(inputModeAttributes(mode)->authSetting);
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
    else if (top().page == Page::Colors || top().page == Page::PaletteFull)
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
    if (top().page == Page::Colors)
        paint((presses ^ previousPresses) & ~kMenuButtons);
    previousPresses = presses;
    return leaving ? DisplayMode::BUTTONS : -1;
}

void GlyphMenuScreen::open(Page page, uint8_t subject, const char* title) {
    frames[depth++] = {page, subject, 0, 0, title};
    if (page == Page::Number)
        previousNumber = numberValue(subject);
    if (page == Page::Colors) {
        for (uint8_t button = 0; button < ButtonCount; button++)
            savedColors[button] = previousColors[button] = buttonColor(profile(), button);
    }
    buildRows();
    for (uint8_t row = 0; row < rowCount; row++) { // start on the current choice
        if (rows[row].mark == Mark::Chosen || (page == Page::ConsoleAuth && rows[row].id == currentMode()))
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

    const uint32_t now = getMillis();
    const bool repeated = action == lastAction && now - lastActionMs < 150; // a held key is faster than this
    repeats = repeated ? std::min(repeats + 1, 255) : 0;
    lastAction = action;
    lastActionMs = now;
    if (page == Page::Resetting)
        return;
    if (page == Page::Number) {
        const uint8_t which = top().subject;
        const int value = numberValue(which);
        if (up || down) {
            const int step = up ? -1 : 1;
            if (isUsbNumber(which)) {
                const int tenths = std::clamp(tenthsOf(value) + step * (repeats < kSlowRepeats ? 1 : 10), 1, 1000);
                // Back at the number it had, it is the same value again, which may lie between two tenths
                changeNumber(which, tenths == tenthsOf(previousNumber) ? previousNumber : (tenths * FullTilt + 500) / 1000);
            } else {
                changeNumber(which, value + step);
            }
        } else if (action == GpioAction::MENU_NAVIGATION_BACK) {
            changeNumber(which, previousNumber);
            back();
        } else if (action == GpioAction::MENU_NAVIGATION_SELECT) {
            if (value != previousNumber)
                save();
            back();
        }
        return;
    }
    if (action == GpioAction::MENU_NAVIGATION_BACK) {
        if (page == Page::Colors)
            savePaint();
        back();
    } else if (page == Page::Colors && (up || down)) {
        nextColor(up ? -1 : 1);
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

void GlyphMenuScreen::addRow(const char* label, const std::string& value, Mark mark, const char* word, Page opens,
        uint8_t id, uint8_t icon) {
    rows[rowCount++] = {label, value, mark, word, opens, id, icon};
}

void GlyphMenuScreen::addPage(const char* label, Page opens) {
    addRow(label, "", Mark::Opens, "Open", opens);
}

void GlyphMenuScreen::addSwitch(const char* label, bool on, Page opens, uint8_t id, uint8_t icon) {
    addRow(label, "", on ? Mark::On : Mark::Off, on ? "Turn off" : "Turn on", opens, id, icon);
}

void GlyphMenuScreen::addChoice(const char* label, bool chosen, uint8_t id) {
    addRow(label, "", chosen ? Mark::Chosen : Mark::None, chosen ? "In use" : "Use", Page::None, id);
}

void GlyphMenuScreen::buildRows() {
    GlyphProfile& current = profile();
    const DisplayOptions& display = Storage::getInstance().getDisplayOptions();
    const AddonOptions& addons = Storage::getInstance().getAddonOptions();
    const uint8_t subject = top().subject;
    const Plug* plug = currentPlug();
    // What the Ruleset controls stays visible, with the way to change it
    const auto addRuled = [&](const char* label, Page page) {
        if (current.tournament)
            addRow(label, "", Mark::Locked, "Why?", Page::SetByTournament, static_cast<uint8_t>(page));
        else
            addPage(label, page);
    };

    rowCount = 0;
    switch (top().page) {
        case Page::Main:
            addRow("Profile", current.name, Mark::None, "Change", Page::Profiles, 0, ProfileIcon);
            addRow("Plug Into", plugName(currentMode(), plugType(Storage::getInstance().getGamepadOptions(), currentMode())),
                Mark::None, "Change", Page::PlugInto, 0, PlugIcon);
            if (hasRuleset(current))
                addSwitch("Tournament", current.tournament, Page::None, 0, TrophyIcon);
            addRow("Edit Profile", current.name, Mark::None, "Open", Page::EditProfile, 0, EditIcon);
            addRow("Controller", "Lights, screen, USB", Mark::None, "Open", Page::Controller, 0, ControllerIcon);
            addRow("Tools", "Web config, test", Mark::None, "Open", Page::Tools, 0, ToolsIcon);
            break;
        case Page::Profiles:
            for (uint8_t i = 0; i < glyphOptions().profiles_count; i++)
                addChoice(glyphOptions().profiles[i].name, i == glyphOptions().activeProfile, i);
            break;
        case Page::PlugInto:
            for (uint8_t machine = 0; machine < std::size(kMachines); machine++) {
                uint8_t count = 0, first = 0;
                for (uint8_t i = 0; i < std::size(kPlugs); i++) {
                    if (static_cast<uint8_t>(kPlugs[i].machine) == machine && worksWith(current, kPlugs[i]) && count++ == 0)
                        first = i;
                }
                const bool chosen = plug != nullptr && static_cast<uint8_t>(plug->machine) == machine;
                const Mark mark = chosen ? Mark::Chosen : Mark::None;
                if (count == 1)
                    addRow(kMachines[machine], chosen ? "Now" : kPlugs[first].mode == INPUT_MODE_GAMECUBE ? "If it is not found" : "",
                        mark, chosen ? "In use" : "Use", Page::None, first, PcIcon + machine);
                else if (count > 1)
                    addRow(kMachines[machine], chosen ? "Now: " + std::string(plug->label) : std::to_string(count) + " controllers",
                        mark, "Choose", Page::PlugType, machine, PcIcon + machine);
            }
            break;
        case Page::PlugType:
            for (uint8_t i = 0; i < std::size(kPlugs); i++) {
                if (static_cast<uint8_t>(kPlugs[i].machine) == subject && worksWith(current, kPlugs[i]))
                    addChoice(kPlugs[i].label, &kPlugs[i] == plug, i);
            }
            break;
        case Page::EditProfile:
            addRuled("Opposite Dirs", Page::OppositeDirs);
            if (hasButton(current, Function::ModX) || hasButton(current, Function::ModY)) {
                if (usesOfficialSticks(current))
                    addRow("Stick Values", "", Mark::Locked, "Why?", Page::SetByOfficial);
                else
                    addRuled("Stick Values", Page::StickValues);
            }
            if (hasButton(current, Function::LightShield) || hasButton(current, Function::MidShield))
                addRuled("Shields", Page::Shields);
            if (current.game == static_cast<uint8_t>(Game::Melee)) {
                const bool wider = current.wavedash == static_cast<uint8_t>(Wavedash::Wider);
                addRow("Wavedash", wider ? "Wider" : "Legacy", Mark::None, wider ? "Use Legacy" : "Use Wider", Page::None);
            }
            if (current.game == static_cast<uint8_t>(Game::Rivals2)) {
                const bool official = usesOfficialSticks(current);
                addRow("Stick Set", official ? "Official" : "Ours", Mark::None, official ? "Use Ours" : "Use Official", Page::None);
            }
            if (hasButton(current, Function::Turbo))
                addRuled("Turbo", Page::Turbo);
            addPage("Colors", Page::Colors);
            addPage("Reset Profile", Page::ResetProfile);
            break;
        case Page::OppositeDirs:
            for (const auto& entry : kAxes) {
                if (!usesAxis(current, entry.axis))
                    continue;
                for (const auto& mode : kSocdModes) {
                    if (current.socd.bytes[entry.axis] == mode.mode)
                        addRow(entry.label, mode.name, Mark::None, "Change", Page::OppositeDirsMode, entry.axis);
                }
            }
            break;
        case Page::OppositeDirsMode:
            for (const auto& mode : kSocdModes) {
                const bool dpad = subject == DpadHorizontal || subject == DpadVertical, vertical = subject % 2 == 0;
                if ((mode.mode != SOCD_AXIS_MODE_UP_PRIORITY || vertical) && (mode.mode != SOCD_AXIS_MODE_OFF || dpad))
                    addChoice(mode.label, current.socd.bytes[subject] == mode.mode, mode.mode);
            }
            break;
        case Page::StickValues:
        case Page::Shields:
            for (uint8_t i = 0; i < StickNumbers; i++) {
                if ((i >= LightShieldValue) == (top().page == Page::Shields) && hasButton(current, kStickNumbers[i].button))
                    addRow(kStickNumbers[i].label, number(i), Mark::None, "Change", Page::Number, i);
            }
            break;
        case Page::Turbo:
            addSwitch("Turbo", addons.turboOptions.enabled, Page::ConfirmRestart, static_cast<uint8_t>(Change::Turbo));
            addRow("Speed", number(TurboSpeed), Mark::None, "Change", Page::Number, TurboSpeed);
            break;
        case Page::ResetProfile:
        case Page::ResetEverything:
            addRow("Cancel", "", Mark::None, "Cancel", Page::None, 0);
            addRow("Reset", "", Mark::None, "Reset", Page::None, 1);
            break;
        case Page::Controller: {
            const auto time = std::find_if(std::begin(kSleepTimes), std::end(kSleepTimes),
                [&](const auto& entry) { return entry.minutes * 60000 == display.displaySaverTimeout; });
            addRow("Brightness", number(Brightness), Mark::None, "Change", Page::Number, Brightness);
            addRow("Screen Sleep", time != std::end(kSleepTimes) ? std::string(time->label) :
                std::to_string(display.displaySaverTimeout / 1000) + " s", Mark::None, "Change", Page::ScreenSleep);
            addSwitch("Button Viewer", glyphOptions().buttonViewer, Page::None);
            addSwitch("USB Port", Storage::getInstance().getPeripheralOptions().blockUSB0.enabled, Page::ConfirmRestart,
                static_cast<uint8_t>(Change::UsbPort));
            if (Storage::getInstance().getPeripheralOptions().blockUSB0.enabled)
                addPage("Console Auth", Page::ConsoleAuth);
            const Macro* macros = addons.macroOptions.macroList;
            const bool any = std::any_of(macros, macros + addons.macroOptions.macroList_count,
                [](const Macro& macro) { return macro.macroInputs_count > 0; });
            addRuled("Macros", any ? Page::Macros : Page::NoMacros);
            break;
        }
        case Page::ScreenSleep:
            for (const auto& entry : kSleepTimes)
                addChoice(entry.label, entry.minutes * 60000 == display.displaySaverTimeout, entry.minutes);
            break;
        case Page::ConsoleAuth:
            for (const auto& console : kAuthConsoles) {
                if (inputModeAttributes(console.mode)->authSetting == nullptr) { // upstream has no choice here
                    addRow(console.label, "USB", Mark::None, "Why?", Page::NeedsAdapter, console.mode);
                    continue;
                }
                const auto type = std::find_if(std::begin(kAuthTypes), std::end(kAuthTypes),
                    [&](const auto& entry) { return entry.type == authType(console.mode); });
                addRow(console.label, type != std::end(kAuthTypes) ? type->name : "?", Mark::None, "Change", Page::AuthType, console.mode);
            }
            break;
        case Page::AuthType: {
            const InputMode mode = static_cast<InputMode>(subject);
            for (const auto& entry : kAuthTypes) {
                const bool chosen = authType(mode) == entry.type;
                // The files are uploaded in the web config
                if (entry.type == INPUT_MODE_AUTH_TYPE_KEYS && addons.ps4Options.signature.size == 0 && !chosen)
                    continue;
                if (inputModeAttributes(mode)->authTypes & (1u << entry.type))
                    addChoice(entry.label, chosen, entry.type);
            }
            break;
        }
        case Page::Macros: {
            static constexpr const char* names[] = {"Macro 1", "Macro 2", "Macro 3", "Macro 4", "Macro 5", "Macro 6"};
            for (uint8_t i = 0; i < addons.macroOptions.macroList_count; i++) {
                const Macro& macro = addons.macroOptions.macroList[i];
                if (macro.macroInputs_count > 0)
                    addSwitch(macro.macroLabel[0] != '\0' ? macro.macroLabel : names[i], macro.enabled, Page::None, i);
            }
            break;
        }
        case Page::Tools:
            addRow("Web Config", "Settings on a PC", Mark::None, "Open", Page::ConfirmRestart,
                static_cast<uint8_t>(Change::WebConfig), WebIcon);
            addRow("Update Firmware", "From a PC", Mark::None, "Open", Page::ConfirmRestart,
                static_cast<uint8_t>(Change::UpdateFirmware), UpdateIcon);
            addRow("Test Buttons", "", Mark::None, "Open", Page::TestButtons, 0, TestIcon);
            addRow("Reset Everything", "Back to new", Mark::None, "Open", Page::ResetEverything, 0, ResetIcon);
            addRow("About", "Firmware version", Mark::None, "Open", Page::About, 0, AboutIcon);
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
        case Page::EditProfile: // Wavedash or Stick Set
            if (current.game == static_cast<uint8_t>(Game::Rivals2))
                current.rivals2Sticks = static_cast<uint8_t>(usesOfficialSticks(current) ? Rivals2Sticks::Ours : Rivals2Sticks::Official);
            else
                current.wavedash = static_cast<uint8_t>(current.wavedash == static_cast<uint8_t>(Wavedash::Wider) ?
                    Wavedash::Legacy : Wavedash::Wider);
            save();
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
        case Page::AuthType: {
            const InputMode mode = static_cast<InputMode>(top().subject);
            if (id != authType(mode) && mode == currentMode()) {
                open(Page::ConfirmRestart, static_cast<uint8_t>(Change::Auth) + id, top().title);
                break;
            }
            if (id != authType(mode))
                setAuth(mode, id);
            back();
            break;
        }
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
        case Page::SetByOfficial:
            profile().rivals2Sticks = static_cast<uint8_t>(Rivals2Sticks::Ours);
            save();
            back();
            open(Page::StickValues, 0, title);
            break;
        case Page::Colors:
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
                    if (subject >= static_cast<uint8_t>(Change::Plug)) {
                        usePlug(subject - static_cast<uint8_t>(Change::Plug));
                        break;
                    }
                    setAuth(static_cast<InputMode>(frames[depth - 2].subject), subject - static_cast<uint8_t>(Change::Auth));
                    restart(System::BootMode::GAMEPAD);
                    break;
            }
            break;
        default:
            break;
    }
}

uint32_t GlyphMenuScreen::paintColor() {
    const uint8_t which = top().subject;
    if (which < kPaletteStart)
        return kColors[which].color;
    return which == kAnimation ? 0 : paletteColor(profile(), which - kPaletteStart);
}

// Pressing a button again now brings back the color it has at this moment
void GlyphMenuScreen::nextColor(int step) {
    uint8_t& which = top().subject;
    bool known;
    do {
        which = (which + step + kAnimation + 1) % (kAnimation + 1);
        // From the palette only the colors made in the web config
        const uint32_t color = paintColor();
        known = color == 0 || std::any_of(std::begin(kColors), std::end(kColors),
            [&](const auto& entry) { return entry.color == color; });
    } while (which >= kPaletteStart && which != kAnimation && known);
    for (uint8_t button = 0; button < ButtonCount; button++)
        previousColors[button] = buttonColor(profile(), button);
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
        if (buttonColor(profile(), button) != savedColors[button]) {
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
    if (usesUsbPort(options, plug.mode))
        Storage::getInstance().getPeripheralOptions().blockUSB0.enabled = true;
    save();
    EventManager::getInstance().triggerEvent(new GPRestartEvent(System::BootMode::GAMEPAD));
}

void GlyphMenuScreen::setAuth(InputMode mode, uint8_t type) {
    Storage::getInstance().getGamepadOptions().*(inputModeAttributes(mode)->authSetting) = static_cast<InputModeAuthType>(type);
    save();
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

// The list of stick values that is in use now
bool GlyphMenuScreen::isUsbNumber(uint8_t which) {
    return which < LightShieldValue && usesUsbSticks(profile(), currentMode());
}

int GlyphMenuScreen::numberValue(uint8_t which) {
    if (isUsbNumber(which)) {
        uint16_t value;
        memcpy(&value, profile().usbSticks.bytes + kStickNumbers[which].offset * sizeof(value), sizeof(value));
        return value;
    }
    if (which < StickNumbers)
        return profile().sticks.bytes[kStickNumbers[which].offset];
    return which == Brightness ? Storage::getInstance().getAnimationOptions().brightness :
        Storage::getInstance().getAddonOptions().turboOptions.shotCount;
}

std::string GlyphMenuScreen::number(uint8_t which) {
    const int value = numberValue(which);
    if (isUsbNumber(which)) {
        const int tenths = tenthsOf(value);
        return std::to_string(tenths / 10) + (tenths == 1000 ? "" : "." + std::to_string(tenths % 10)) + "%";
    }
    if (which == Brightness)
        return std::to_string(value * 100 / AnimationStation::getInstance().getBrightnessSteps()) + "%";
    return std::to_string(value) + (which == TurboSpeed ? "/s" : "");
}

void GlyphMenuScreen::changeNumber(uint8_t which, int value) {
    if (isUsbNumber(which)) {
        const uint16_t tilt = value;
        memcpy(profile().usbSticks.bytes + kStickNumbers[which].offset * sizeof(tilt), &tilt, sizeof(tilt));
    } else if (which < StickNumbers) {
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

// Draws where the left stick goes with this number
void GlyphMenuScreen::drawNumberPoint(int x, int y, int radius, uint8_t which) {
    const uint8_t side = which >= ModYSide ? ModYSide : ModXSide;
    const bool diagonal = which != side;
    drawStick(x, y, radius, numberValue(diagonal ? side + 1 : side), diagonal ? numberValue(side + 2) : 0,
        isUsbNumber(which) ? FullTilt : 80); // the circle: full tilt, or how far a stick goes in Melee
}

void GlyphMenuScreen::fill(int x, int y, int width, int height, bool dark) {
    for (int row = y; row < y + height; row++) {
        for (int column = x; column < x + width; column++)
            getRenderer()->drawPixel(column, row, !dark);
    }
}

void GlyphMenuScreen::fillRounded(int x, int y, int width, int height) {
    fill(x + 1, y, width - 2, height);
    fill(x, y + 1, width, height - 2);
}

void GlyphMenuScreen::outline(int x, int y, int width, int height) {
    fill(x, y, width, height);
    fill(x + 1, y + 1, width - 2, height - 2, true);
}

// Draws the set pixels only, so it also goes on something bright
void GlyphMenuScreen::picture(int x, int y, const uint8_t* bits, uint8_t width, uint8_t height, bool dark) {
    for (uint8_t row = 0; row < height; row++) {
        for (uint8_t column = 0; column < width; column++) {
            if (bits[row * ((width + 7) / 8) + column / 8] & (0x80 >> column % 8))
                getRenderer()->drawPixel(x + column, y + row, !dark);
        }
    }
}

void GlyphMenuScreen::text(int x, int y, const std::string& text, bool dark, uint8_t scale) {
    for (const char character : text) {
        const uint8_t* columns = &GP_Font_Standard[(character < ' ' || character > '~' ? '?' - ' ' : character - ' ') * 5];
        for (uint8_t pixel = 0; pixel < 5 * 8; pixel++) {
            if (columns[pixel / 8] >> pixel % 8 & 1)
                fill(x + pixel / 8 * scale, y + pixel % 8 * scale, scale, scale, dark);
        }
        x += 6 * scale;
    }
}

static int textWidth(const std::string& text, uint8_t scale = 1) { return (6 * static_cast<int>(text.size()) - 1) * scale; }

void GlyphMenuScreen::textAround(int x, int y, const std::string& text, uint8_t scale) {
    this->text(x - textWidth(text, scale) / 2, y, text, false, scale);
}

void GlyphMenuScreen::drawSwitch(int x, int y, bool on, bool dark) {
    fill(x + 1, y, 11, 7, dark);
    fill(x, y + 1, 13, 5, dark);
    if (on) {
        fill(x + 8, y + 2, 3, 3, !dark);
    } else {
        fill(x + 1, y + 1, 11, 5, !dark);
        fill(x + 2, y + 2, 3, 3, dark);
    }
}

// The bottom row: MB1 to MB4 with what they do, and in a word what MB4 does now
void GlyphMenuScreen::drawKeys(const uint8_t* first, const uint8_t* second, const uint8_t* third, const uint8_t* fourth,
        const char* word) {
    const uint8_t* const keys[] = {first, second, third, fourth};
    for (uint8_t i = 0; i < 4; i++) {
        const int x = i * 12;
        if (keys[i] == nullptr) {
            fill(x + 4, kKeysY + 4, 3, 1);
            continue;
        }
        const bool pressed = status.pressed & buttonMask(static_cast<Button>(MB1 + i));
        fillRounded(x, kKeysY, 11, 9);
        if (pressed)
            fill(x + 1, kKeysY + 1, 9, 7, true);
        picture(x + 2, kKeysY + 1, keys[i], icons::kKeySize, icons::kKeySize, !pressed);
    }
    text(50, kKeysY + 1, word);
}

void GlyphMenuScreen::drawScreen() {
    const Frame& frame = top();
    switch (frame.page) {
        case Page::Main:
        case Page::PlugInto:
        case Page::Tools:
            drawIcons();
            break;
        case Page::Number:
            drawNumber();
            break;
        case Page::Colors:
            drawColors();
            break;
        case Page::PaletteFull:
            drawNotice(LockIcon, {"15 colors", "in use. Clear", "one first."});
            break;
        case Page::SetByTournament: {
            const Page page = static_cast<Page>(frame.subject);
            drawNotice(LockIcon, {page == Page::OppositeDirs ? "Neutral" : page == Page::StickValues || page == Page::Shields ?
                "Genesis values" : "Off", "Tournament", "sets this."}, "Turn it off");
            break;
        }
        case Page::SetByOfficial:
            drawNotice(LockIcon, {"Values of the", "official", "firmware."}, "Use Ours");
            break;
        case Page::SharedButton:
            drawNotice(LockIcon, {"Two buttons", "do the same.", "Change one in", "Web Config."});
            break;
        case Page::ConfirmRestart: {
            uint8_t icon = RestartIcon;
            std::vector<std::string> lines;
            bool on = false;
            switch (static_cast<Change>(frame.subject)) {
                case Change::Turbo:
                    on = Storage::getInstance().getAddonOptions().turboOptions.enabled;
                    lines = {on ? "Turn it off." : "Turn it on."};
                    break;
                case Change::UsbPort:
                    on = Storage::getInstance().getPeripheralOptions().blockUSB0.enabled;
                    lines = {on ? "Turn it off." : "Turn it on."};
                    break;
                case Change::WebConfig:
                case Change::UpdateFirmware:
                    icon = static_cast<Change>(frame.subject) == Change::WebConfig ? WebIcon : UpdateIcon;
                    lines = {"Plug into a PC."};
                    break;
                default: {
                    if (frame.subject < static_cast<uint8_t>(Change::Plug)) { // Auth
                        for (const auto& entry : kAuthTypes) {
                            if (entry.type == frame.subject - static_cast<uint8_t>(Change::Auth))
                                lines = {entry.label};
                        }
                        break;
                    }
                    const Plug& plug = kPlugs[frame.subject - static_cast<uint8_t>(Change::Plug)];
                    icon = PcIcon + static_cast<uint8_t>(plug.machine);
                    lines = plugLines(plug);
                    if (plug.mode == INPUT_MODE_GAMECUBE) {
                        lines.insert(lines.end(), {"until you", "unplug it."});
                        drawNotice(icon, lines, "Restart");
                        return;
                    }
                    break;
                }
            }
            lines.insert(lines.end(), {"Glyph will", "restart."});
            drawNotice(icon, lines, "Restart");
            break;
        }
        case Page::OfferPlug: {
            const Plug& plug = kPlugs[frame.subject];
            std::vector<std::string> lines = plugLines(plug);
            lines.back() += "?";
            lines.insert(lines.begin(), "Also change to");
            drawNotice(PcIcon + static_cast<uint8_t>(plug.machine), lines, "Restart");
            break;
        }
        case Page::NeedsAdapter:
            drawNotice(LockIcon, {"Xbox always", "needs an", "adapter in the", "USB port."});
            break;
        case Page::NoMacros:
            drawNotice(AboutIcon, {"There are none", "yet. Make them", "in Web Config."});
            break;
        case Page::TestButtons: {
            const uint64_t pressed = status.pressed;
            GlyphPlayScreen::drawButtons(getRenderer(), ~uint64_t{0}, pressed);
            for (uint8_t i = 0; i < 7; i++) {
                const int x = 1 + i * 7;
                fill(x + 1, 0, 3, 5);
                fill(x, 1, 5, 3);
                if (!(pressed & buttonMask(static_cast<Button>(MB1 + i))))
                    fill(x + 1, 1, 3, 3, true);
            }
            outline(51, 0, 14, 6); // the screen
            drawKeys(icons::kKeyBack, nullptr, nullptr, nullptr, "Test Buttons");
            break;
        }
        case Page::About:
            drawNotice(AboutIcon, {BOARD_CONFIG_LABEL, "GP2040 " GP2040VERSIONID, GP2040BUILD});
            break;
        case Page::Resetting:
            drawNotice(ResetIcon, {"Please wait.", "Glyph will", "restart."});
            break;
        default:
            drawList();
            break;
    }
}

// The entries as pictures in a row, the chosen one large
void GlyphMenuScreen::drawIcons() {
    buildRows(); // a hotkey or a restart elsewhere may have changed something
    const uint8_t cursor = std::min<uint8_t>(top().cursor, rowCount - 1);
    const Row& row = rows[cursor];
    constexpr uint8_t large = icons::kLargeSize + 2, small = icons::kSmallSize + 1;
    const int room = 128 - large - small * (rowCount - 1), gap = room / (rowCount + 1);
    int x = gap + room % (rowCount + 1) / 2;
    for (uint8_t i = 0; i < rowCount; i++) {
        if (i == cursor) {
            outline(x, 0, large, large);
            picture(x + 1, 1, kIcons[rows[i].icon].large, icons::kLargeSize, icons::kLargeSize);
        } else {
            picture(x, 10, kIcons[rows[i].icon].small, icons::kSmallSize, icons::kSmallSize);
        }
        x += (i == cursor ? large : small) + gap;
    }
    textAround(64, 31, row.label);
    if (row.mark == Mark::On || row.mark == Mark::Off) {
        const char* const value = row.mark == Mark::On ? "On" : "Off";
        const int left = 64 - (16 + textWidth(value)) / 2;
        drawSwitch(left, 42, row.mark == Mark::On);
        text(left + 16, 42, value);
    } else {
        textAround(64, 42, row.value);
    }
    drawKeys(icons::kKeyBack, icons::kKeyLeft, icons::kKeyRight, icons::kKeyOk, row.word);
}

void GlyphMenuScreen::drawList() {
    buildRows();
    Frame& frame = top();
    const uint8_t cursor = std::min<uint8_t>(frame.cursor, rowCount - 1);
    if (cursor < frame.first)
        frame.first = cursor;
    else if (cursor >= frame.first + kVisibleRows)
        frame.first = cursor - kVisibleRows + 1;

    drawTitle();
    // The two with a picture beside them are narrower
    const bool percent = frame.page == Page::StickValues && isUsbNumber(rows[cursor].id); // these need more room
    const int listWidth = frame.page == Page::Profiles ? 63 : frame.page == Page::StickValues ? (percent ? 106 : 90) : 128;
    const int width = rowCount > kVisibleRows ? listWidth - 3 : listWidth;
    for (uint8_t line = 0; line < kVisibleRows && frame.first + line < rowCount; line++) {
        const Row& row = rows[frame.first + line];
        const bool chosen = frame.first + line == cursor;
        const int y = kRowHeight * (line + 1) + 1;
        if (chosen)
            fillRounded(0, y - 1, width, kRowHeight);

        int right = width - 2;
        switch (row.mark) {
            case Mark::On:
            case Mark::Off:
                right -= 13;
                drawSwitch(right, y, row.mark == Mark::On, chosen);
                break;
            case Mark::Locked:
                right -= icons::kSmallSize;
                picture(right, y - 1, icons::kLockSmall, icons::kSmallSize, icons::kSmallSize, chosen);
                break;
            case Mark::Chosen:
                right -= icons::kKeySize + 1;
                picture(right, y, icons::kKeyOk, icons::kKeySize, icons::kKeySize, chosen);
                break;
            case Mark::Opens:
                right -= 4;
                picture(right, y, icons::kOpens, 4, 7, chosen);
                break;
            default:
                if (!row.value.empty()) {
                    right -= textWidth(row.value);
                    text(right, y, row.value, chosen);
                }
                break;
        }

        // A label that is too long moves along while it is chosen
        const std::string label = row.label;
        const size_t columns = (right - 1) / 6;
        size_t start = 0;
        if (chosen && label.size() > columns) {
            const size_t hidden = label.size() - columns, step = (getMillis() - lastActionMs) / 250 % (hidden + 8);
            start = std::min(step < 4 ? 0 : step - 4, hidden);
        }
        text(2, y, label.substr(start, columns), chosen);
    }
    if (rowCount > kVisibleRows) { // where in the list this is
        constexpr int height = kRowHeight * kVisibleRows;
        const int from = height * frame.first / rowCount, to = height * (frame.first + kVisibleRows) / rowCount;
        fill(listWidth - 2, kRowHeight + from, 2, to - from);
    }

    if (frame.page == Page::Profiles)
        GlyphPlayScreen::drawSmallButtons(getRenderer(), 64, 14,
            GlyphPlayScreen::usedButtons(glyphOptions().profiles[rows[cursor].id]));
    else if (frame.page == Page::StickValues)
        drawNumberPoint(percent ? 117 : 109, 31, percent ? 10 : 17, rows[cursor].id);
    drawKeys(icons::kKeyBack, icons::kKeyUp, icons::kKeyDown, icons::kKeyOk, rows[cursor].word);
}

void GlyphMenuScreen::drawNumber() {
    const uint8_t which = top().subject;
    drawTitle();
    if (which < LightShieldValue) {
        const bool percent = isUsbNumber(which);
        textAround(40, percent ? 24 : 20, number(which), percent ? 2 : 3);
        drawNumberPoint(106, 30, 20, which);
    } else {
        textAround(64, 14, number(which), 3);
        outline(13, 42, 102, 8);
        const int value = numberValue(which);
        if (which == Brightness) { // a block for each step
            const int steps = AnimationStation::getInstance().getBrightnessSteps();
            for (int i = 0; i < value; i++)
                fill(15 + i * 98 / steps, 44, 98 / steps - 1, 4);
        } else {
            fill(15, 44, 98 * value / (which == TurboSpeed ? kTurboMax : kFullPress), 4);
        }
    }
    drawKeys(icons::kKeyBack, icons::kKeyMinus, icons::kKeyPlus, icons::kKeyOk, "Keep");
}

// A circle that stands for a distance of `edge`, with a dot where the stick is. Always to the upper right.
void GlyphMenuScreen::drawStick(int x, int y, int radius, int stickX, int stickY, int edge) {
    for (int angle = 0; angle < 360; angle += 3) {
        const float radians = angle * static_cast<float>(M_PI) / 180;
        getRenderer()->drawPixel(x + lroundf(radius * cosf(radians)), y + lroundf(radius * sinf(radians)), 1);
    }
    for (int i = -radius; i <= radius; i += 3) {
        getRenderer()->drawPixel(x + i, y, 1);
        getRenderer()->drawPixel(x, y + i, 1);
    }
    const int dotX = x + (std::min(stickX, edge) * radius + edge / 2) / edge;
    const int dotY = y - (std::min(stickY, edge) * radius + edge / 2) / edge;
    fill(dotX - 2, dotY - 2, 5, 5, true);
    fill(dotX - 1, dotY - 1, 3, 3);
}

// The buttons that have the color are filled
void GlyphMenuScreen::drawColors() {
    const uint32_t color = paintColor();
    const uint8_t which = top().subject;
    uint64_t having = 0;
    uint8_t count = 0, lights = 0;
    for (uint8_t button = 0; button < ButtonCount; button++) {
        lights += hasLight(button);
        if (hasLight(button) && buttonColor(profile(), button) == color) {
            having |= buttonMask(static_cast<Button>(button));
            count++;
        }
    }
    GlyphPlayScreen::drawButtons(getRenderer(), ~uint64_t{0}, having);

    char hex[8];
    snprintf(hex, sizeof(hex), "#%06X", static_cast<unsigned>(color));
    const std::string name = which < kPaletteStart ? kColors[which].label : which == kAnimation ? "Animation" : hex;
    const int left = 64 - (textWidth(name) + 1) / 2;
    text(left, 0, name);
    picture(left - 9, 0, icons::kKeyLeft, icons::kKeySize, icons::kKeySize);
    picture(left + textWidth(name) + 2, 0, icons::kKeyRight, icons::kKeySize, icons::kKeySize);

    const std::string buttons = count == 0 ? "None yet" : std::to_string(count) + " of " + std::to_string(lights);
    text(128 - textWidth(buttons), kKeysY + 1, buttons);
    drawKeys(icons::kKeyBack, icons::kKeyLeft, icons::kKeyRight, icons::kKeyOk, "All");
}

void GlyphMenuScreen::drawTitle() {
    const Frame& frame = top();
    std::string title = frame.page == Page::Number ? kNumberTitles[frame.subject] : frame.title;
    if (frame.page == Page::EditProfile)
        title = "Edit " + std::string(profile().name);
    else if (frame.page == Page::StickValues)
        title += isUsbNumber(0) ? " USB" : " GameCube";
    else if (frame.page == Page::ResetProfile)
        title = "Reset " + std::string(profile().name).substr(0, kColumns - 7) + "?";
    else if (frame.page == Page::ResetEverything)
        title += "?";
    text(0, 0, GlyphPlayScreen::upperCase(title).substr(0, kColumns));
}

// Up to four lines of 15 characters. Without a word MB4 does nothing.
void GlyphMenuScreen::drawNotice(uint8_t icon, const std::vector<std::string>& lines, const char* word) {
    drawTitle();
    outline(0, 12, icons::kLargeSize + 2, icons::kLargeSize + 2);
    picture(1, 13, kIcons[icon].large, icons::kLargeSize, icons::kLargeSize);
    int y = std::max(12, 28 - 5 * static_cast<int>(lines.size()));
    for (const std::string& line : lines) {
        text(34, y, line);
        y += 10;
    }
    if (top().page != Page::Resetting)
        drawKeys(icons::kKeyBack, nullptr, nullptr, word[0] != '\0' ? icons::kKeyOk : nullptr, word);
}
