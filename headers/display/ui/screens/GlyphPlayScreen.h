#ifndef _GLYPHPLAYSCREEN_H_
#define _GLYPHPLAYSCREEN_H_

#include "GPGFX_UI_widgets.h"
#include "config.pb.h"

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
        // At half the size, with its top left corner there: a square for the buttons in `shown`, a dot for the others
        static void drawSmallButtons(GPGFX* renderer, uint8_t x, uint8_t y, uint64_t shown);
        static uint64_t usedButtons(const GlyphProfile& profile);
        static std::string upperCase(std::string text);
    protected:
        virtual void drawScreen();
};

#endif
