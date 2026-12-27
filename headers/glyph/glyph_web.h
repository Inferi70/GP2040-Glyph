#ifndef GLYPH_WEB_H_
#define GLYPH_WEB_H_

#include "config.pb.h"

#include <stddef.h>
#include <string>

// The web config's side of GlyphOptions, as JSON. The byte fields are base64.
// No hardware calls, so it also runs in the PC tests.
namespace glyph
{

std::string optionsToJson(const GlyphOptions& options);
std::string builtInsToJson();

// kControllers as the web config needs it.
// "consoles": the stick ranges on USB. For each stick left, right, up and down:
// the steps that 100% is made of, and where full tilt goes. Then the Input
// Modes, with their controller types, that send these steps.
// "controllers": each Input Mode and controller type, with the Functions that
// reach the host as another one. Those in the menu also have their name there
// and the Games that it offers them for.
// "official" and "wider": officialStickValue(), and widerStickValue() with its places
std::string consolesToJson();

// Takes over all settings, or none if anything is wrong with them. The reply
// names the first wrong field and its Profile, or the Tournament rule it
// breaks: ruleGame, ruleButtons, ruleSocd, ruleSticks or ruleShields.
// Changes the text it reads.
bool optionsFromJson(GlyphOptions& options, char* json, size_t length, std::string& reply);

} // namespace glyph

#endif
