#ifndef _GAMECUBE_DRIVER_H_
#define _GAMECUBE_DRIVER_H_

#include "BoardConfig.h"
#include "gpdriver.h"

// The data line of a GameCube, Wii or adapter; -1 on a board without one
#ifndef CONSOLE_JOYBUS_DATA_PIN
#define CONSOLE_JOYBUS_DATA_PIN -1
#endif

// Answers a console on the data line, with USB off. An interrupt sends the
// newest report, so a reply never waits for the main loop.
class GameCubeDriver : public GPDriver {
public:
    // The next restart uses this driver whether there is a console or not. The
    // one after that, or plugging in again, listens as usual.
    static void useAfterRestart();

    // Listens for a console. If there is one it is answered from here on.
    static bool detect();

    // For a console that starts after that. The main loop calls it in the USB
    // modes, where the line is still answered until a USB host is found. True
    // once, when there is a console.
    static bool detectLate();

    virtual void initialize();
    virtual bool process(Gamepad * gamepad);
    virtual void initializeAux() {}
    virtual void processAux() {}
    virtual uint16_t GetJoystickMidValue() { return GAMEPAD_JOYSTICK_MID; }
    virtual USBListener * get_usb_auth_listener() { return nullptr; }

    // USB is off in this mode
    virtual uint16_t get_report(uint8_t report_id, hid_report_type_t report_type, uint8_t *buffer, uint16_t reqlen) { return 0; }
    virtual void set_report(uint8_t report_id, hid_report_type_t report_type, uint8_t const *buffer, uint16_t bufsize) {}
    virtual bool vendor_control_xfer_cb(uint8_t rhport, uint8_t stage, tusb_control_request_t const *request) { return false; }
    virtual const uint16_t * get_descriptor_string_cb(uint8_t index, uint16_t langid) { return nullptr; }
    virtual const uint8_t * get_descriptor_device_cb() { return nullptr; }
    virtual const uint8_t * get_hid_descriptor_report_cb(uint8_t itf) { return nullptr; }
    virtual const uint8_t * get_descriptor_configuration_cb(uint8_t index) { return nullptr; }
    virtual const uint8_t * get_descriptor_device_qualifier_cb() { return nullptr; }
};

#endif
