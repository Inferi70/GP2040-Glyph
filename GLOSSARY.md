# Glyph

Firmware for the Glyph controller, built on GP2040-CE. These terms cover how button presses become legal game inputs.

## Language

**Profile**:
A named layout with its stick values and options, such as Melee or Ultimate.
_Avoid_: Mode, game mode

**Input Mode**:
The kind of controller the Glyph presents itself as, such as XInput or GameCube.
_Avoid_: Backend, output mode

**Ruleset**:
A set of limits on what a Profile may output, taken from a published competitive standard.
_Avoid_: Nerfs, limits, Melee mode

**Tournament**:
The switch that makes the Glyph enforce the Ruleset for the current Profile.
_Avoid_: Tournament mode, legal mode

**Stick List**:
One of a Profile's two sets of stick values. The GameCube list has the distances that a GameCube gets, 0 to 127. The USB list has percentages of full tilt, which every other Input Mode turns into the steps of its own controller. Tournament and Rivals 2's Official set use GameCube values everywhere.
_Avoid_: Console values, scale

**Modifier Profile**:
An editable set of stick coordinates used while a modifier button is held.
_Avoid_: Mod, angle set
