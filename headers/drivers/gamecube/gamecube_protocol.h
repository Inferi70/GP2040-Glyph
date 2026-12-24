#ifndef GAMECUBE_PROTOCOL_H_
#define GAMECUBE_PROTOCOL_H_

#include "gamepad/GamepadState.h"

#include <stdint.h>

// What a GameCube, Wii or adapter asks, and what a controller answers. No
// hardware calls, so it also runs in the PC tests.
namespace gamecube
{

enum class Reply : uint8_t { None, Status, Origin, Report };

// Collects the bytes of a command. The interrupt uses it, so its functions must
// be inlined there: anything else could end up in flash.
class CommandReader
{
public:
    // The reply to send, once a command is complete
    __attribute__((always_inline)) Reply take(uint8_t byte)
    {
        if (lost)
            return Reply::None;
        if (received == 0)
            command = byte;
        else if (command == Poll && received == 1 && byte > 7) // there are 8 report formats
            lost = true;
        // Anything else is noise, or an N64: it asks for 0x00 too, but polls with 0x01
        if (command != Probe && command != Reset && command != Poll && command != ReadOrigin && command != Recalibrate)
            lost = true;
        if (lost)
            return Reply::None;

        received++;
        if (received < (command == Poll || command == Recalibrate ? 3 : 1))
            return Reply::None;
        received = 0;
        if (command == Probe || command == Reset)
            return Reply::Status;
        return command == Poll ? Reply::Report : Reply::Origin;
    }

    // Bytes were missed: ignore everything until the line is quiet
    __attribute__((always_inline)) void lose() { lost = true; }

    // True in the middle of a command, or after something unknown. Then only a
    // quiet line shows where the next command starts.
    bool waiting() const { return lost || received != 0; }

private:
    enum Command : uint8_t { Probe = 0x00, Poll = 0x40, ReadOrigin = 0x41, Recalibrate = 0x42, Reset = 0xFF };

    uint8_t command = 0;
    uint8_t received = 0;
    bool lost = false;
};

constexpr uint8_t StatusSize = 3, ReportSize = 8, OriginSize = 10;

// A standard controller, as HayBox reports itself
constexpr uint8_t kStatus[StatusSize] = {0x09, 0x00, 0x03};
// Everything released and centered, whatever is held: the console takes it as the new center
constexpr uint8_t kOrigin[OriginSize] = {0x00, 0x80, 128, 128, 128, 128, 0, 0, 0, 0};

// The state as HayBox sends it, Select and Home on the D-pad included
void packReport(const GamepadState& state, uint8_t (&report)[ReportSize]);

} // namespace gamecube

#endif
