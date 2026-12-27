/*
 * Glyph MK6 board definition for GP2040-CE.
 *
 * The button matrix is scanned by the GlyphInput addon, so the matrix,
 * OLED, LED, and console pins are reserved from GP2040's normal
 * one-GPIO-per-button mapper.
 */

#ifndef GLYPH_MK6_BOARD_CONFIG_H_
#define GLYPH_MK6_BOARD_CONFIG_H_

#include "enums.pb.h"
#include "class/hid/hid.h"

#define BOARD_CONFIG_LABEL "Glyph MK6"

// Glyph hardware pins owned by addons/platform code.
#define GPIO_PIN_02 GpioAction::ASSIGNED_TO_ADDON // OLED SDA
#define GPIO_PIN_03 GpioAction::ASSIGNED_TO_ADDON // OLED SCL
#define GPIO_PIN_04 GpioAction::ASSIGNED_TO_ADDON // USB host D+
#define GPIO_PIN_05 GpioAction::ASSIGNED_TO_ADDON // USB host D-
#define GPIO_PIN_08 GpioAction::ASSIGNED_TO_ADDON // Joybus/NES data
#define GPIO_PIN_09 GpioAction::ASSIGNED_TO_ADDON // NES clock
#define GPIO_PIN_10 GpioAction::ASSIGNED_TO_ADDON // NES latch
#define GPIO_PIN_11 GpioAction::ASSIGNED_TO_ADDON // RGB LEDs

#define GPIO_PIN_12 GpioAction::ASSIGNED_TO_ADDON // Matrix col 3
#define GPIO_PIN_13 GpioAction::ASSIGNED_TO_ADDON // Matrix col 2
#define GPIO_PIN_14 GpioAction::ASSIGNED_TO_ADDON // Matrix col 1
#define GPIO_PIN_15 GpioAction::ASSIGNED_TO_ADDON // Matrix col 0
#define GPIO_PIN_16 GpioAction::ASSIGNED_TO_ADDON // Matrix col 4
#define GPIO_PIN_17 GpioAction::ASSIGNED_TO_ADDON // Matrix col 5
#define GPIO_PIN_18 GpioAction::ASSIGNED_TO_ADDON // Matrix col 9
#define GPIO_PIN_19 GpioAction::ASSIGNED_TO_ADDON // Matrix col 8
#define GPIO_PIN_20 GpioAction::ASSIGNED_TO_ADDON // Matrix col 7
#define GPIO_PIN_21 GpioAction::ASSIGNED_TO_ADDON // Matrix col 6
#define GPIO_PIN_22 GpioAction::ASSIGNED_TO_ADDON // Matrix col 10
#define GPIO_PIN_23 GpioAction::ASSIGNED_TO_ADDON // Matrix row 3
#define GPIO_PIN_24 GpioAction::ASSIGNED_TO_ADDON // Matrix row 2
#define GPIO_PIN_25 GpioAction::ASSIGNED_TO_ADDON // Matrix row 1
#define GPIO_PIN_26 GpioAction::ASSIGNED_TO_ADDON // Matrix row 0

// Nothing is connected to these. GlyphInput presses them for turbo and macros.
#define GPIO_PIN_00 GpioAction::BUTTON_PRESS_TURBO
#define GPIO_PIN_01 GpioAction::BUTTON_PRESS_MACRO_1
#define GPIO_PIN_06 GpioAction::BUTTON_PRESS_MACRO_2
#define GPIO_PIN_07 GpioAction::BUTTON_PRESS_MACRO_3
#define GPIO_PIN_27 GpioAction::BUTTON_PRESS_MACRO_4
#define GPIO_PIN_28 GpioAction::BUTTON_PRESS_MACRO_5
#define GPIO_PIN_29 GpioAction::BUTTON_PRESS_MACRO_6

#define BOARD_LED_PIN -1 // a Pico's own light is on pin 25, which is a matrix row here

#define TURBO_ENABLED 1
#define DEFAULT_SOCD_MODE SOCD_MODE_BYPASS // each Profile cleans its own directions

// A button held by accident while plugging in must not change the Input Mode. The menu and the web config do that.
#define DEFAULT_INPUT_MODE_B1 -1
#define DEFAULT_INPUT_MODE_B3 -1
#define DEFAULT_INPUT_MODE_B4 -1
#define DEFAULT_INPUT_MODE_R2 -1

// Keyboard fallback. GlyphInput is responsible for gamepad input.
#define KEY_DPAD_UP     HID_KEY_ARROW_UP
#define KEY_DPAD_DOWN   HID_KEY_ARROW_DOWN
#define KEY_DPAD_RIGHT  HID_KEY_ARROW_RIGHT
#define KEY_DPAD_LEFT   HID_KEY_ARROW_LEFT
#define KEY_BUTTON_B1   HID_KEY_Z
#define KEY_BUTTON_B2   HID_KEY_X
#define KEY_BUTTON_R2   HID_KEY_C
#define KEY_BUTTON_L2   HID_KEY_V
#define KEY_BUTTON_B3   HID_KEY_A
#define KEY_BUTTON_B4   HID_KEY_S
#define KEY_BUTTON_R1   HID_KEY_D
#define KEY_BUTTON_L1   HID_KEY_F
#define KEY_BUTTON_S1   HID_KEY_5
#define KEY_BUTTON_S2   HID_KEY_1
#define KEY_BUTTON_L3   HID_KEY_EQUAL
#define KEY_BUTTON_R3   HID_KEY_MINUS
#define KEY_BUTTON_A1   HID_KEY_9
#define KEY_BUTTON_A2   HID_KEY_F2
#define KEY_BUTTON_FN   -1

#define BOARD_LEDS_PIN 11
#define LED_BRIGHTNESS_MAXIMUM 128
#define LED_FORMAT LED_FORMAT_GRB
#define LEDS_PER_PIXEL 1
// Two LEDs under each button and four under LT1 and RT1, in the order of the
// official firmware's neopixel_definitions.hpp. The places are its
// button_positions.hpp divided by 4. The buttons are not on pins of their own.
#define NO_PIN 0xFF
#define GLYPH_LIGHT LightType::LightType_ActionButton, LightInputSource::LightInputSource_GPIO
#define LIGHT_DATA_NAME_DEFAULT "Glyph MK6"
#define LIGHT_DATA_SIZE_DEFAULT 36
#define LIGHT_DATA_DEFAULT \
    /* first LED, LEDs, X, Y */ \
     0, 2,  0,  1, NO_PIN, GLYPH_LIGHT, /* MB1  */ \
     2, 2,  0,  7, NO_PIN, GLYPH_LIGHT, /* LF4  */ \
     4, 2,  2,  6, NO_PIN, GLYPH_LIGHT, /* LF3  */ \
     6, 2,  4,  8, NO_PIN, GLYPH_LIGHT, /* LF5  */ \
     8, 2,  5,  6, NO_PIN, GLYPH_LIGHT, /* LF2  */ \
    10, 2,  7,  7, NO_PIN, GLYPH_LIGHT, /* LF1  */ \
    12, 2,  7,  4, NO_PIN, GLYPH_LIGHT, /* LF8  */ \
    14, 2, 10,  5, NO_PIN, GLYPH_LIGHT, /* LF7  */ \
    16, 2, 12,  6, NO_PIN, GLYPH_LIGHT, /* LF6  */ \
    18, 2, 14,  5, NO_PIN, GLYPH_LIGHT, /* RF13 */ \
    20, 2, 17,  4, NO_PIN, GLYPH_LIGHT, /* RF14 */ \
    22, 2, 20,  4, NO_PIN, GLYPH_LIGHT, /* RF15 */ \
    24, 2, 22,  4, NO_PIN, GLYPH_LIGHT, /* RF5  */ \
    26, 2, 24,  3, NO_PIN, GLYPH_LIGHT, /* RF6  */ \
    28, 2, 26,  4, NO_PIN, GLYPH_LIGHT, /* RF7  */ \
    30, 2, 29,  5, NO_PIN, GLYPH_LIGHT, /* RF8  */ \
    32, 2, 29,  7, NO_PIN, GLYPH_LIGHT, /* RF4  */ \
    34, 2, 26,  6, NO_PIN, GLYPH_LIGHT, /* RF3  */ \
    36, 2, 24,  6, NO_PIN, GLYPH_LIGHT, /* RF2  */ \
    38, 2, 24,  8, NO_PIN, GLYPH_LIGHT, /* RF9  */ \
    40, 2, 22,  7, NO_PIN, GLYPH_LIGHT, /* RF1  */ \
    42, 2, 20,  6, NO_PIN, GLYPH_LIGHT, /* RF12 */ \
    44, 2, 17,  6, NO_PIN, GLYPH_LIGHT, /* RF11 */ \
    46, 2, 16,  9, NO_PIN, GLYPH_LIGHT, /* RF16 */ \
    48, 2, 14,  8, NO_PIN, GLYPH_LIGHT, /* RF10 */ \
    50, 2, 19, 12, NO_PIN, GLYPH_LIGHT, /* RT3  */ \
    52, 2, 21, 10, NO_PIN, GLYPH_LIGHT, /* RT4  */ \
    54, 2, 23, 12, NO_PIN, GLYPH_LIGHT, /* RT5  */ \
    56, 4, 21, 13, NO_PIN, GLYPH_LIGHT, /* RT1  */ \
    60, 2, 19, 14, NO_PIN, GLYPH_LIGHT, /* RT2  */ \
    62, 2, 13, 12, NO_PIN, GLYPH_LIGHT, /* LT6  */ \
    64, 2, 10, 12, NO_PIN, GLYPH_LIGHT, /* LT3  */ \
    66, 2,  8, 10, NO_PIN, GLYPH_LIGHT, /* LT4  */ \
    68, 2,  6, 12, NO_PIN, GLYPH_LIGHT, /* LT5  */ \
    70, 4,  8, 13, NO_PIN, GLYPH_LIGHT, /* LT1  */ \
    74, 2, 10, 14, NO_PIN, GLYPH_LIGHT /* LT2  */

// Buttons without a color of their own stay dark until an animation is chosen
#define LEDS_PROFILE0_BASE_ANIMATION_INDEX AnimationNonPressedEffects::AnimationNonPressedEffects_EFFECT_STATIC_COLOR
#define LEDS_PROFILE0_CASE_ANIMATION_INDEX AnimationNonPressedEffects::AnimationNonPressedEffects_EFFECT_STATIC_COLOR

#define HAS_I2C_DISPLAY 1
#undef I2C1_ENABLED
#undef I2C1_PIN_SDA
#undef I2C1_PIN_SCL
#define I2C1_ENABLED 1
#define I2C1_PIN_SDA 2
#define I2C1_PIN_SCL 3
#define DISPLAY_I2C_BLOCK i2c1
#define DISPLAY_I2C_ADDR 0x3C
#define DISPLAY_SIZE GPGFX_DisplaySize::SIZE_128x64
#define BUTTON_LAYOUT BUTTON_LAYOUT_BOARD_DEFINED_A
#define BUTTON_LAYOUT_RIGHT BUTTON_LAYOUT_BOARD_DEFINED_B

#define USB_PERIPHERAL_ENABLED 0
#define USB_PERIPHERAL_PIN_DPLUS 4
#define USB_PERIPHERAL_PIN_ORDER 0
#define CONSOLE_JOYBUS_DATA_PIN 8
#define GAMEPAD_USB_HOST_ENABLED 0
// Does nothing until the USB port is on. Choosing the console turns it on.
#define DEFAULT_PS4AUTHENTICATION_TYPE INPUT_MODE_AUTH_TYPE_USB
#define DEFAULT_PS5AUTHENTICATION_TYPE INPUT_MODE_AUTH_TYPE_USB

#define GLYPH_MATRIX_INPUT_ENABLED 1

#endif
