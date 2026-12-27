#include "glyph/glyph_web.h"
#include "glyph/profiles.h"
#include "glyph/stick_output.h"

#include <ArduinoJson.h>
#include "base64.h"
#include "gamepad/GamepadState.h"
#include "pb_encode.h"

#include <stdio.h>
#include <string.h>
#include <fstream>
#include <iterator>
#include <set>
#include <string>

using namespace glyph;

static int failures = 0;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); \
            failures++; \
        } \
    } while (0)

static GlyphOptions fresh()
{
    GlyphOptions options = GlyphOptions_init_zero;
    initOptions(options);
    return options;
}

// As it is saved, because a struct also has unused bytes
static std::string saved(const GlyphOptions& options)
{
    std::string bytes(GlyphOptions_size, '\0');
    pb_ostream_t stream = pb_ostream_from_buffer(reinterpret_cast<pb_byte_t*>(bytes.data()), bytes.size());
    CHECK(pb_encode(&stream, GlyphOptions_fields, &options));
    bytes.resize(stream.bytes_written);
    return bytes;
}

static bool same(const GlyphOptions& a, const GlyphOptions& b) { return saved(a) == saved(b); }

static std::string send(GlyphOptions& options, std::string json)
{
    std::string reply;
    const bool taken = optionsFromJson(options, json.data(), json.size(), reply);
    CHECK(taken == (reply == "{\"success\":true}"));
    return reply;
}

// Sends one Profile and says what is wrong with it, or "" if it was taken over
static std::string wrong(const std::string& profile)
{
    GlyphOptions options = fresh();
    options.activeProfile = 2;
    const GlyphOptions before = options;
    const std::string reply = send(options, "{\"profiles\":[{\"game\":1},{" + profile + "}]}");
    if (reply == "{\"success\":true}")
        return "";
    CHECK(same(before, options)); // all or nothing
    CHECK(reply.find("\"profile\":1}") != std::string::npos);
    const size_t start = reply.find("\"error\":\"") + 9;
    return reply.substr(start, reply.find('"', start) - start);
}

// A byte field with some bytes changed
template <typename Field>
static std::string bytes(const char* key, Field field, std::initializer_list<std::pair<int, int>> changes)
{
    for (const auto& change : changes)
        field.bytes[change.first] = change.second;
    return std::string("\"") + key + "\":\"" + Base64::Encode(reinterpret_cast<const char*>(field.bytes), sizeof(field.bytes)) + "\"";
}

static void testRoundTrip()
{
    GlyphOptions options = fresh();
    options.profiles_count = 20;
    for (uint8_t i = 8; i < 20; i++)
        options.profiles[i] = builtInProfile(i % 8);
    GlyphProfile& last = options.profiles[19];
    strcpy(last.name, "\"Sixteen\\ long!\"");
    last.lastInputMode = INPUT_MODE_SWITCH_PRO;
    last.lastInputType = SWITCH_PRO_CONTROLLER_TYPE_N64;
    last.analogTriggers = !last.analogTriggers;
    last.wavedash = 1;
    options.profiles[4].rivals2Sticks = 1;
    setButtonColor(last, RT5, 0x0320A0);
    options.profiles[0].buttons.bytes[RF9] = static_cast<uint8_t>(Function::Macro6);
    options.activeProfile = 19;
    options.buttonViewer = false;

    const std::string json = optionsToJson(options);
    printf("20 Profiles: %d bytes of JSON\n", (int)json.size());
    CHECK(json.size() < 16384); // what the web server takes
    GlyphOptions restored = fresh();
    CHECK(send(restored, json) == "{\"success\":true}");
    CHECK(same(options, restored));
    CHECK(optionsToJson(restored) == json);

    // The built-in Profiles are the ones a new Glyph has
    GlyphOptions builtIns = fresh();
    CHECK(send(builtIns, builtInsToJson()) == "{\"success\":true}" && same(builtIns, fresh()));
}

static void testMissing()
{
    // What an older backup does not have stays as it came, or as it is
    GlyphOptions options = fresh();
    options.activeProfile = 7;
    options.buttonViewer = false;
    CHECK(send(options, "{\"profiles\":[{\"name\":\"Mine\",\"game\":2},{}],\"later\":[1,2]}") == "{\"success\":true}");
    CHECK(options.profiles_count == 2 && options.activeProfile == 1 && !options.buttonViewer);
    GlyphProfile ultimate = builtInProfile(2);
    strncpy(ultimate.name, "Mine", sizeof(ultimate.name));
    GlyphOptions expected = options;
    expected.profiles[0] = ultimate;
    expected.profiles[1] = builtInProfile(0);
    CHECK(same(options, expected));

    // A Rivals 2 Profile without it gets Ours, whatever its Wavedash
    CHECK(send(options, "{\"profiles\":[{\"game\":4,\"wavedash\":1}]}") == "{\"success\":true}");
    CHECK(options.profiles[0].wavedash == 1 && options.profiles[0].rivals2Sticks == 0);

    // An older backup has no USB values: they come from its own GameCube values, not from the built-in Profile
    GlyphProfile brawl = builtInProfile(1);
    brawl.sticks.bytes[offsetof(StickValues, modX)] = 71;
    CHECK(send(options, "{\"profiles\":[{\"game\":1," + bytes("sticks", brawl.sticks, {}) + "}]}") == "{\"success\":true}");
    UsbStickValues usb;
    memcpy(&usb, options.profiles[0].usbSticks.bytes, sizeof(usb));
    CHECK(usb.modX.side == (71 * 65535 + 63) / 127 && usb.up == 65535 && usb.modY.side == (35 * 65535 + 63) / 127);

    // Whatever was taken over survives the check at the next start
    const GlyphOptions before = options;
    initOptions(options);
    CHECK(same(before, options));
}

static void testWrongFile()
{
    for (const char* json : {"", "{", "null", "[]", "42", "\"text\"", "{\"profiles\":[{}]", "{}", "{\"profiles\":{}}", "{\"profiles\":[]}",
             "{\"profiles\":[1]}", "{\"profiles\":[null]}", "{\"profiles\":[[]]}", "{\"profiles\":[{}],\"activeProfile\":1}",
             "{\"profiles\":[{}],\"activeProfile\":-1}", "{\"profiles\":[{}],\"activeProfile\":\"0\"}", "{\"profiles\":[{}],\"buttonViewer\":1}",
             "[[[[[[[[[[[[[[[[[[[[[[", "{\"profiles\":[{\"name\":\"\\u00"}) {
        GlyphOptions options = fresh();
        options.activeProfile = 3;
        const GlyphOptions before = options;
        CHECK(send(options, json).find("\"success\":false") != std::string::npos);
        CHECK(same(before, options));
    }
    GlyphOptions options = fresh();
    std::string many = "{\"profiles\":[{}";
    for (int i = 1; i < 20; i++)
        many += ",{}";
    CHECK(send(options, many + "]}") == "{\"success\":true}" && options.profiles_count == 20);
    CHECK(send(options, many + ",{}]}") != "{\"success\":true}" && options.profiles_count == 20);

    // Any single character changed, or the end missing: taken over whole or refused, and never a value the firmware cannot use
    const std::string good = optionsToJson(fresh());
    int refused = 0;
    for (size_t i = 0; i < good.size(); i += 3) {
        for (const char c : {'\0', '"', '9', '/', '}', '\\'}) {
            std::string json = good;
            json[i] = c;
            options = fresh();
            refused += send(options, json) != "{\"success\":true}";
            const GlyphOptions before = options;
            initOptions(options);
            CHECK(same(before, options));
        }
        options = fresh();
        CHECK(send(options, good.substr(0, i)) != "{\"success\":true}");
    }
    CHECK(refused > 1000);
}

static void testWrongValues()
{
    const GlyphProfile brawl = builtInProfile(1);
    const std::string game = "\"game\":1,";
    CHECK(wrong("") == "" && wrong(game + "\"name\":\"~ !\"") == "");
    CHECK(wrong("\"game\":7") == "game" && wrong("\"game\":-1") == "game" && wrong("\"game\":\"1\"") == "game" && wrong("\"game\":null") == "game");
    CHECK(wrong("\"name\":\"\"") == "name" && wrong("\"name\":\"  \"") == "name" && wrong("\"name\":5") == "name");
    CHECK(wrong("\"name\":\"1234567890123456\"") == "" && wrong("\"name\":\"12345678901234567\"") == "name");
    CHECK(wrong("\"name\":\"\xC3\xA9\"") == "name" && wrong("\"name\":\"a\\nb\"") == "name");
    CHECK(wrong("\"tournament\":1") == "tournament" && wrong("\"analogTriggers\":\"true\"") == "analogTriggers");
    CHECK(wrong("\"wavedash\":1") == "" && wrong("\"wavedash\":2") == "wavedash" && wrong("\"wavedash\":0.5") == "wavedash");
    const std::string rivals2 = "\"game\":4,\"rivals2Sticks\":";
    CHECK(wrong(rivals2 + "1") == "" && wrong(rivals2 + "2") == "rivals2Sticks" && wrong(rivals2 + "-1") == "rivals2Sticks");
    CHECK(wrong(rivals2 + "true") == "rivals2Sticks" && wrong(rivals2 + "\"1\"") == "rivals2Sticks" && wrong(rivals2 + "null") == "rivals2Sticks");
    CHECK(wrong("\"lastInputMode\":14") == "" && wrong("\"lastInputMode\":255") == "" && wrong("\"lastInputType\":256") == "lastInputType");
    CHECK(wrong("\"lastInputMode\":100") == "lastInputMode" && wrong("\"lastInputMode\":18") == "lastInputMode" && wrong("\"lastInputMode\":356") == "lastInputMode");

    CHECK(wrong(game + bytes("buttons", brawl.buttons, {{0, 52}})) == "" && wrong(game + bytes("buttons", brawl.buttons, {{41, 53}})) == "buttons");
    // Fewer bytes are from before a field grew, but none, too many, or half of a USB value are wrong
    CHECK(wrong("\"buttons\":\"AAAA\"") == "" && wrong("\"buttons\":\"\"") == "buttons" && wrong("\"buttons\":[1,2]") == "buttons");
    CHECK(wrong("\"socd\":\"AAAAAAAAAAAA\"") == "socd");
    CHECK(wrong("\"socd\":\"AAAA====\"") == "socd" && wrong("\"socd\":\"AAAA*AAA\"") == "socd" && wrong("\"socd\":null") == "socd");
    // Up Wins is for up and down, Send Both for the D-pad
    CHECK(wrong(game + bytes("socd", brawl.socd, {{DpadVertical, SOCD_AXIS_MODE_UP_PRIORITY}, {DpadHorizontal, SOCD_AXIS_MODE_OFF}})) == "");
    CHECK(wrong(game + bytes("socd", brawl.socd, {{DpadHorizontal, SOCD_AXIS_MODE_UP_PRIORITY}})) == "socd");
    CHECK(wrong(game + bytes("socd", brawl.socd, {{LeftStickVertical, SOCD_AXIS_MODE_OFF}})) == "socd");
    CHECK(wrong(game + bytes("socd", brawl.socd, {{CStickHorizontal, 5}})) == "socd");
    const int up = offsetof(StickValues, up), side = offsetof(StickValues, modX), light = offsetof(StickValues, lightShield);
    CHECK(wrong(game + bytes("sticks", brawl.sticks, {{up, 127}, {side, 0}, {light, 1}})) == "");
    CHECK(wrong(game + bytes("sticks", brawl.sticks, {{side, 128}})) == "sticks");
    CHECK(wrong(game + bytes("sticks", brawl.sticks, {{up, 0}})) == "sticks" && wrong(game + bytes("sticks", brawl.sticks, {{light, 0}})) == "sticks");
    // USB values are 16 bits, low byte first. Any is right but 0 for one that is always needed; the places of the shields are not used.
    const int usbUp = 2 * up, usbSide = 2 * side, usbLight = 2 * light;
    CHECK(wrong(game + bytes("usbSticks", brawl.usbSticks, {{usbSide, 0}, {usbSide + 1, 0}, {usbLight, 0}, {usbUp, 1}, {usbUp + 1, 0}})) == "");
    CHECK(wrong(game + bytes("usbSticks", brawl.usbSticks, {{usbUp, 0}, {usbUp + 1, 0}})) == "usbSticks");
    CHECK(wrong("\"usbSticks\":\"AAAA\"") == "usbSticks" && wrong("\"usbSticks\":null") == "usbSticks");
    // The first color stays black
    CHECK(wrong(bytes("palette", brawl.palette, {{3, 255}, {47, 255}})) == "" && wrong(bytes("palette", brawl.palette, {{2, 1}})) == "palette");
    CHECK(wrong("\"buttonColors\":\"" + std::string(32, 'A') + "\"") == "buttonColors");
}

static void testTournament()
{
    const GlyphProfile melee = builtInProfile(0);
    const std::string off = ",\"tournament\":false";
    CHECK(wrong("\"game\":1,\"tournament\":true") == "ruleGame");

    // RT1 is A already; macros and turbo may share, as they do nothing
    const auto shared = bytes("buttons", melee.buttons, {{LT3, static_cast<int>(Function::B1)}});
    CHECK(wrong(shared) == "ruleButtons" && wrong(shared + off) == "");
    CHECK(wrong(bytes("buttons", melee.buttons, {{LT3, static_cast<int>(Function::Turbo)}})) == "");

    // Tournament uses none of these, so they may differ. They are kept for when it is turned off.
    const auto socd = bytes("socd", melee.socd, {{LeftStickHorizontal, SOCD_AXIS_MODE_LAST_WIN}});
    const auto sticks = bytes("sticks", melee.sticks, {{offsetof(StickValues, modX), 60}});
    const auto shields = bytes("sticks", melee.sticks, {{offsetof(StickValues, midShield), 95}});
    const auto usb = bytes("usbSticks", melee.usbSticks, {{0, 0}});
    for (const auto& values : {socd, sticks, shields, usb})
        CHECK(wrong(values) == "" && wrong(values + off) == "");
    CHECK(wrong(sticks + ",\"keepsOwnValues\":true") == ""); // an older backup says so
    CHECK(wrong("\"wavedash\":1") == "");

    // The menu can turn Tournament on over a player's own values, so a backup of that must come back
    GlyphOptions options = fresh();
    options.profiles[0].sticks.bytes[offsetof(StickValues, modX)] = 60;
    const std::string json = optionsToJson(options);
    GlyphOptions restored = fresh();
    CHECK(send(restored, json) == "{\"success\":true}" && same(options, restored));
}

static void testConsoles()
{
    // For each stick left, right, up and down: the steps that 100% is made of, and where full tilt goes
    const std::string json = consolesToJson();
    printf("%s\n", json.c_str());
    CHECK(json.find("{\"name\":\"Switch\",\"left\":[[1700,1700],[1700,1700],[1700,1700],[1700,1700]],\"right\":[[1700,1700]") != std::string::npos);
    CHECK(json.find("{\"name\":\"Switch 2\",\"left\":[[1582,1582],[1615,1615],[1521,1521],[1561,1561]],\"right\":[[1578,1578],[1525,1525],[1541,1541],[1605,1605]],\"for\":[[19,0],[19,1]]}") != std::string::npos);
    CHECK(json.find("\"left\":[[127,128],[127,127],[127,128],[127,127]]") != std::string::npos);
    CHECK(json.find("\"left\":[[32767,32768],[32767,32767],[32767,32767],[32767,32768]]") != std::string::npos);
    // A single Joy-Con 2 has one stick, held sideways
    CHECK(json.find("\"left\":[[1188,1188],[1222,1222],[1190,1190],[1210,1210]],\"right\":[]") != std::string::npos);

    // Every Input Mode with a stick is under the choice that has its steps
    static DynamicJsonDocument doc(32768);
    CHECK(deserializeJson(doc, json) == DeserializationError::Ok);
    std::set<int> listed;
    for (const JsonObject console : doc["consoles"].as<JsonArray>()) {
        for (const JsonArray controller : console["for"].as<JsonArray>()) {
            const InputMode mode = controller[0].as<InputMode>();
            const Controller& used = *findController(mode, controller[1]);
            listed.insert(mode);
            for (const bool right : {false, true}) {
                const JsonArray sides = console[right ? "right" : "left"];
                const StickAxis axes[] = {right ? StickAxis::RightX : StickAxis::LeftX, right ? StickAxis::RightY : StickAxis::LeftY};
                for (size_t side = 0; side < sides.size(); side++)
                    CHECK(sides[side][0] == stickSteps(stickRange(used, axes[side / 2]), side % 2));
            }
        }
    }
    CHECK((listed == std::set<int>{INPUT_MODE_XINPUT, INPUT_MODE_SWITCH, INPUT_MODE_PS3, INPUT_MODE_PS4, INPUT_MODE_XBONE, INPUT_MODE_XBOXORIGINAL,
        INPUT_MODE_PS5, INPUT_MODE_GENERIC, INPUT_MODE_SWITCH_PRO, INPUT_MODE_SINPUT, INPUT_MODE_SWITCH2_PRO}));

    // A and B trade places on an N64 controller, which the menu offers for every game; SNES has no stick
    CHECK(json.find("{\"mode\":15,\"type\":2,\"moves\":[[1,2],[2,1]],\"label\":\"Switch: N64\",\"games\":[0,1,2,3,4,5,6]}") != std::string::npos);
    CHECK(json.find("\"label\":\"Switch: SNES\",\"games\":[5,6]}") != std::string::npos);
    CHECK(json.find("{\"mode\":0,\"type\":0,\"moves\":[],\"label\":\"PC\"") != std::string::npos);
    CHECK(json.find("\"mode\":100") == std::string::npos); // a GameCube is found by itself

    // The locked values: ModX to the side, and diagonal with Z for ModX and ModY
    const JsonArray official = doc["official"];
    CHECK(official.size() == 89 && official[GLYPH_STICK_MOD_X] == 85 && official[85] == 57 && official[86] == 44 && official[87] == 44 && official[88] == 57);
    CHECK(json.find("\"wider\":[[39,54],[40,25],[83,72],[84,34]]}") != std::string::npos);
}

static bool says(const char* path, const std::string& line)
{
    std::ifstream file(std::string(REPO) + path);
    const std::string source{std::istreambuf_iterator<char>(file), {}};
    return source.find("\n" + line + "\n") != std::string::npos;
}

// Numbers that exist twice, because one side cannot see the other's
static void testCopies()
{
    CHECK(says("/www/src/Pages/Glyph/data.ts", "export const MAX_PROFILES = " + std::to_string(std::size(GlyphOptions{}.profiles)) + ";"));
    CHECK(says("/www/src/Pages/Glyph/data.ts", "export const NAME_LENGTH = " + std::to_string(sizeof(GlyphProfile::name) - 1) + ";"));
    CHECK(says("/src/addons/turbo.cpp", "#define TURBO_SHOT_MIN " + std::to_string(TurboMin)));
    CHECK(says("/src/addons/turbo.cpp", "#define TURBO_SHOT_MAX " + std::to_string(TurboMax)));
}

int main()
{
    testRoundTrip();
    testMissing();
    testWrongFile();
    testWrongValues();
    testTournament();
    testConsoles();
    testCopies();
    printf("%d failures\n", failures);
    return failures != 0;
}
