#include "parity_ours.h"

#include "glyph/melee_ruleset.h"

static GlyphProfile profile;
static glyph::ProfileResolver resolver;
static glyph::MeleeRuleset ruleset;

static_assert(OursSampleUs == glyph::MeleeRuleset::kSampleUs);

void oursStart(int index, bool otherSticks)
{
    profile = glyph::builtInProfile(index);
    profile.wavedash = static_cast<uint8_t>(otherSticks ? glyph::Wavedash::Wider : glyph::Wavedash::Legacy);
    profile.rivals2Sticks = static_cast<uint8_t>(otherSticks ? glyph::Rivals2Sticks::Official : glyph::Rivals2Sticks::Ours);
    resolver.reset();
}

void oursLastInputWins()
{
    for (uint8_t& mode : profile.socd.bytes) {
        if (mode == SOCD_AXIS_MODE_NEUTRAL)
            mode = SOCD_AXIS_MODE_LAST_WIN;
    }
}

// HayBox leaves gaps: LF at 0, RF at 16, LT at 32, RT at 40, MB at 48
static uint64_t pressedButtons(uint64_t b)
{
    return (b & 0xFF) << glyph::LF1 | (b >> 16 & 0xFFFF) << glyph::RF1 | (b >> 32 & 0x3F) << glyph::LT1 |
        (b >> 40 & 0x1F) << glyph::RT1 | (b >> 48 & 0x7F) << glyph::MB1;
}

static Pad toPad(const glyph::Output& out)
{
    return {out.leftX, out.leftY, out.cX, out.cY, out.leftTrigger, out.rightTrigger, out.buttons, out.dpad};
}

Pad oursResolve(uint64_t b) { return toPad(resolver.resolve(profile, pressedButtons(b))); }

Pad oursStep(uint64_t b, uint64_t nowUs) { return toPad(ruleset.step(profile, pressedButtons(b), nowUs)); }
