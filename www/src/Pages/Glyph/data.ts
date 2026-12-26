import { InputMode, SwitchProControllerType } from '@proto/enums';

import { BUTTONS as UPSTREAM } from '../../Data/Buttons';
import { INPUT_MODE_OPTIONS } from '../../Data/InputBootModes';
import {
	SWITCH2_PRO_IDENTITIES,
	SWITCH_PRO_CONTROLLER_TYPES,
} from '../SettingsPage';

// Everything here must match headers/glyph/profiles.h. The names of the
// functions, games and so on are in Locales/en/Glyph.jsx, in the same order.

export type GlyphProfile = {
	name: string;
	game: number;
	tournament: boolean;
	lastInputMode: number;
	lastInputType: number;
	analogTriggers: boolean;
	wavedash: number;
	rivals2Sticks: number;
	buttons: number[]; // a function for each button
	socd: number[];
	sticks: number[]; // for the GameCube, 0 to 127
	usbSticks: number[]; // the same list for USB, 0 to 65535, which is full tilt
	palette: number[]; // red, green and blue of 16 colors
	buttonColors: number[]; // two buttons to a byte, the first in the low half
};

export type GlyphSettings = {
	activeProfile: number;
	buttonViewer: boolean;
	profiles: GlyphProfile[];
};

export const MAX_PROFILES = 20;
export const NAME_LENGTH = 16;
export const MELEE = 0;
export const RIVALS2 = 4;

const count = (length: number, name: (i: number) => string) =>
	Array.from({ length }, (_, i) => name(i + 1));

export const BUTTONS = [
	...count(8, (i) => `LF${i}`),
	...count(16, (i) => `RF${i}`),
	...count(6, (i) => `LT${i}`),
	...count(5, (i) => `RT${i}`),
	...count(7, (i) => `MB${i}`),
];
export const MB1 = BUTTONS.indexOf('MB1'); // the last one with a light

// Center of each button in the order of BUTTONS, on a picture 128 wide.
// Measured on a photo of a Glyph. The emulator's window reads them from here.
export const SPOTS = [
	[35.4, 27.9],
	[25.8, 23.5],
	[15.4, 24.7],
	[6, 30.5],
	[24.3, 32.8],
	[53.6, 25.9],
	[44.9, 20],
	[35, 18], // prettier-ignore
	[92.6, 27.9],
	[102.2, 23.5],
	[112.6, 24.7],
	[122, 30.5],
	[93, 18],
	[102.3, 13.4],
	[112.6, 14.6],
	[122.1, 20.4], // prettier-ignore
	[101.4, 33.5],
	[62.2, 30.9],
	[71.8, 26.5],
	[82.2, 26.5],
	[62.3, 20.9],
	[71.8, 16.5],
	[82.3, 16.6],
	[70.8, 36.3], // prettier-ignore
	[38, 52.3],
	[45.7, 57.7],
	[46.5, 48.4],
	[38.7, 43.1],
	[30.4, 47],
	[57.9, 50.2], // prettier-ignore
	[90, 52.3],
	[82.3, 57.7],
	[81.5, 48.4],
	[89.3, 43.1],
	[97.6, 47], // prettier-ignore
	[6, 4],
	[16, 4],
	[26, 4],
	[36, 4],
	[46, 4],
	[56, 4],
	[66, 4], // prettier-ignore
];

export const FN = 45;
export const TURBO = 46;
export const FUNCTION_GROUPS = {
	buttons: [1, 2, 3, 4, 5, 6, 7, 8, 10, 9, 13, 14],
	leftStick: [33, 34, 35, 36],
	cStick: [37, 38, 39, 40],
	dpad: [29, 30, 31, 32],
	modifiers: [41, 42],
	shields: [43, 44],
	addons: [46, 47, 48, 49, 50, 51, 52],
	more: [11, 12, 15, 16, 45, ...count(12, () => '').map((_, i) => 17 + i)],
};

// Drawn on the buttons of the picture
export const FUNCTION_SIGNS = [
	'',
	'A',
	'B',
	'X',
	'Y',
	'L1',
	'Z',
	'L',
	'R',
	'Sel',
	'Start',
	'L3',
	'R3',
	'Home',
	'Capt',
	'A3',
	'A4', // prettier-ignore
	...count(12, (i) => `E${i}`),
	'D▲',
	'D▼',
	'D◀',
	'D▶',
	'▲',
	'▼',
	'◀',
	'▶',
	'C▲',
	'C▼',
	'C◀',
	'C▶', // prettier-ignore
	'ModX',
	'ModY',
	'LS',
	'MS',
	'Fn',
	'Turbo', // prettier-ignore
	...count(6, (i) => `M${i}`),
];

// Offsets into GlyphProfile.sticks
export const STICK = {
	up: 0,
	down: 1,
	left: 2,
	right: 3,
	diagonalUp: 4,
	diagonalDown: 6,
	diagonalShieldDown: 8,
	modX: 10,
	modY: 43,
	cStick: 76,
	cStickDiagonal: 77,
	cStickModX: 79,
	lightShield: 81,
	midShield: 82,
	modXDiagonalShieldB: 83,
};
// Offsets from modX or modY
export const MOD = {
	side: 0,
	sideA: 1,
	sideB: 2,
	sideShield: 3,
	vertical: 4,
	verticalA: 5,
	verticalShield: 6,
	diagonal: 7, // a point for each C direction: none, right, up, left, down
	diagonalB: 17,
	diagonalA: 27,
	diagonalShield: 29,
	diagonalShieldDown: 31,
};
// These have no less specific value to use instead
export const REQUIRED = [
	STICK.up,
	STICK.down,
	STICK.left,
	STICK.right,
	STICK.cStick,
	STICK.lightShield,
	STICK.midShield,
];

// The largest value of each list
export const GAMECUBE_FULL = 127;
export const USB_FULL = 65535;
// The part of full tilt that a GameCube value is: tiltOf() in the firmware
export const tiltOf = (value: number) =>
	Math.floor((value * USB_FULL + 63) / GAMECUBE_FULL);

// From /api/getGlyphConsoles. For each stick left, right, up and down: the
// steps that 100% is made of, and where full tilt goes. A single Joy-Con has no
// right stick. Then the Input Modes and controller types that send these steps.
type Sides = [number, number][];
export type StickConsole = {
	name: string;
	left: Sides;
	right: Sides;
	for: [mode: number, type: number][];
};
export const [LEFT, RIGHT, UP, DOWN] = [0, 1, 2, 3];

export const isCStick = (offset: number) =>
	offset >= STICK.cStick && offset < STICK.lightShield;

// The sides that a value is for. The first one is the one that its box counts on.
export const sidesOf = (offset: number): number[] => {
	if (offset < STICK.diagonalUp) return [[UP, DOWN, LEFT, RIGHT][offset]];
	const isY = (start: number) => offset === start + 1;
	if (isY(STICK.diagonalUp)) return [UP];
	if (isY(STICK.diagonalDown) || isY(STICK.diagonalShieldDown)) return [DOWN];
	const inModifier = (offset - STICK.modX) % (STICK.modY - STICK.modX);
	const vertical =
		offset < STICK.modX || offset >= STICK.cStick
			? [
					STICK.cStickDiagonal,
					STICK.cStickModX,
					STICK.modXDiagonalShieldB,
				].some(isY)
			: inModifier < MOD.diagonal
				? inModifier >= MOD.vertical
				: (inModifier - MOD.diagonal) % 2 === 1;
	return vertical ? [UP, DOWN] : [RIGHT, LEFT];
};

const rangeOf = (console: StickConsole, offset: number, side: number) =>
	(isCStick(offset) ? console.right : console.left)[side];

// What a console gets, or undefined if it does not have that stick
export const stepsOn = (
	console: StickConsole,
	offset: number,
	side: number,
	tilt: number,
) => {
	const range = rangeOf(console, offset, side);
	if (!range) return undefined;
	const [size, end] = range;
	return {
		steps: tilt === USB_FULL ? end : Math.round((tilt * size) / USB_FULL),
		size,
	};
};

export const percentOf = (tilt: number, digits = 1) =>
	`${tilt === USB_FULL ? 100 : ((tilt / USB_FULL) * 100).toFixed(digits)}%`;

// The points that the Wider wavedash replaces in every Melee Profile
export const WIDER: Record<number, number> = {
	[STICK.modX + MOD.diagonalShield]: 54,
	[STICK.modX + MOD.diagonalShield + 1]: 25,
	[STICK.modXDiagonalShieldB]: 72,
	[STICK.modXDiagonalShieldB + 1]: 34,
};

// The stick values that Official uses in every Rivals 2 Profile, and which it
// locks: kOfficialRivals2Sticks in src/glyph/profiles.cpp
// prettier-ignore
export const OFFICIAL = [
	127, 127, 127, 127, 105, 110, 105, 110, 105, 105,
	85, 0, 0, 0, 57, 0, 0, // ModX
	75, 44, 67, 64, 77, 60, 78, 55, 78, 50,
	123, 55, 117, 98, 125, 88, 115, 77, 120, 67,
	77, 57, 90, 42, 0, 0,
	57, 0, 0, 0, 102, 0, 0, // ModY
	44, 75, 64, 67, 60, 77, 55, 78, 50, 78,
	55, 123, 87, 117, 78, 125, 77, 115, 67, 120,
	0, 0, 57, 102, 0, 0,
	127, 0, 0, 0, 0, 0, 0, 0, 0, // the shields stay the Profile's own
	57, 44, 44, 57, // only Official has these: OFFICIAL_Z
];
// Offsets of diagonal + Z, with ModX and with ModY
export const OFFICIAL_Z = { [STICK.modX]: 85, [STICK.modY]: 87 };

// SocdAxis and SOCDAxisMode, in the order of the Glyph's menu
export const AXES = [3, 2, 5, 4, 1, 0];
export const SOCD_MODES = [0, 1, 2, 4, 3];
export const socdModeFits = (axis: number, mode: number) =>
	(mode !== 4 || axis % 2 === 0) && (mode !== 3 || axis < 2);

// As in headers/glyph/plugs.h. A GameCube or Wii is found by itself.
const { INPUT_MODE_SWITCH_PRO: PRO } = InputMode;
const PAD = SwitchProControllerType;
export const PLUGS = [
	{ label: 'PC', mode: InputMode.INPUT_MODE_XINPUT, type: 0 },
	{ label: 'Switch: Pro Controller', mode: PRO, type: PAD.SWITCH_PRO_CONTROLLER_TYPE_PRO }, // prettier-ignore
	{ label: 'Switch: N64', mode: PRO, type: PAD.SWITCH_PRO_CONTROLLER_TYPE_N64 }, // prettier-ignore
	{ label: 'Switch: SNES', mode: PRO, type: PAD.SWITCH_PRO_CONTROLLER_TYPE_SNES, noStick: true }, // prettier-ignore
	{ label: 'Switch: NES', mode: PRO, type: PAD.SWITCH_PRO_CONTROLLER_TYPE_NES, noStick: true }, // prettier-ignore
	{ label: 'Switch: Genesis', mode: PRO, type: PAD.SWITCH_PRO_CONTROLLER_TYPE_GENESIS, noStick: true }, // prettier-ignore
	{ label: 'Switch: Joy-Con', mode: PRO, type: PAD.SWITCH_PRO_CONTROLLER_TYPE_JOYCON_PAIR }, // prettier-ignore
	{ label: 'Switch 2', mode: InputMode.INPUT_MODE_SWITCH2_PRO, type: 0 },
	{ label: 'PlayStation: PS5', mode: InputMode.INPUT_MODE_PS5, type: 0 },
	{ label: 'PlayStation: PS4', mode: InputMode.INPUT_MODE_PS4, type: 0 },
	{ label: 'PlayStation: PS3', mode: InputMode.INPUT_MODE_PS3, type: 0 },
	{ label: 'Xbox: One / Series', mode: InputMode.INPUT_MODE_XBONE, type: 0 },
	{ label: 'Xbox: Original', mode: InputMode.INPUT_MODE_XBOXORIGINAL, type: 0 },
];
export const NO_PLUG = InputMode.INPUT_MODE_CONFIG;

// Every controller that the Settings page offers, with the keys of its texts there
const settingsText = (key: string) => `SettingsPage:${key}`;
const TYPES = new Map([
	[
		InputMode.INPUT_MODE_SWITCH_PRO,
		{ key: 'switch-pro-controller-type-options', list: SWITCH_PRO_CONTROLLER_TYPES }, // prettier-ignore
	],
	[
		InputMode.INPUT_MODE_SWITCH2_PRO,
		{ key: 'switch2-pro-identity-options', list: SWITCH2_PRO_IDENTITIES },
	],
]);
export const CONTROLLERS = INPUT_MODE_OPTIONS.flatMap(
	({ value: mode, labelKey }) => {
		const types = TYPES.get(mode);
		const modeText = settingsText(labelKey);
		return types
			? types.list.map(({ value, labelKey }) => ({
					mode,
					type: value as number,
					texts: [modeText, settingsText(`${types.key}.${labelKey}`)],
				}))
			: [{ mode, type: 0, texts: [modeText] }];
	},
);

export const playsWithoutStick = (game: number) => game === 5 || game === 6;

// Buttons that do the same, which Tournament does not allow. Turbo and macros
// do nothing then, so they may.
export const sharedOutputs = (buttons: number[]) => {
	const users: Record<number, number[]> = {};
	buttons.forEach((fn, button) => {
		if (fn > 0 && fn < TURBO) (users[fn] ??= []).push(button);
	});
	return Object.entries(users)
		.filter(([, list]) => list.length > 1)
		.map(([fn, list]) => ({ fn: Number(fn), buttons: list }));
};

export const colorOf = ({ buttonColors }: GlyphProfile, button: number) =>
	(buttonColors[button >> 1] >> ((button % 2) * 4)) & 15;

export const setColorOf = (
	{ buttonColors }: GlyphProfile,
	button: number,
	color: number,
) => {
	const shift = (button % 2) * 4;
	buttonColors[button >> 1] =
		(buttonColors[button >> 1] & ~(15 << shift)) | (color << shift);
};

export const paletteHex = ({ palette }: GlyphProfile, color: number) =>
	'#' +
	palette
		.slice(color * 3, color * 3 + 3)
		.map((value) => value.toString(16).padStart(2, '0'))
		.join('');

// Like resetProfile() in the firmware: all but the name and the last plug
export const defaultsFor = (
	profile: GlyphProfile,
	index: number,
	builtIns: GlyphProfile[],
) => {
	const suits = builtIns.filter(({ game }) => game === profile.game);
	const source =
		suits.find(({ name }) => name === profile.name) ??
		(suits.includes(builtIns[index]) ? builtIns[index] : suits[0]);
	const { name, lastInputMode, lastInputType } = profile;
	return { ...structuredClone(source), name, lastInputMode, lastInputType };
};

// The first 28 functions are upstream's gamepad buttons
const GAMEPAD = [
	...['B1', 'B2', 'B3', 'B4', 'L1', 'R1', 'L2', 'R2', 'S1', 'S2'],
	...['L3', 'R3', 'A1', 'A2', 'A3', 'A4'],
	...count(12, (i) => `E${i}`),
];
type Names = Record<string, string>;
// Where the firmware moves a button to: buttonsForMode() in src/glyph/profiles.cpp
const SWITCH_MOVES: Names = { B1: 'B2', B2: 'B1', B3: 'B4', B4: 'B3' };
const GENERIC_MOVES: Names = {
	...{ B2: 'B3', B3: 'B4', B4: 'B2', R1: 'L1', R2: 'R1', L1: 'L2', L2: 'R2' },
	...{ L3: 'R3', R3: 'L3' },
};
// packReport() in src/drivers/gamecube/gamecube_protocol.cpp
const GAMECUBE: Names = {
	...{ B1: 'A', B2: 'B', B3: 'X', B4: 'Y', R1: 'Z', L2: 'L', R2: 'R' },
	...{ S2: 'Start', S1: 'D-pad left', A1: 'D-pad right' },
};
const CONSOLES: [string, Names, Names?][] = [
	['GameCube / Wii', GAMECUBE],
	['PC / Xbox', UPSTREAM.xinput],
	['Switch', UPSTREAM.switch, SWITCH_MOVES],
	['Switch 2', UPSTREAM.switch2, SWITCH_MOVES],
	['PlayStation', UPSTREAM.ps4],
	['Generic USB', UPSTREAM.dinput, GENERIC_MOVES],
];

// What a function is on each console, '' for nothing. An empty list if it is no gamepad button.
export const onConsoles = (fn: number): [string, string][] => {
	const button = GAMEPAD[fn - 1];
	if (!button) return [];
	return CONSOLES.map(([label, names, moves = {}]) => {
		const name = names[moves[button] ?? button] ?? '-';
		if (name === '-') return [label, ''];
		return [label, names === UPSTREAM.dinput ? `Button ${name}` : name];
	});
};
