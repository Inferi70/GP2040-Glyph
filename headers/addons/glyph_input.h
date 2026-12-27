#ifndef _GlyphInput_H
#define _GlyphInput_H

#include "BoardConfig.h"
#include "glyph/controllers.h"
#include "glyph/melee_ruleset.h"
#include "glyph/menu_buttons.h"
#include "glyph/stick_output.h"
#include "gpaddon.h"

#ifndef GLYPH_MATRIX_INPUT_ENABLED
#define GLYPH_MATRIX_INPUT_ENABLED 0
#endif

#define GlyphInputName "GlyphInput"

// Feeds the Glyph's buttons through the active Profile into upstream's gamepad.
//
// Tournament off: the result is written before upstream's add-ons run, so turbo,
// macros and hotkeys act on it. Tournament on: they get nothing, and finish()
// writes the Ruleset's result after them.
class GlyphInput : public GPAddon {
public:
    virtual bool available() { return GLYPH_MATRIX_INPUT_ENABLED; }
    virtual void setup();
    virtual void preprocess();
    virtual void process();
    virtual void postprocess(bool sent) {}
    virtual void reinit() { findTriggerPins(); }
    virtual std::string name() { return GlyphInputName; }

    void finish(); // GP2040 calls this after every add-on and hotkey
    void centerSticks(); // and this just before the driver

    // Writing to flash stops everything for almost half a second, so on a
    // console saves wait until the menu closes
    bool canSave() const { return !console || closing == Closing::Saving; }
private:
    enum class Closing : uint8_t { No, Saving, Waiting };

    uint64_t updateMenu(uint64_t pressed);
    void findTriggerPins();
    void writeButtons(Gamepad* gamepad);
    void writeSticks(Gamepad* gamepad);
    uint16_t usbAxis(glyph::StickAxis axis, int32_t tilt) const;

    glyph::Debouncer debouncer;
    glyph::MenuButtons menuButtons;
    Closing closing = Closing::No;
    uint64_t closedAt = 0;
    uint64_t ignored = 0; // buttons pressed in the menu, until they are released
    glyph::ProfileResolver resolver;
    glyph::MeleeRuleset ruleset;
    glyph::Output output;
    const glyph::Controller* controller = nullptr; // what the Glyph acts as. Another one needs a restart.
    uint32_t buttons = 0; // output.buttons, moved to where the controller has them
    uint32_t activeProfile = 0;
    bool tournament = false;
    bool console = false;
    bool usb = false; // the Profile's USB values are in use
    uint16_t idleLeftX = 0, idleLeftY = 0, idleRightX = 0, idleRightY = 0;

    Mask_t triggerPins[7] = {}; // for each bit of Output::triggers
    Mask_t allTriggerPins = 0;
};

#endif  // _GlyphInput_H
