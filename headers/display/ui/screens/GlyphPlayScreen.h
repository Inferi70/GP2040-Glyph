#ifndef _GLYPHPLAYSCREEN_H_
#define _GLYPHPLAYSCREEN_H_

#include "GPGFX_UI_widgets.h"

#include <stdint.h>
#include <string>

// Shown while playing: the Profile, what the Glyph is plugged into, the pressed
// buttons and whether the Ruleset is in force
class GlyphPlayScreen : public GPScreen {
    public:
        GlyphPlayScreen(GPGFX* renderer) { setRenderer(renderer); }
        virtual ~GlyphPlayScreen() {}
        virtual int8_t update() { return -1; } // DisplayAddon changes the screen
        virtual void init() {}
        virtual void shutdown() {}

        // Draws the buttons in `shown` where they are on the Glyph, the pressed ones filled
        static void drawButtons(GPGFX* renderer, uint64_t shown, uint64_t pressed);
        static std::string upperCase(std::string text);
    protected:
        virtual void drawScreen();
};

#endif
