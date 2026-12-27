#ifndef GLYPH_MELEE_RULESET_H_
#define GLYPH_MELEE_RULESET_H_

#include "glyph/profiles.h"

// The Ruleset for Melee: its own stick values and opposite-direction cleaning,
// then travel time, fuzzing and lockouts. It gives the same output, sample for
// sample, as the firmware Genesis allows: CarVac's HayBox release 23.1 for
// RP2040 (4c0c1d87, or 31430bd3 with Wavedash::Wider). That includes places
// where the written rules are stricter and quirks that look like mistakes.
//
// Only the wait for the next sample is gone. When a button changes between two
// samples, the newest one is taken again with the buttons as they are now. The
// output is what that release gives if the change came just before that sample.
//
// No hardware calls. Randomness comes from the sample count, as in that
// release, so the same presses at the same samples give the same output.
namespace glyph
{

// Everything that one sample hands to the next. A copy of it can go back in time.
class MeleeLimiter
{
public:
    Output sample(const GlyphProfile& rules, uint64_t pressed);

private:
    struct Position { uint8_t x = 128, y = 128; }; // as sent to a console, 128 is center
    struct ZoneChange { uint16_t time = 0; uint8_t zone = 0; bool stale = true; };
    enum class Pivot : uint8_t { None, LeftToRight, RightToLeft };

    static constexpr uint8_t kHistory = 5;

    static void record(ZoneChange (&history)[kHistory], uint8_t zone, uint16_t time);

    Position limit(Position raw, uint64_t held);
    Position fuzz(Position target);
    void limitAirdodge(Position raw, uint64_t held);
    uint8_t findSdi() const;
    Position travelled();
    Pivot findPivot(uint8_t x);
    void limitPivot(Position& stick, Pivot pivot);
    void limitCrouchUptilt(Position& stick);
    void lockSdi(Position& stick, uint8_t sdi);
    void startTravel(Position raw, Position stick);

    ProfileResolver resolver;

    bool started = false;
    uint16_t now = 0; // in samples; it wraps, and that release's behavior after that is kept
    uint16_t random = 0;
    bool randomStarted = false;
    uint64_t previousHeld = 0; // functions, as a mask

    struct {
        uint16_t start = 0; // sample
        uint8_t ms = 6;
        Position requested, from, to;
        bool done = true;
    } travel;
    Position lastRaw;
    bool airdodgeLimited = false, keepTravel = false;

    ZoneChange sdiHistory[kHistory], pivotHistory[kHistory]; // newest first
    uint16_t sdiSlowdown = 0; // time left
    bool sdiLocked = false;

    uint8_t samplesUp = 0;
    uint8_t samplesSinceCrouch = 100, samplesSinceJump = 100;
    bool forcingJump = false;
};

class MeleeRuleset
{
public:
    // That release counts 0.5 ms per limiter pass, but its loop takes this long
    // on a console, measured on its .uf2 for the Pico. On USB it runs a second
    // pass for its input viewer, which makes its timers about twice as fast.
    // We deliberately use the console timing everywhere.
    static constexpr uint32_t kSampleUs = 562;

    MeleeRuleset();

    // Call as often as possible. Returns the output for the buttons as they are
    // now. Uses the profile's buttons and wavedash only.
    Output step(const GlyphProfile& profile, uint64_t pressed, uint64_t nowUs);

private:
    GlyphProfile rules; // the built-in Melee Profile with the player's buttons and wavedash
    MeleeLimiter limiter, before; // after the newest sample, and just before it
    uint64_t sampled = 0; // the buttons of the newest sample
    uint64_t nextSampleUs = 0;
    Output output;
};

} // namespace glyph

#endif
