#include "parity_ours.h"

#include "glyph/profiles.h"

static GlyphProfile profile;
static glyph::ProfileResolver resolver;

void oursStart(int index, bool wider)
{
    profile = glyph::builtInProfile(index);
    profile.wavedash = static_cast<uint8_t>(wider ? glyph::Wavedash::Wider : glyph::Wavedash::Legacy);
    resolver.reset();
}

void oursLastInputWins()
{
    for (uint8_t& mode : profile.socd.bytes) {
        if (mode == SOCD_AXIS_MODE_NEUTRAL)
            mode = SOCD_AXIS_MODE_LAST_WIN;
    }
}

Pad oursResolve(uint64_t b)
{
    // HayBox leaves gaps: LF at 0, RF at 16, LT at 32, RT at 40, MB at 48
    const uint64_t pressed = (b & 0xFF) << glyph::LF1 | (b >> 16 & 0xFFFF) << glyph::RF1 | (b >> 32 & 0x3F) << glyph::LT1 |
        (b >> 40 & 0x1F) << glyph::RT1 | (b >> 48 & 0x7F) << glyph::MB1;
    const glyph::Output out = resolver.resolve(profile, pressed);
    return {out.leftX, out.leftY, out.cX, out.cY, out.leftTrigger, out.rightTrigger, out.buttons, out.dpad};
}
