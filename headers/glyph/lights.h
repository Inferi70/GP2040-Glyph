#ifndef GLYPH_LIGHTS_H_
#define GLYPH_LIGHTS_H_

#include "animationstation.h"

#include <stdint.h>

// Called by upstream's LED add-on for each frame it sends
namespace glyph
{

// Puts the Profile's button colors over the animation
void colorButtons(AnimationStation& station, uint32_t* frame);

// Keeps the whole frame under the official firmware's power limit
void limitPower(AnimationStation& station, uint32_t* frame);

} // namespace glyph

#endif
