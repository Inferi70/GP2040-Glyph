#include "glyph/glyph_web.h"
#include "glyph/profiles.h"

#include <iostream>
#include <string>

// For www/server/glyph.js, so that the development server answers exactly as
// the firmware does. Reads the settings so far and the ones sent, a line each
// and possibly empty; writes the settings, the built-in Profiles, the reply and the consoles.
int main()
{
    static GlyphOptions options = GlyphOptions_init_zero;
    glyph::initOptions(options);
    std::string settings, sent, reply;
    std::getline(std::cin, settings);
    std::getline(std::cin, sent);
    if (!settings.empty())
        glyph::optionsFromJson(options, settings.data(), settings.size(), reply);
    if (!sent.empty())
        glyph::optionsFromJson(options, sent.data(), sent.size(), reply);
    std::cout << glyph::optionsToJson(options) << '\n' << glyph::builtInsToJson() << '\n' << reply << '\n' << glyph::consolesToJson() << '\n';
}
