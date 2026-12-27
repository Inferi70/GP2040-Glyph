// Runs the real limiter of CarVac's release next to our Ruleset on the same
// random presses, and requires the same output at every sample. Buttons change
// at any moment. Ours takes its newest sample again then, so the release gets
// the buttons that were down when the next sample came.
//
//   genesis_limiter_test <seed>
//
// Both take their randomness from the number of samples before the first press,
// so the seed also sets that.
#include "parity_run.h"

#include "modes/Melee20Button.hpp"
#include "modes/MeleeLimits.hpp"

#include <random>
#include <stdlib.h>
#include <vector>

static std::mt19937 rng;
static int roll(int from, int to) { return from + static_cast<int>(rng() % static_cast<unsigned>(to - from + 1)); }
static uint64_t bit(int button) { return uint64_t{1} << button; }
static uint64_t maybe(int percent, uint64_t buttons) { return roll(1, 100) <= percent ? buttons : 0; }
static uint64_t oneOf(std::initializer_list<uint64_t> choices) { return choices.begin()[roll(0, static_cast<int>(choices.size()) - 1)]; }

struct Hold { uint64_t buttons; int samples; };

// A short piece of play, aimed at one part of the limiter or at nothing
static std::vector<Hold> play()
{
    const uint64_t left = bit(LF3), right = bit(LF1), down = bit(LF2), up = bit(RF4);
    const uint64_t any[] = {left, right, down, up, bit(LF4), bit(RF1), bit(RF2), bit(RF3), bit(RF5), bit(RF6), bit(RF7),
        bit(RF8), bit(LT1), bit(LT2), bit(RT1), bit(RT2), bit(RT3), bit(RT4), bit(RT5), bit(MB1), bit(MB2), bit(MB3)};
    // From one change per sample, through mashing, to normal play
    const int slowest = oneOf({1, 4, 20, 60, 250});
    const auto time = [&] { return roll(1, slowest); };
    const uint64_t modifier = oneOf({0, 0, bit(LT1), bit(LT2), bit(LT1) | bit(LT2)}), shield = oneOf({bit(LF4), bit(RF5), bit(RF7), bit(RF8)});
    const uint64_t side = oneOf({left, right}), other = side ^ left ^ right, vertical = oneOf({up, down});
    std::vector<Hold> holds;

    switch (roll(0, 7)) {
        case 0: { // any buttons
            uint64_t held = 0;
            for (int i = roll(5, 60); i > 0; i--) {
                for (int k = roll(1, 3); k > 0; k--)
                    held ^= any[roll(0, 21)];
                holds.push_back({held, time()});
            }
            break;
        }
        case 1: // pivot into a tilt
            for (int i = roll(1, 3); i > 0; i--) {
                holds.push_back({side, roll(5, 300)});
                holds.push_back({maybe(20, side), roll(0, 10)});
                holds.push_back({other, roll(20, 60)});
                holds.push_back({maybe(30, modifier | maybe(50, vertical)), roll(5, 60)});
                holds.push_back({modifier | vertical | maybe(30, side) | maybe(20, bit(RT1)), roll(5, 400)});
            }
            break;
        case 2: { // SDI: tapping, or moving between neighbours
            const uint64_t zones[] = {side, side | vertical, vertical, 0, side | (vertical ^ up ^ down)};
            uint64_t a = zones[roll(0, 4)], b = zones[roll(0, 4)];
            const int between = roll(0, 3);
            for (int i = roll(4, 30); i > 0; i--) {
                holds.push_back({modifier | a, time()});
                holds.push_back({modifier | b, time()});
                if (between == 0)
                    holds.push_back({modifier | zones[roll(0, 4)], time()});
            }
            break;
        }
        case 3: // crouch, then up
            for (int i = roll(1, 4); i > 0; i--) {
                holds.push_back({down | maybe(20, side), roll(10, 200)});
                holds.push_back({maybe(50, down | up), roll(0, 110)});
                holds.push_back({up | modifier | maybe(20, side), roll(5, 200)});
            }
            break;
        case 4: { // airdodge, with L or R before, during or after the stick
            const uint64_t aim = side | vertical | modifier | maybe(30, bit(RF1)) | maybe(30, oneOf({bit(RT2), bit(RT3), bit(RT4), bit(RT5)}));
            holds.push_back({maybe(30, aim), time()});
            holds.push_back({oneOf({aim, shield}), roll(0, 30)});
            holds.push_back({aim | shield, time()});
            holds.push_back({aim | maybe(50, shield | bit(LF4)), time()});
            holds.push_back({oneOf({aim, shield, 0}), time()});
            break;
        }
        case 5: // the triggers and one direction change at the same moment
            for (int i = roll(2, 10); i > 0; i--)
                holds.push_back({maybe(70, side) | maybe(70, vertical) | maybe(50, modifier) | maybe(50, shield) | maybe(30, bit(RF1)), time()});
            break;
        case 6: // SDI: a quarter circle from the center
            for (int i = roll(1, 4); i > 0; i--) {
                const uint64_t circle[] = {side | vertical, side, side | (vertical ^ up ^ down)};
                const bool backwards = roll(0, 1);
                holds.push_back({0, roll(5, 100)});
                holds.push_back({side, roll(0, 60)});
                for (int k = 0; k < 3; k++)
                    holds.push_back({circle[backwards ? 2 - k : k], roll(5, 110)});
            }
            break;
        default:
            // Rarely, long enough for the limiter's 16-bit times to wrap
            holds.push_back({maybe(50, side | modifier), maybe(3, 1) ? roll(60000, 70000) : roll(1, 1500)});
    }
    if (roll(0, 1))
        holds.push_back({0, roll(1, 800)});
    return holds;
}

int main(int argc, char** argv)
{
    if (argc < 2)
        return 2;
    rng.seed(atoi(argv[1]));

    GameModeConfig config = {4, {{BTN_LF3, BTN_LF1, SOCD_2IP_NO_REAC}, {BTN_LF2, BTN_RF4, SOCD_2IP_NO_REAC},
        {BTN_RT3, BTN_RT5, SOCD_2IP_NO_REAC}, {BTN_RT2, BTN_RT4, SOCD_2IP_NO_REAC}}, 0, {}}; // its defaults
    Melee20Button mode;
    mode.SetConfig(config, MeleeOptions{});
    oursStart(OursMelee, WIDER);

    uint64_t now = 1000000, due = 0, held = 0;
    long samples = 0, calls = 0, again = 0, moving = 0;
    Pad got = {};
    std::vector<Hold> holds = {{0, roll(1, 65535)}};
    while (samples < 4000000 && failures == 0) {
        for (const Hold& hold : holds) {
            int extra = hold.samples > 0 ? roll(0, 8) : 0; // the next change comes this many calls after a sample
            for (int i = 0; (i < hold.samples || extra-- > 0) && failures == 0;) {
                // The main loop is usually faster than a sample, sometimes slower, and stops while saving
                now += roll(0, 200000) == 0 ? 400000 : roll(0, 500) == 0 ? roll(500, 3000) : roll(60, 400);
                calls++;
                const bool newSample = now >= due;
                if (newSample) {
                    due = due + OursSampleUs > now ? due + OursSampleUs : now + OursSampleUs;
                    if (samples > 0) {
                        InputState in;
                        in.buttons = held;
                        OutputState raw, limited;
                        mode.UpdateOutputs(in, raw);
                        limitOutputs(500 / 4, AB_A, in, raw, limited);
                        check(toPad(limited), got, held);
                        moving += limited.leftStickX != raw.leftStickX || limited.leftStickY != raw.leftStickY;
                    }
                    samples++;
                    i++;
                }
                const Pad next = oursStep(onGlyph(hold.buttons), now);
                if (!newSample && hold.buttons == held)
                    check(got, next, held); // nothing happened
                again += !newSample && hold.buttons != held;
                got = next;
                held = hold.buttons;
            }
        }
        holds = play();
    }
    printf("%ld samples, %ld taken again, %ld calls, stick changed by the limiter in %ld; %s\n", samples, again, calls,
        moving, failures ? "ours differs" : "all the same");
    return failures != 0;
}
