// Our side of the parity test. Kept apart because both firmwares have a config.pb.h.
#pragma once
#include <stdint.h>

struct Pad {
    int leftX, leftY, cX, cY, leftTrigger, rightTrigger;
    uint32_t buttons; // upstream's GAMEPAD_MASK_* order
    uint8_t dpad;     // up, down, left, right
};

// Built-in Profiles compared here, by index
enum { OursMelee, OursProjectM, OursUltimate, OursRivals };

// Buttons are numbered like HayBox's InputState bits
void oursStart(int profile, bool widerWavedash = false); // with the built-in settings
void oursLastInputWins();
Pad oursResolve(uint64_t hayboxButtons);

// The same with the Melee Ruleset. Only calls that are due take a sample.
constexpr uint32_t OursSampleUs = 562;
Pad oursStep(uint64_t hayboxButtons, uint64_t nowUs);
