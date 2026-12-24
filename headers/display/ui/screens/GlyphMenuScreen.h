#ifndef _GLYPHMENUSCREEN_H_
#define _GLYPHMENUSCREEN_H_

#include "GPGFX_UI_widgets.h"
#include "config.pb.h"
#include "enums.pb.h"
#include "glyph/profiles.h"
#include "system.h"

#include <stdint.h>
#include <string>

// The Glyph's menu, worked with MB1 to MB4 as its bottom row says. A choice
// applies and is saved at once; on a console the save waits until the menu
// closes (GlyphInput::canSave). Only a restart asks first.
class GlyphMenuScreen : public GPScreen {
    public:
        GlyphMenuScreen(GPGFX* renderer) { setRenderer(renderer); }
        virtual ~GlyphMenuScreen() {}
        virtual int8_t update();
        virtual void init();
        virtual void shutdown();

        static void navigate(GpioAction action); // from the other core
    protected:
        virtual void drawScreen();
    private:
        enum class Page : uint8_t {
            None,
            // Lists
            Main, Profiles, PlugInto, PlugType, EditProfile, OppositeDirs, OppositeDirsMode, StickValues, Shields,
            Wavedash, Turbo, Colors, ResetProfile, Controller, ScreenSleep, Macros, Tools, ResetEverything,
            // Everything else
            Number, Paint, PaletteFull, SetByTournament, SharedButton, ConfirmRestart, OfferPlug, NoMacros, TestButtons, About, Resetting,
        };
        // What ConfirmRestart does
        enum class Change : uint8_t { Turbo, UsbPort, WebConfig, UpdateFirmware, Plug }; // Plug: plus its index

        struct Row {
            const char* label;
            std::string value;
            Page opens; // None: choose() handles it
            uint8_t id; // which one; the subject of the page it opens
        };
        struct Frame {
            Page page;
            uint8_t subject; // what the page is about, such as an axis
            uint8_t cursor;
            const char* title;
        };
        static constexpr uint8_t kMaxRows = 30; // all colors; there can be 20 Profiles
        static constexpr uint8_t kMaxDepth = 6;

        GlyphProfile& profile();
        bool isList() const { return top().page < Page::Number; }
        const Frame& top() const { return frames[depth - 1]; }
        Frame& top() { return frames[depth - 1]; }

        void open(Page page, uint8_t subject, const char* title);
        void back();
        void home() { depth = 1; }
        void act(GpioAction action);
        void choose(const Row& row);
        void confirm();

        void buildRows();
        void addRow(const char* label, const std::string& value, Page opens, uint8_t id = 0);
        int numberValue(uint8_t which);
        std::string number(uint8_t which); // as shown
        void changeNumber(uint8_t which, int value);
        uint32_t paintColor(); // the color of the Paint page
        void paint(uint64_t buttons);
        void paintAll();
        void savePaint();

        void chooseProfile(uint8_t index);
        void choosePlug(uint8_t index);
        void usePlug(uint8_t index);
        void save();
        void restart(System::BootMode mode);

        void drawList();
        void drawNotice(const std::string& first, const std::string& second, const std::string& third,
            const char* left, const char* right);

        Frame frames[kMaxDepth];
        uint8_t depth = 0;
        Row rows[kMaxRows];
        uint8_t rowCount = 0;
        int previousNumber = 0; // for Undo
        uint32_t previousColors[glyph::ButtonCount] = {}; // for pressing a button again
        uint64_t previousPresses = 0;
        bool leaving = false;
};

#endif
