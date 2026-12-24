// Runs the Melee mode of CarVac's release next to ours, without its timing
// limiter, and requires the same output for every button combination.
#include "parity_run.h"

#include "modes/Melee20Button.hpp"

// Every button the release reads, except LT3: its RP2040 board has none. It
// turns the C-stick off; on the Glyph LT3 is not assigned in Melee.
static const int buttons[] = {LF1, LF2, LF3, LF4, RF1, RF2, RF3, RF4, RF5, RF6, RF7, RF8, LT1, LT2,
    RT1, RT2, RT3, RT4, RT5, MB1, MB2, MB3};
static const int count = sizeof(buttons) / sizeof(buttons[0]);

int main()
{
    GameModeConfig config = {4, {{BTN_LF3, BTN_LF1, SOCD_2IP_NO_REAC}, {BTN_LF2, BTN_RF4, SOCD_2IP_NO_REAC},
        {BTN_RT3, BTN_RT5, SOCD_2IP_NO_REAC}, {BTN_RT2, BTN_RT4, SOCD_2IP_NO_REAC}}, 0, {}}; // its defaults
    Melee20Button mode;
    mode.SetConfig(config, MeleeOptions{});
    oursStart(OursMelee, WIDER);

    for (uint64_t bits = 0; bits < uint64_t{1} << count; bits++) {
        uint64_t theirs = 0;
        for (int i = 0; i < count; i++)
            theirs |= (bits >> i & 1) << buttons[i];
        check(run(mode, theirs), oursResolve(onGlyph(theirs)), theirs);
    }
    printf("%llu states compared, %d differences\n", 1ull << count, failures);
    return failures != 0;
}
