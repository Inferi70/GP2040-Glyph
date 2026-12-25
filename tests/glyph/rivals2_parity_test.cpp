// Runs Rivals 2 of the official Glyph firmware next to our Official stick set
// and requires the same sticks. Buttons are not compared: ours are on purpose
// not the same.
#include "parity_run.h"

#include "modes/Rivals2.hpp"

#include <random>
#include <vector>

// Its 0 is 128 from center. Ours is 127, as at the other end.
static int oneStep(int value) { return value == -128 ? -127 : value; }

static void compare(Rivals2& mode, uint64_t buttons)
{
    Pad want = run(mode, buttons);
    const Pad got = oursResolve(buttons);
    want = {oneStep(want.leftX), oneStep(want.leftY), oneStep(want.cX), oneStep(want.cY), got.leftTrigger, got.rightTrigger,
        got.buttons, got.dpad};
    check(want, got, buttons);
}

int main()
{
    // Directions, C directions, ModX, ModY, A, B, Z, L and R
    std::vector<int> buttons = {LF1, LF2, LF3, RF4, RT2, RT3, RT4, RT5, LT1, LT2, RT1, RF1, RF3, LF4, RF5};
    int states = 0;
    for (const bool lastInputWins : {false, true}) {
        const SocdType type = lastInputWins ? SOCD_2IP : SOCD_NEUTRAL;
        GameModeConfig config = {4, {{BTN_LF3, BTN_LF1, type}, {BTN_LF2, BTN_RF4, type}, {BTN_RT3, BTN_RT5, type},
            {BTN_RT2, BTN_RT4, type}}, 0, {}};
        Rivals2 mode;
        mode.SetConfig(config);
        oursStart(OursRivals2, true);
        if (!lastInputWins) {
            for (uint32_t bits = 0; bits < 1u << buttons.size(); bits++, states++) {
                uint64_t pressed = 0;
                for (size_t i = 0; i < buttons.size(); i++)
                    pressed |= uint64_t{bits >> i & 1} << buttons[i];
                compare(mode, pressed);
            }
        } else { // the result depends on the order; the other buttons change nothing
            oursLastInputWins();
            buttons.insert(buttons.end(), {RF2, RF6, RF7, RF8, RF9, LF6, LF7, LF8, LT6, MB4, MB5, MB6, MB7});
            std::mt19937 random(1);
            uint64_t pressed = 0;
            for (int i = 0; i < 3000000; i++, states++) {
                pressed ^= uint64_t{1} << buttons[random() % buttons.size()];
                compare(mode, pressed);
            }
        }
    }
    printf("%d states compared, %d differences\n", states, failures);
    return failures != 0;
}
