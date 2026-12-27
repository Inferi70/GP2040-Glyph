#ifndef _GLYPHMENUSCREEN_H_
#define _GLYPHMENUSCREEN_H_

#include "GPGFX_UI_widgets.h"
#include "config.pb.h"
#include "enums.pb.h"
#include "glyph/profiles.h"
#include "system.h"

#include <stdint.h>
#include <string>
#include <vector>

// The Glyph's menu, worked with MB1 to MB4 as the four keys in its bottom row say. A choice
// applies and is saved at once; on a console the save waits until the menu
// closes (glyph/save_timing.h). Only a restart asks first.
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
            // Lists. Main, PlugInto and Tools show theirs as icons.
            Main, Profiles, PlugInto, PlugType, EditProfile, OppositeDirs, OppositeDirsMode, StickValues, Shields,
            Turbo, ResetProfile, Controller, ScreenSleep, ConsoleAuth, AuthType, Macros, Tools, ResetEverything,
            // Everything else
            Number, Colors, PaletteFull, SetByTournament, SetByOfficial, SharedButton, ConfirmRestart, OfferPlug, NeedsAdapter, NoMacros, TestButtons, About, Resetting,
        };
        // What ConfirmRestart does. Auth: plus its type, for the mode of the page below. Plug: plus its index
        enum class Change : uint8_t { Turbo, UsbPort, WebConfig, UpdateFirmware, Auth, Plug = Auth + _InputModeAuthType_ARRAYSIZE };

        // What a row has at its right end. None: its value, if it has one
        enum class Mark : uint8_t { None, On, Off, Chosen, Locked, Opens };

        // What choosing a row does. Open: its page
        enum class Action : uint8_t {
            Open, Back, SwitchTournament, ChooseProfile, ChoosePlug, SetOppositeDirs, SwitchWavedash, SwitchStickSet, ResetProfile,
            SwitchButtonViewer, SetScreenSleep, SetAuth, SwitchMacro, ResetEverything,
        };

        struct Row {
            const char* label;
            std::string value;
            Mark mark;
            const char* word; // what MB4 does here
            Action action;
            Page opens; // only for Open
            uint8_t id; // which one; the subject of the page it opens
            uint8_t icon;
        };
        struct Frame {
            Page page;
            uint8_t subject; // what the page is about, such as an axis or a color
            uint8_t cursor;
            uint8_t first; // the row at the top
            const char* title;
        };
        static constexpr uint8_t kMaxRows = 20; // there can be 20 Profiles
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
        void addRow(const char* label, const std::string& value, Mark mark, const char* word, Page opens, uint8_t id = 0,
            uint8_t icon = 0);
        void addRow(const char* label, const std::string& value, Mark mark, const char* word, Action action, uint8_t id = 0,
            uint8_t icon = 0);
        void addPage(const char* label, Page opens);
        template <typename Target> // a Page or an Action
        void addSwitch(const char* label, bool on, Target target, uint8_t id = 0, uint8_t icon = 0);
        void addChoice(const char* label, bool chosen, Action action, uint8_t id);
        bool isUsbNumber(uint8_t which);
        int numberValue(uint8_t which); // as saved
        std::string number(uint8_t which); // as shown
        void changeNumber(uint8_t which, int value);
        void drawNumberPoint(int x, int y, int radius, uint8_t which);
        uint32_t paintColor(); // the one the Colors page is on
        void nextColor(int step);
        void paint(uint64_t buttons);
        void paintAll();
        void savePaint();

        void chooseProfile(uint8_t index);
        void choosePlug(uint8_t index);
        void usePlug(uint8_t index);
        void setAuth(InputMode mode, uint8_t type);
        void save();
        void restart(System::BootMode mode);

        void fill(int x, int y, int width, int height, bool dark = false);
        void fillRounded(int x, int y, int width, int height);
        void outline(int x, int y, int width, int height);
        void picture(int x, int y, const uint8_t* bits, uint8_t width, uint8_t height, bool dark = false);
        void text(int x, int y, const std::string& text, bool dark = false, uint8_t scale = 1);
        void textAround(int x, int y, const std::string& text, uint8_t scale = 1); // x is the middle
        void drawSwitch(int x, int y, bool on, bool dark = false);
        void drawStick(int x, int y, int radius, int stickX, int stickY, int edge);
        void drawKeys(const uint8_t* first, const uint8_t* second, const uint8_t* third, const uint8_t* fourth,
            const char* word);
        void drawTitle();
        void drawIcons();
        void drawList();
        void drawNumber();
        void drawColors();
        void drawNotice(uint8_t icon, const std::vector<std::string>& lines, const char* word = "");

        Frame frames[kMaxDepth];
        uint8_t depth = 0;
        Row rows[kMaxRows];
        uint8_t rowCount = 0;
        int previousNumber = 0; // for Undo
        uint32_t savedColors[glyph::ButtonCount] = {};
        uint32_t previousColors[glyph::ButtonCount] = {}; // for pressing a button again
        uint64_t previousPresses = 0;
        uint32_t lastActionMs = 0;
        GpioAction lastAction = GpioAction::NONE;
        int repeats = 0; // of a held key
        bool leaving = false;
};

#endif
