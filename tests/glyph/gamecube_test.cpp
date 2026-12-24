#include "drivers/gamecube/gamecube_protocol.h"
#include "glyph/profiles.h"

#include <initializer_list>
#include <stdio.h>
#include <string.h>

using namespace gamecube;

static int failures = 0;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); \
            failures++; \
        } \
    } while (0)

// The reply to the last byte; the bytes before it must not get one
static Reply send(CommandReader& reader, std::initializer_list<uint8_t> bytes)
{
    Reply reply = Reply::None;
    for (const uint8_t byte : bytes) {
        CHECK(reply == Reply::None);
        reply = reader.take(byte);
    }
    return reply;
}

static void testCommands()
{
    CommandReader reader;
    // What a console sends, in order, each command right after the other
    CHECK(send(reader, {0x00}) == Reply::Status);
    CHECK(send(reader, {0xFF}) == Reply::Status);
    CHECK(send(reader, {0x41}) == Reply::Origin);
    CHECK(send(reader, {0x42, 0x00, 0x00}) == Reply::Origin);
    for (uint8_t format = 0; format < 8; format++) {
        for (uint8_t rumble = 0; rumble < 3; rumble++)
            CHECK(send(reader, {0x40, format, rumble}) == Reply::Report);
    }
    CHECK(!reader.waiting());

    // Half a command
    CHECK(send(reader, {0x40, 0x03}) == Reply::None && reader.waiting());
    // After missed bytes nothing is answered
    reader.lose();
    CHECK(send(reader, {0x00, 0x00, 0x40, 0x03, 0x00}) == Reply::None && reader.waiting());

    // Only the probes are answered on an N64, and nothing after its first own command
    for (const uint8_t command : {0x01, 0x02, 0x03}) { // poll, read and write the pak
        CommandReader n64;
        CHECK(send(n64, {0x00}) == Reply::Status && send(n64, {0xFF}) == Reply::Status);
        CHECK(send(n64, {command}) == Reply::None && n64.waiting());
        CHECK(send(n64, {0x00}) == Reply::None && send(n64, {0x40, 0x03, 0x00}) == Reply::None);
    }

    // Nothing else is ever answered
    for (int command = 0; command < 256; command++) {
        CommandReader other;
        const bool known = command == 0x00 || command == 0x40 || command == 0x41 || command == 0x42 || command == 0xFF;
        const Reply reply = other.take(command);
        CHECK(known || (reply == Reply::None && other.waiting()));
        CommandReader format;
        format.take(0x40);
        format.take(command);
        CHECK((format.take(0x00) == Reply::Report) == (command < 8));
    }
}

static bool is(const GamepadState& state, std::initializer_list<uint8_t> expected)
{
    uint8_t report[ReportSize];
    packReport(state, report);
    return memcmp(report, expected.begin(), ReportSize) == 0;
}

static void testButtons()
{
    CHECK(is(GamepadState{}, {0x00, 0x80, 128, 128, 128, 128, 0, 0}));

    // HayBox's order: A, B, X, Y, Start; then D-pad left, right, down, up, Z, R, L
    const struct { uint32_t buttons; uint8_t dpad, first, second; } presses[] = {
        {GAMEPAD_MASK_B1, 0, 0x01, 0x80}, {GAMEPAD_MASK_B2, 0, 0x02, 0x80}, {GAMEPAD_MASK_B3, 0, 0x04, 0x80},
        {GAMEPAD_MASK_B4, 0, 0x08, 0x80}, {GAMEPAD_MASK_S2, 0, 0x10, 0x80}, {GAMEPAD_MASK_S1, 0, 0x00, 0x81},
        {GAMEPAD_MASK_A1, 0, 0x00, 0x82}, {GAMEPAD_MASK_R1, 0, 0x00, 0x90}, {0, GAMEPAD_MASK_LEFT, 0x00, 0x81},
        {0, GAMEPAD_MASK_RIGHT, 0x00, 0x82}, {0, GAMEPAD_MASK_DOWN, 0x00, 0x84}, {0, GAMEPAD_MASK_UP, 0x00, 0x88},
        {GAMEPAD_MASK_L1 | GAMEPAD_MASK_L3 | GAMEPAD_MASK_R3 | GAMEPAD_MASK_A2, 0, 0x00, 0x80}, // not on this controller
    };
    for (const auto& press : presses) {
        GamepadState state;
        state.buttons = press.buttons;
        state.dpad = press.dpad;
        CHECK(is(state, {press.first, press.second, 128, 128, 128, 128, 0, 0}));
    }

    GamepadState state;
    state.rt = 49; // light shield
    CHECK(is(state, {0x00, 0x80, 128, 128, 128, 128, 0, 49}));
    state.buttons = GAMEPAD_MASK_L2 | GAMEPAD_MASK_R2;
    state.lt = 140;
    state.rt = 0; // a Profile without analog triggers
    CHECK(is(state, {0x00, 0xE0, 128, 128, 128, 128, 140, 255}));
}

static void testSticks()
{
    for (int value = -127; value <= 127; value++) {
        // Tournament on
        GamepadState state;
        state.lx = state.rx = glyph::exactStickX(value);
        state.ly = state.ry = glyph::exactStickY(value);
        const uint8_t exact = 128 + value;
        CHECK(is(state, {0x00, 0x80, exact, exact, exact, exact, 0, 0}));

        // Tournament off, where 0 leaves the stick at upstream's center
        if (value != 0) {
            state.lx = state.rx = glyph::stickX(value);
            state.ly = state.ry = glyph::stickY(value);
        } else {
            state = GamepadState{};
        }
        const uint8_t full = value == -127 ? 0 : 128 + value; // full range reaches the end
        CHECK(is(state, {0x00, 0x80, full, full, full, full, 0, 0}));
    }

    GamepadState state; // upstream's D-pad as a stick
    state.lx = GAMEPAD_JOYSTICK_MAX;
    state.ly = GAMEPAD_JOYSTICK_MIN;
    CHECK(is(state, {0x00, 0x80, 255, 255, 128, 128, 0, 0}));
}

int main()
{
    testCommands();
    testButtons();
    testSticks();
    printf("%d failures\n", failures);
    return failures != 0;
}
