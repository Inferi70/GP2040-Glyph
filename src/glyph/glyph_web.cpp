#include "glyph/glyph_web.h"

#include "base64.h"
#include "glyph/controllers.h"
#include "glyph/profiles.h"
#include "glyph/stick_output.h"

#include <ArduinoJson.h>

#include <algorithm>
#include <iterator>
#include <memory>
#include <string.h>

namespace glyph
{
namespace
{

constexpr size_t kProfileFields = 15;

template <typename Field>
std::string encode(const Field& field)
{
    return Base64::Encode(reinterpret_cast<const char*>(field.bytes), sizeof(field.bytes));
}

// With Tournament on these are not used, but kept for when it is turned off
const char* brokenValues(const GlyphProfile& profile)
{
    const GlyphProfile genesis = builtInProfile(firstBuiltIn(static_cast<uint8_t>(Game::Melee)));
    if (memcmp(profile.socd.bytes, genesis.socd.bytes, sizeof(genesis.socd.bytes)) != 0)
        return "ruleSocd";
    for (const bool shields : {false, true}) {
        for (size_t i = 0; i < sizeof(genesis.sticks.bytes); i++) {
            if (isShield(i) == shields && profile.sticks.bytes[i] != genesis.sticks.bytes[i])
                return shields ? "ruleShields" : "ruleSticks";
        }
    }
    if (memcmp(profile.usbSticks.bytes, genesis.usbSticks.bytes, sizeof(genesis.usbSticks.bytes)) != 0)
        return "ruleSticks";
    return nullptr;
}

std::string profileToJson(const GlyphProfile& profile)
{
    DynamicJsonDocument doc(JSON_OBJECT_SIZE(kProfileFields) + 640); // the text of the byte fields and the name
    doc["name"] = profile.name;
    doc["game"] = profile.game;
    doc["tournament"] = profile.tournament;
    doc["keepsOwnValues"] = profile.tournament && brokenValues(profile) != nullptr;
    doc["lastInputMode"] = static_cast<uint8_t>(profile.lastInputMode);
    doc["lastInputType"] = profile.lastInputType;
    doc["analogTriggers"] = profile.analogTriggers;
    doc["wavedash"] = profile.wavedash;
    doc["rivals2Sticks"] = profile.rivals2Sticks;
    doc["buttons"] = encode(profile.buttons);
    doc["socd"] = encode(profile.socd);
    doc["sticks"] = encode(profile.sticks);
    doc["usbSticks"] = encode(profile.usbSticks);
    doc["palette"] = encode(profile.palette);
    doc["buttonColors"] = encode(profile.buttonColors);
    std::string json;
    serializeJson(doc, json);
    return json;
}

// The functions below leave a value alone if the JSON does not have it, and
// return false if it has a wrong one

bool read(JsonObjectConst json, const char* key, bool& value)
{
    if (!json.containsKey(key))
        return true;
    if (!json[key].is<bool>())
        return false;
    value = json[key];
    return true;
}

template <typename Number>
bool read(JsonObjectConst json, const char* key, uint32_t end, Number& value)
{
    if (!json.containsKey(key))
        return true;
    if (!json[key].is<uint32_t>() || json[key].as<uint32_t>() >= end)
        return false;
    value = json[key].as<uint32_t>();
    return true;
}

template <typename Field>
bool read(JsonObjectConst json, const char* key, Field& field)
{
    if (!json.containsKey(key))
        return true;
    const char* text = json[key];
    std::string bytes;
    if (text == nullptr || !Base64::Decode(text, strlen(text), bytes) || bytes.size() != sizeof(field.bytes))
        return false;
    memcpy(field.bytes, bytes.data(), sizeof(field.bytes));
    return true;
}

bool readName(JsonObjectConst json, GlyphProfile& profile)
{
    if (!json.containsKey("name"))
        return true;
    const char* name = json["name"];
    const size_t length = name != nullptr ? strlen(name) : 0;
    if (length >= sizeof(profile.name) || !std::all_of(name, name + length, [](char c) { return c >= ' ' && c <= '~'; }) ||
            std::all_of(name, name + length, [](char c) { return c == ' '; }))
        return false;
    strncpy(profile.name, name, sizeof(profile.name)); // also clears what is left of a longer name
    return true;
}

bool socdIsRight(const GlyphProfile& profile)
{
    for (uint8_t axis = 0; axis < SocdAxisCount; axis++) {
        const uint8_t mode = profile.socd.bytes[axis];
        const bool vertical = axis % 2 == 0, dpad = axis == DpadVertical || axis == DpadHorizontal;
        if (mode > SOCD_AXIS_MODE_UP_PRIORITY || (mode == SOCD_AXIS_MODE_UP_PRIORITY && !vertical) || (mode == SOCD_AXIS_MODE_OFF && !dpad))
            return false;
    }
    return true;
}

// These have no less specific value to fall back on
constexpr size_t needed[] = {offsetof(StickValues, up), offsetof(StickValues, down), offsetof(StickValues, left),
    offsetof(StickValues, right), offsetof(StickValues, cStick), offsetof(StickValues, lightShield), offsetof(StickValues, midShield)};

bool sticksAreRight(const GlyphProfile& profile)
{
    const uint8_t* values = profile.sticks.bytes;
    return std::all_of(values, values + sizeof(profile.sticks.bytes), [](uint8_t value) { return value <= 127; }) &&
        std::none_of(std::begin(needed), std::end(needed), [&](size_t offset) { return values[offset] == 0; });
}

bool usbSticksAreRight(const GlyphProfile& profile)
{
    uint16_t values[sizeof(StickValues)];
    memcpy(values, profile.usbSticks.bytes, sizeof(values));
    return std::none_of(std::begin(needed), std::end(needed), [&](size_t offset) { return values[offset] == 0 && !isShield(offset); });
}

// Returns what is wrong, or nullptr
const char* readProfile(JsonObjectConst json, GlyphProfile& profile)
{
    uint8_t game = static_cast<uint8_t>(Game::Melee);
    if (json.isNull())
        return "profiles";
    if (!read(json, "game", static_cast<uint32_t>(Game::Count), game))
        return "game";
    profile = builtInProfile(firstBuiltIn(game));

    uint8_t mode = profile.lastInputMode;
    bool keepsOwnValues = false;
    if (!readName(json, profile)) return "name";
    if (!read(json, "tournament", profile.tournament)) return "tournament";
    if (!read(json, "keepsOwnValues", keepsOwnValues)) return "keepsOwnValues";
    if (!read(json, "analogTriggers", profile.analogTriggers)) return "analogTriggers";
    if (!read(json, "wavedash", static_cast<uint32_t>(Wavedash::Count), profile.wavedash)) return "wavedash";
    if (!read(json, "rivals2Sticks", static_cast<uint32_t>(Rivals2Sticks::Count), profile.rivals2Sticks)) return "rivals2Sticks";
    if (!read(json, "lastInputType", 256, profile.lastInputType)) return "lastInputType";
    if (!read(json, "lastInputMode", 256, mode) || inputModeAttributes(static_cast<InputMode>(mode)) == nullptr ||
            mode == INPUT_MODE_GAMECUBE) // found by itself, so never remembered
        return "lastInputMode";
    profile.lastInputMode = static_cast<InputMode>(mode);

    const auto& buttons = profile.buttons.bytes;
    if (!read(json, "buttons", profile.buttons) || std::any_of(std::begin(buttons), std::end(buttons),
            [](uint8_t function) { return function >= static_cast<uint8_t>(Function::Count); }))
        return "buttons";
    if (!read(json, "socd", profile.socd) || !socdIsRight(profile)) return "socd";
    if (!read(json, "sticks", profile.sticks) || !sticksAreRight(profile)) return "sticks";
    if (!json.containsKey("usbSticks")) // an older backup
        convertToUsb(profile);
    if (!read(json, "usbSticks", profile.usbSticks) || !usbSticksAreRight(profile)) return "usbSticks";
    if (!read(json, "palette", profile.palette) || paletteColor(profile, 0) != 0) return "palette";
    if (!read(json, "buttonColors", profile.buttonColors)) return "buttonColors";

    if (!profile.tournament)
        return nullptr;
    if (!hasRuleset(profile))
        return "ruleGame";
    if (!buttonsFollowRuleset(profile))
        return "ruleButtons";
    return keepsOwnValues ? nullptr : brokenValues(profile);
}

} // namespace

std::string optionsToJson(const GlyphOptions& options)
{
    // At once, as growing it would need room for two copies
    std::string json;
    json.reserve(100 + options.profiles_count * 800);
    json += "{\"activeProfile\":" + std::to_string(options.activeProfile) +
        ",\"buttonViewer\":" + (options.buttonViewer ? "true" : "false") +
        ",\"profiles\":[";
    for (pb_size_t i = 0; i < options.profiles_count; i++)
        json += (i > 0 ? "," : "") + profileToJson(options.profiles[i]);
    return json + "]}";
}

std::string builtInsToJson()
{
    std::string json = "{\"profiles\":[";
    for (uint8_t i = 0; i < BuiltInProfileCount; i++)
        json += (i > 0 ? "," : "") + profileToJson(builtInProfile(i));
    return json + "]}";
}

std::string consolesToJson()
{
    // In the order of Sticks. Controllers with the same steps share a name.
    static constexpr struct { const char* name; bool oneStick; } sticks[] = {
        {"Switch", false}, {"Switch 2", false}, {"PC / Xbox", false}, {"PlayStation / Generic USB", false},
        {"Switch 2: Joy-Con 2 (L)", true}, {"Switch 2: Joy-Con 2 (R)", true},
    };
    // A PS3 wheel is a PS3's device type, which these pages know nothing of. A GameCube is not on USB.
    const auto isListed = [](const Controller& controller) {
        return controller.sticks != Sticks::Wheel && controller.mode != INPUT_MODE_GAMECUBE && controller.mode != INPUT_MODE_CONFIG;
    };
    const auto pair = [](int first, int second) { return "[" + std::to_string(first) + "," + std::to_string(second) + "]"; };
    const auto add = [](std::string& list, const std::string& entry) { list += (list.empty() ? "" : ",") + entry; };

    std::string consoles;
    for (uint8_t i = 0; i < std::size(sticks); i++) {
        std::string left, right, users;
        for (const Controller& controller : kControllers) {
            if (static_cast<uint8_t>(controller.sticks) != i || !(controller.flags & HasStick) || !isListed(controller))
                continue;
            if (users.empty()) { // they all have the same steps
                const auto steps = [&](StickAxis x, StickAxis y) {
                    std::string sides;
                    for (const StickAxis axis : {x, y}) {
                        const StickRange range = stickRange(controller, axis);
                        for (const bool forward : {false, true})
                            add(sides, pair(stickSteps(range, forward), forward ? range.forward : range.back));
                    }
                    return sides;
                };
                left = steps(StickAxis::LeftX, StickAxis::LeftY);
                if (!sticks[i].oneStick)
                    right = steps(StickAxis::RightX, StickAxis::RightY);
            }
            add(users, pair(controller.mode, controller.type));
        }
        add(consoles, std::string("{\"name\":\"") + sticks[i].name + "\",\"left\":[" + left + "],\"right\":[" + right + "],\"for\":[" + users + "]}");
    }

    std::string controllers;
    for (const Controller& controller : kControllers) {
        if (!isListed(controller))
            continue;
        std::string moves; // B1 to A4 are the bits of upstream's masks, in the order of Function
        for (uint8_t bit = 0; bit < 16; bit++) {
            const uint32_t to = buttonsFor(controller, uint32_t{1} << bit);
            if (to != uint32_t{1} << bit)
                add(moves, pair(static_cast<uint8_t>(Function::B1) + bit, static_cast<uint8_t>(Function::B1) + __builtin_ctz(to)));
        }
        std::string entry = "{\"mode\":" + std::to_string(controller.mode) + ",\"type\":" + std::to_string(controller.type) + ",\"moves\":[" + moves + "]";
        if (controller.machine != Machine::None) {
            const std::string machine = kMachines[static_cast<uint8_t>(controller.machine)];
            std::string games;
            for (uint8_t game = 0; game < static_cast<uint8_t>(Game::Count); game++) {
                if (worksWith(controller, static_cast<Game>(game)))
                    add(games, std::to_string(game));
            }
            entry += ",\"label\":\"" + (machine == controller.label ? machine : machine + ": " + controller.label) + "\",\"games\":[" + games + "]";
        }
        add(controllers, entry + "}");
    }
    return "{\"consoles\":[" + consoles + "],\"controllers\":[" + controllers + "]}";
}

bool optionsFromJson(GlyphOptions& options, char* json, size_t length, std::string& reply)
{
    const auto refuse = [&](const char* error, int profile = -1) {
        reply = std::string("{\"success\":false,\"error\":\"") + error + "\",\"profile\":" + std::to_string(profile) + "}";
        return false;
    };

    // Text stays where it is, so this is for the structure only
    constexpr size_t maxProfiles = std::size(GlyphOptions{}.profiles);
    DynamicJsonDocument doc(JSON_OBJECT_SIZE(8) + JSON_ARRAY_SIZE(maxProfiles) + maxProfiles * JSON_OBJECT_SIZE(kProfileFields + 3));
    if (deserializeJson(doc, json, length) != DeserializationError::Ok || !doc.is<JsonObject>())
        return refuse("json");
    const JsonObjectConst root = doc.as<JsonObjectConst>();
    const JsonArrayConst profiles = root["profiles"];
    if (profiles.isNull() || profiles.size() == 0 || profiles.size() > maxProfiles)
        return refuse("profiles");

    const std::unique_ptr<GlyphOptions> next(new GlyphOptions(options));
    next->profiles_count = 0;
    for (const JsonVariantConst profile : profiles) {
        const char* error = readProfile(profile.as<JsonObjectConst>(), next->profiles[next->profiles_count]);
        if (error != nullptr)
            return refuse(error, next->profiles_count);
        next->profiles_count++;
    }
    if (!root.containsKey("activeProfile"))
        next->activeProfile = std::min<uint32_t>(next->activeProfile, next->profiles_count - 1);
    if (!read(root, "activeProfile", next->profiles_count, next->activeProfile))
        return refuse("activeProfile");
    if (!read(root, "buttonViewer", next->buttonViewer))
        return refuse("buttonViewer");

    options = *next;
    reply = "{\"success\":true}";
    return true;
}

} // namespace glyph
