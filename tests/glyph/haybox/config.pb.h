// Stands in for the protobuf header HayBox generates. Only what its modes use;
// the numbers are this file's own, apart from Button, which is a bit index + 1.
#pragma once
#include <stddef.h>
#include <stdint.h>

enum Button { BTN_UNSPECIFIED = 0, BTN_LF1 = 1, BTN_LF2, BTN_LF3, BTN_RF4 = 20, BTN_RT2 = 42, BTN_RT3, BTN_RT4, BTN_RT5 };
enum SocdType { SOCD_UNSPECIFIED, SOCD_NEUTRAL, SOCD_2IP, SOCD_2IP_NO_REAC, SOCD_DIR1_PRIORITY, SOCD_DIR2_PRIORITY };
enum CommunicationBackendId { COMMS_BACKEND_UNSPECIFIED };
enum DigitalOutput {
    GP_UNSPECIFIED, GP_A, GP_B, GP_X, GP_Y, GP_LB, GP_RB, GP_LT, GP_RT, GP_START, GP_SELECT, GP_HOME, GP_CAPTURE,
    GP_DPAD_UP, GP_DPAD_DOWN, GP_DPAD_LEFT, GP_DPAD_RIGHT, GP_LSTICK_CLICK, GP_RSTICK_CLICK,
};
enum AnalogAxis { AXIS_LSTICK_X, AXIS_LSTICK_Y, AXIS_RSTICK_X, AXIS_RSTICK_Y, AXIS_LTRIGGER, AXIS_RTRIGGER };

struct SocdPair { Button button_dir1, button_dir2; SocdType socd_type; };
struct ButtonRemap { Button physical_button, activates; };
struct GameModeConfig {
    size_t socd_pairs_count;
    SocdPair socd_pairs[10];
    size_t button_remapping_count;
    ButtonRemap button_remapping[1];
};
struct Coords { uint8_t x, y; };
struct MeleeOptions { bool crouch_walk_os, disable_ledgedash_socd_override, has_custom_airdodge; Coords custom_airdodge; };
struct ProjectMOptions { bool true_z_press, disable_ledgedash_socd_override, has_custom_airdodge; Coords custom_airdodge; };
