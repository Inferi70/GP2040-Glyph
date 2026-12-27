# GP2040-CE for the Glyph

[GP2040-CE](https://github.com/OpenStickCommunity/GP2040-CE) with everything a Glyph MK6 needs: GameCube and Wii output, Modifiers with their own stick values, Melee tournament rules, and a menu and web pages made for its buttons.

> **Beta.** It passes its tests on a PC and in an emulator, but it has not been confirmed on every console yet. Save a backup of your settings before you update.

## What is different from GP2040-CE

|  | GP2040-CE | This firmware |
| --- | --- | --- |
| Glyph MK6 | No board for it | All 42 buttons, the screen and the lights |
| GameCube and Wii | No | Yes, found by itself when you plug in |
| Profiles | Up to 6, with a button layout each | Up to 20, each with a game, buttons, stick values, opposite directions and colors |
| Games | – | Ready-made Profiles for Melee, Brawl / Project M, Ultimate, Rivals, Rivals 2, Smash 64 and fighting games |
| ModX and ModY | Tilt add-on: two amounts, for all games | An angle for each direction, also with A, B, C buttons or shield held |
| Stick values | – | One list for GameCube, and one for USB that uses each console's full stick range |
| Melee tournament rules | – | A Tournament switch that follows CarVac's HayBox 23.1. The Genesis rules allow HayBox 23.0 and newer |
| Light and mid shield | – | Yes |
| Opposite directions (SOCD) | A mode for each profile, or your own for up/down and left/right | The same choices, set separately for the stick, C-stick and D-pad |
| On-screen menu | Mini Menu | Made for the Glyph, with pictures of its buttons |
| Web page for buttons | By chip pin | Click a button on a picture of the Glyph |
| Settings when power is lost during a save | Can be lost | A second copy keeps them |

Everything else is GP2040-CE: PC, Switch, Switch 2, PlayStation and Xbox modes, turbo, macros, light animations and the USB port. Some consoles need an authentication device, [as with GP2040-CE](https://gp2040-ce.info/faq/faq-console-compatibility).

Tournament uses the same values and rules as HayBox 23.1, but it is slightly faster: on average, a button is sent about 0.25 ms sooner, and the stick arrives about 0.5 ms sooner. No tournament has approved this firmware. Ask the organizers before you use it at an event.

## On the Glyph's screen

![Nine screens of the Glyph: playing, main menu, Profile, Plug Into, Tournament, Stick Values, Colors, Test Buttons and Tools](configs/GlyphMK6/assets/menus.png)

Hold MB1, the top left button, for half a second to open the menu.

## In the web config

![GP2040-CE's pin mapping page beside this firmware's Button Layout, Stick Values and Colors pages](configs/GlyphMK6/assets/web-config.png)

Choose Tools > Web Config in the menu, or hold MB7 while you plug the Glyph into a PC. Then open [http://192.168.7.1](http://192.168.7.1).

## Update a Glyph

1. Download the `.uf2` file from the [releases page](https://github.com/Inferi70/GP-2040-Glyph/releases).
2. Save a backup in the web config, under Configuration > Data Backup and Restoration.
3. Choose Tools > Update Firmware in the menu. The Glyph shows up on your PC as a drive.
4. Copy the `.uf2` file onto that drive. The Glyph restarts by itself.

If the menu does not open, hold Select, Start and D-pad up while you plug the Glyph into a PC. In the Melee Profile, those are MB6, MB7 and LT6. D-pad up is RF8 for Brawl, Ultimate and both Rivals, LT6 for Smash 64, and LT1 for FGC and Split FGC.

## Build it

You need the same tools as for GP2040-CE, listed under [Building](#building). Python must be 3.9 to 3.13: a package that the build needs does not install on 3.14.

```bash
git clone https://github.com/Inferi70/GP-2040-Glyph.git
cd GP-2040-Glyph
export GP2040_BOARDCONFIG=GlyphMK6
cmake -B build
cmake --build build --parallel 8
```

## Credits and licence

This firmware as a whole is under the [GPL-3.0](LICENSE). The code that comes from GP2040-CE is also under its [MIT licence](LICENSE.MIT). Besides GP2040-CE, it uses the work of:

- [HayBox](https://github.com/JonnyHaystack/HayBox) by Jonathan Haylett (GPL-3.0): stick values and button layouts, in `src/glyph/profiles.cpp`
- [CarVac's HayBox](https://github.com/CarVac/HayBox) (GPL-3.0): the Melee tournament rules, ported in `src/glyph/melee_ruleset.cpp`, and the Melee stick values
- [FW-Glyph](https://github.com/LimitLabs/FW-Glyph) by Limit Labs (GPL-3.0): the wiring of the Glyph's buttons, and the Rivals 2 values of the official firmware
- [joybus-pio](https://github.com/JonnyHaystack/joybus-pio) by Jonathan Haylett ([LGPL-3.0](LICENSE.LGPL)): the program that talks to a GameCube, in `src/drivers/gamecube/joybus.pio`

---

The rest of this page is GP2040-CE's own README.

<p align="center">
  <a href="https://gp2040-ce.info">
    <img alt="GP2040-CE" src="https://raw.githubusercontent.com/OpenStickCommunity/Site/main/docs/assets/images/gp2040-ce-logo.png" />
  </a>
</p>

<p align="center">
  Open source gamepad firmware for the RP2040 and RP2350
</p>

<p align="center">
  <a href="LICENSE.MIT"><img alt="License: MIT" src="https://img.shields.io/github/license/OpenStickCommunity/GP2040-CE" /></a>
  <a href="https://github.com/OpenStickCommunity/GP2040-CE/actions/workflows/cmake.yml"><img alt="Build status" src="https://img.shields.io/github/actions/workflow/status/OpenStickCommunity/GP2040-CE/cmake.yml" /></a>
  <a href="https://github.com/OpenStickCommunity/GP2040-CE/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/OpenStickCommunity/GP2040-CE" /></a>
  <br />
  <img alt="inputlag.science: 0.86 ms" src="https://img.shields.io/badge/inputlag.science-0.86%20ms-blue" />
  <img alt="MiSTer latency: 0.765 ms" src="https://img.shields.io/badge/MiSTer%20latency-0.765%20ms-blue" />
</p>

---

## What is GP2040-CE?

GP2040-CE (Community Edition) is open source firmware for game controllers. It reads your buttons and sends them to your PC or console in the format it expects. It runs on boards with an RP2040 or RP2350 chip, such as the Raspberry Pi Pico and Pico 2.

It works with PC, Nintendo Switch and Switch 2, PlayStation 3, 4 and 5, Xbox 360, Xbox One and Xbox Series, the original Xbox, Steam Deck, MiSTer, Android and many mini and classic consoles.

All of the source code is right here, so anyone can read it, build it themselves or change it however they like.

Use it as is or make it your own via the built-in [Web Configurator](https://gp2040-ce.info/web-configurator). It runs on the controller and opens in your browser over the USB cable, so there is nothing to install and no internet connection is needed. Your settings stay on the controller and we do not collect any information.

---

## Free and made by the community

GP2040-CE is completely free. There is nothing to buy, no paid features and no Patreon or subscriptions. Backers do not get early access and nothing is locked away. Every feature and every release is out in the open for everyone at the same time.

We work on GP2040-CE because we love it. Every firmware feature and fix comes from people giving their own time for free. We want everyone to have access to the best firmware possible, with the most features, at absolutely no cost. From the budget build made from scrap parts to the no-limits AFS build, we hope everyone can enjoy a little more with GP2040-CE.

The project started as [GP2040](https://github.com/FeralAI/GP2040) by FeralAI and grew into a community project. The project, its GitHub repositories and its website are currently owned by Lucipher, TheTrain and Fortinbra but GP2040-CE is actively maintained and shaped by hundreds of contributors and members of the community from all over the world.

Come and say hello on our [Discord server](https://discord.gg/k2pxhke7q8)!

---

## Documentation and Links

Full documentation can be found at **[gp2040-ce.info](https://gp2040-ce.info)**.

[Get Started](https://gp2040-ce.info/introduction) | [Downloads](https://gp2040-ce.info/downloads) | [Installation](https://gp2040-ce.info/installation) | [Web Configurator](https://gp2040-ce.info/web-configurator) | [Controller Building](https://gp2040-ce.info/controller-build/wiring) | [Console Compatibility](https://gp2040-ce.info/faq/faq-console-compatibility) | [Troubleshooting](https://gp2040-ce.info/faq/faq-troubleshooting) | [Contributing](https://gp2040-ce.info/development/contribution-guide) | [Discord](https://discord.gg/k2pxhke7q8)

---

## Features

These are the main things GP2040-CE can do. The links go to the site, where you can read how each one works and how to set it up.

- [18 input modes](https://gp2040-ce.info/#works-with-your-system), including XInput, Generic HID, Keyboard, Nintendo Switch and Switch 2, PS3, PS4, PS5, Xbox One, Original Xbox and mini consoles.
- [Built-in Web Configurator](https://gp2040-ce.info/web-configurator) in nine languages, with nothing to download.
- Average input latency of 0.76 ms in XInput and 0.88 ms in PS5 mode (v0.8.0).
- [Ready-made firmware](https://gp2040-ce.info/downloads) for more than 90 boards and controllers.
- [USB host port](https://gp2040-ce.info/controller-build/usb-host) for [console authentication devices](https://gp2040-ce.info/faq/faq-console-compatibility), [keyboards and mice](https://gp2040-ce.info/add-ons/keyboard-mouse-host) and [other controllers](https://gp2040-ce.info/add-ons/gamepad-usb-host).
- [SOCD cleaning](https://gp2040-ce.info/socd-cleaning): Up Priority, Neutral, Last Win, First Win and Off, plus your own custom modes.
- [D-pad modes](https://gp2040-ce.info/direction-modes) that send the directions as the D-pad, left stick or right stick.
- Up to six [profiles](https://gp2040-ce.info/web-configurator/gpio-pin-mapping), each with its own button layout.
- [Hotkeys](https://gp2040-ce.info/hotkeys), [macros](https://gp2040-ce.info/web-configurator/macros), [turbo](https://gp2040-ce.info/add-ons/turbo) and [Focus Mode](https://gp2040-ce.info/add-ons/focus-mode).
- [Tilt](https://gp2040-ce.info/add-ons/tilt-input), [dual directional input](https://gp2040-ce.info/add-ons/dual-direction-input) and [input reverse](https://gp2040-ce.info/add-ons/input-reverse).
- [Hall effect buttons](https://gp2040-ce.info/add-ons/hall-effect-trigger) with adjustable actuation and Rapid Trigger.
- [Analog sticks](https://gp2040-ce.info/add-ons/analog), [rotary encoders](https://gp2040-ce.info/add-ons/rotary-encoders) and [I/O expanders](https://gp2040-ce.info/add-ons/pcf8575-io-expander).
- [Wii extension](https://gp2040-ce.info/add-ons/wii-extensions), [NES and SNES](https://gp2040-ce.info/add-ons/snes-input) and [PC Engine/TurboGrafx-16](https://gp2040-ce.info/add-ons/tg16-input) controller support.
- [RGB LEDs](https://gp2040-ce.info/rgb-leds) for buttons and cases, with LED profiles, animations and player lights.
- [Reactive LEDs](https://gp2040-ce.info/add-ons/reactive-led), and [Host Lighting](https://gp2040-ce.info/add-ons/host-lighting) to control your LEDs from a PC.
- [128x64 I2C displays](https://gp2040-ce.info/web-configurator/display-configuration) (SSD1306, SSD1309, SH1106 and SH1107) with button layouts, input history, custom splash screens and the [Mini Menu](https://gp2040-ce.info/mini-menu).
- [Rumble motors](https://gp2040-ce.info/add-ons/drv8833-rumble) and a [buzzer speaker](https://gp2040-ce.info/add-ons/buzzer-speaker).

And so much more!

See [all of the add-ons](https://gp2040-ce.info/add-ons) or have a look around [the site](https://gp2040-ce.info).

---

## Performance

Input latency is tested with the method described on [inputlag.science](https://inputlag.science/controller/methodology), at the firmware's default polling rate of 1000 Hz (1 ms). See [Latency Testing](https://gp2040-ce.info/faq/latency-testing) for how we test and how to run the same tests yourself.

| Version | Mode    | Poll Rate | Min     | Max     | Avg     | Stdev   | % on time | %1f skip | %2f skip |
| ------- | ------- | --------- | ------- | ------- | ------- | ------- | --------- | -------- | -------- |
| v0.8.0  | Xinput  | 1 ms      | 0.45 ms | 1.28 ms | 0.76 ms | 0.24 ms | 98.49%    | 1.51%    | 0%       |
| v0.8.0  | Switch  | 1 ms      | 0.41 ms | 1.23 ms | 0.72 ms | 0.24 ms | 98.53%    | 1.47%    | 0%       |
| v0.8.0  | HID USB | 1 ms      | 0.42 ms | 1.24 ms | 0.72 ms | 0.24 ms | 98.53%    | 1.47%    | 0%       |
| v0.8.0  | PS3     | 1 ms      | 0.51 ms | 1.32 ms | 0.82 ms | 0.24 ms | 98.37%    | 1.63%    | 0%       |
| v0.8.0  | PS4     | 1 ms      | 0.55 ms | 2.23 ms | 0.87 ms | 0.27 ms | 98.28%    | 1.72%    | 0%       |
| v0.8.0  | PS5     | 1 ms      | 0.55 ms | 2.26 ms | 0.88 ms | 0.27 ms | 98.26%    | 1.74%    | 0%       |

Full results are in the [v0.8.0 spreadsheet](https://github.com/OpenStickCommunity/Site/raw/main/latency_testing/GP2040-CE_Firmware_Latency_Test_Results_v0.8.0.xlsx). Results for earlier versions are in the [`latency_testing`](https://github.com/OpenStickCommunity/Site/tree/main/latency_testing) folder of the site repository.

---

## Building

GP2040-CE is a C++ project built with CMake. You need the [Pico SDK](https://github.com/raspberrypi/pico-sdk) 2.3.1 or later with `PICO_SDK_PATH` set to its folder, the Arm GNU toolchain, Python 3 and Node.js.

```bash
git clone https://github.com/OpenStickCommunity/GP2040-CE.git
cd GP2040-CE
export GP2040_BOARDCONFIG=Pico
cmake -B build
cmake --build build --parallel 8
```

Set `GP2040_BOARDCONFIG` to the name of any folder in [`configs`](configs). The `.uf2` file is saved in the `build` folder.

See [Build Environment](https://gp2040-ce.info/development/build-environment) and [Compile Firmware](https://gp2040-ce.info/development/compile-firmware) for full steps on Windows, Linux and macOS.

---

## Support

If something isn't working, start with [Troubleshooting](https://gp2040-ce.info/faq/faq-troubleshooting).

Still can't find what you need? If you bought your controller or device from a maker or seller, please reach out to them first before asking the community.

If you would like to discuss features, issues or anything else related to GP2040-CE, [create an issue](https://github.com/OpenStickCommunity/GP2040-CE/issues/new/choose) or join the [OpenStick Discord](https://discord.gg/k2pxhke7q8).

---

## Contributing

Want to help improve GP2040-CE? There are a bunch of ways to contribute!

### Community Participation

Have an idea for a cool new feature or just want to discuss some technical details with the developers? Join the [OpenStick Discord](https://discord.gg/k2pxhke7q8) to participate in our active and ever-growing community!

You don't need any technical knowledge to take part. We also love to talk about controllers, video games and all the unique things people do with the GP2040-CE firmware.

### Pull Requests

Pull requests are welcome and encouraged for enhancements, bug fixes and documentation updates. Please read [How to Contribute](https://gp2040-ce.info/development/contribution-guide) first, as it covers our pull request rules and code style.

There are also guides for [adding a board](https://gp2040-ce.info/development/board-configuration) and [writing an add-on](https://gp2040-ce.info/development/add-on-basics). The documentation lives in the [Site repository](https://github.com/OpenStickCommunity/Site).

---

## Acknowledgements

- [FeralAI](https://github.com/FeralAI) for building [GP2040](https://github.com/FeralAI/GP2040) and laying the foundation for this community project
- Ha Thach's excellent [TinyUSB library](https://github.com/hathach/tinyusb) examples
- fluffymadness's [tinyusb-xinput](https://github.com/fluffymadness/tinyusb-xinput) sample
- Kevin Boone's [blog post on using RP2040 flash memory as emulated EEPROM](https://kevinboone.me/picoflash.html)
- [bitbank2](https://github.com/bitbank2) for the [OneBitDisplay](https://github.com/bitbank2/OneBitDisplay) and [BitBang_I2C](https://github.com/bitbank2/BitBang_I2C) libraries, which were ported for use with the Pico SDK
- [arntsonl](https://github.com/arntsonl) for the amazing cleanup and feature additions that brought us to v0.5.0
- [alirin222](https://github.com/alirin222) for the awesome turbo code ([@alirin222](https://twitter.com/alirin222) on Twitter)
- [deeebug](https://github.com/deeebug) for improvements to the web-UI and fixing the PS3 home button issue
- [TheTrain](https://github.com/TheTrainGoes/GP2040-Projects) and [Fortinbra](https://github.com/Fortinbra) for helping keep our community chugging along
- [PassingLink](https://github.com/passinglink/passinglink) for the technical details and code for PS4 implementation
- [Youssef Habchi](https://youssef-habchi.com/) for allowing us to purchase a license to use Road Rage font for the project
- [tamanegitaro](https://github.com/tamanegitaro/) and [alirin222](https://github.com/alirin222) for the basis of the mini/classic controller work
- [Ryzee119](https://github.com/Ryzee119) for the wonderful [ogx360_t4](https://github.com/Ryzee119/ogx360_t4/) and xid_driver library for Original Xbox support
- [Santroller](https://github.com/Santroller/Santroller) and [GIMX](https://github.com/matlo/GIMX) for technical examples of Xbox One authentication using pass-through
- [Santroller](https://github.com/Santroller/Santroller) for the code necessary to have Xbox 360 run without a dongle
- [Dycool](https://github.com/Dycool)'s [NS-PC-Control](https://github.com/Dycool/NS-PC-Control) for the technical details on wired Joy-Con, NES and Famicom controller identities
- [PVS-Studio](https://pvs-studio.com/en/pvs-studio/?utm_source=website&utm_medium=github&utm_campaign=open_source) for static code analysis
