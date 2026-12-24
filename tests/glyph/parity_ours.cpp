#include "parity_ours.h"

#include "glyph/profiles.h"

#include <string.h>

static GlyphProfile profile;
static glyph::ProfileResolver resolver;

void oursStart(int index, bool lastInputWins)
{
    profile = glyph::builtInProfile(index);
    memset(profile.socd.bytes, lastInputWins ? SOCD_AXIS_MODE_LAST_WIN : SOCD_AXIS_MODE_NEUTRAL, sizeof(profile.socd.bytes));
    resolver.reset();
}

Pad oursResolve(uint64_t b)
{
    // HayBox leaves gaps: LF at 0, RF at 16, LT at 32, RT at 40, MB at 48
    const uint64_t pressed = (b & 0xFF) << glyph::LF1 | (b >> 16 & 0xFFFF) << glyph::RF1 | (b >> 32 & 0x3F) << glyph::LT1 |
        (b >> 40 & 0x1F) << glyph::RT1 | (b >> 48 & 0x7F) << glyph::MB1;
    const glyph::Output out = resolver.resolve(profile, pressed);
    return {out.leftX, out.leftY, out.cX, out.cY, out.leftTrigger, out.rightTrigger, out.buttons, out.dpad};
}
