import {
	GlyphButton,
	GlyphFunction,
	GlyphGame,
	GlyphModifierStick,
	GlyphSocdAxis,
	GlyphStick,
	InputMode,
	SOCDAxisMode,
} from '@proto/enums';

import { BUTTONS as UPSTREAM } from '../../Data/Buttons';
import { INPUT_MODE_OPTIONS } from '../../Data/InputBootModes';
import {
	SWITCH2_PRO_IDENTITIES,
	SWITCH_PRO_CONTROLLER_TYPES,
} from '../SettingsPage';

// The numbers of the buttons, functions, games and so on are in proto/enums.proto,
// which the firmware uses too. Their names are in Locales/en/Glyph.jsx, in that order.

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
export const MELEE = GlyphGame.GLYPH_GAME_MELEE;
export const RIVALS2 = GlyphGame.GLYPH_GAME_RIVALS_2;

const count = (length: number, name: (i: number) => string) =>
	Array.from({ length }, (_, i) => name(i + 1));

// The names in an enum of proto/enums.proto, in the order of their numbers
const namesOf = (values: object, prefix: string) =>
	Object.keys(values)
		.filter((name) => name.startsWith(prefix))
		.map((name) => name.slice(prefix.length));

export const GAMES = namesOf(GlyphGame, 'GLYPH_GAME_').map((_, game) => game);
export const BUTTONS = namesOf(GlyphButton, 'GLYPH_BUTTON_');
export const MB1 = GlyphButton.GLYPH_BUTTON_MB1; // the last one with a light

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

export const FN = GlyphFunction.GLYPH_FUNCTION_FN;
export const TURBO = GlyphFunction.GLYPH_FUNCTION_TURBO;
export const FUNCTION_GROUPS = {
	buttons: [
		GlyphFunction.GLYPH_FUNCTION_B1,
		GlyphFunction.GLYPH_FUNCTION_B2,
		GlyphFunction.GLYPH_FUNCTION_B3,
		GlyphFunction.GLYPH_FUNCTION_B4,
		GlyphFunction.GLYPH_FUNCTION_L1,
		GlyphFunction.GLYPH_FUNCTION_R1,
		GlyphFunction.GLYPH_FUNCTION_L2,
		GlyphFunction.GLYPH_FUNCTION_R2,
		GlyphFunction.GLYPH_FUNCTION_S2,
		GlyphFunction.GLYPH_FUNCTION_S1,
		GlyphFunction.GLYPH_FUNCTION_A1,
		GlyphFunction.GLYPH_FUNCTION_A2,
	],
	leftStick: [
		GlyphFunction.GLYPH_FUNCTION_LEFT_STICK_UP,
		GlyphFunction.GLYPH_FUNCTION_LEFT_STICK_DOWN,
		GlyphFunction.GLYPH_FUNCTION_LEFT_STICK_LEFT,
		GlyphFunction.GLYPH_FUNCTION_LEFT_STICK_RIGHT,
	],
	cStick: [
		GlyphFunction.GLYPH_FUNCTION_C_STICK_UP,
		GlyphFunction.GLYPH_FUNCTION_C_STICK_DOWN,
		GlyphFunction.GLYPH_FUNCTION_C_STICK_LEFT,
		GlyphFunction.GLYPH_FUNCTION_C_STICK_RIGHT,
	],
	dpad: [
		GlyphFunction.GLYPH_FUNCTION_DPAD_UP,
		GlyphFunction.GLYPH_FUNCTION_DPAD_DOWN,
		GlyphFunction.GLYPH_FUNCTION_DPAD_LEFT,
		GlyphFunction.GLYPH_FUNCTION_DPAD_RIGHT,
	],
	modifiers: [
		GlyphFunction.GLYPH_FUNCTION_MOD_X,
		GlyphFunction.GLYPH_FUNCTION_MOD_Y,
	],
	shields: [
		GlyphFunction.GLYPH_FUNCTION_LIGHT_SHIELD,
		GlyphFunction.GLYPH_FUNCTION_MID_SHIELD,
	],
	addons: [
		GlyphFunction.GLYPH_FUNCTION_TURBO,
		GlyphFunction.GLYPH_FUNCTION_MACRO_1,
		GlyphFunction.GLYPH_FUNCTION_MACRO_2,
		GlyphFunction.GLYPH_FUNCTION_MACRO_3,
		GlyphFunction.GLYPH_FUNCTION_MACRO_4,
		GlyphFunction.GLYPH_FUNCTION_MACRO_5,
		GlyphFunction.GLYPH_FUNCTION_MACRO_6,
	],
	more: [
		GlyphFunction.GLYPH_FUNCTION_L3,
		GlyphFunction.GLYPH_FUNCTION_R3,
		GlyphFunction.GLYPH_FUNCTION_A3,
		GlyphFunction.GLYPH_FUNCTION_A4,
		GlyphFunction.GLYPH_FUNCTION_FN,
		GlyphFunction.GLYPH_FUNCTION_E1,
		GlyphFunction.GLYPH_FUNCTION_E2,
		GlyphFunction.GLYPH_FUNCTION_E3,
		GlyphFunction.GLYPH_FUNCTION_E4,
		GlyphFunction.GLYPH_FUNCTION_E5,
		GlyphFunction.GLYPH_FUNCTION_E6,
		GlyphFunction.GLYPH_FUNCTION_E7,
		GlyphFunction.GLYPH_FUNCTION_E8,
		GlyphFunction.GLYPH_FUNCTION_E9,
		GlyphFunction.GLYPH_FUNCTION_E10,
		GlyphFunction.GLYPH_FUNCTION_E11,
		GlyphFunction.GLYPH_FUNCTION_E12,
	],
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

// Places in GlyphProfile.sticks and usbSticks
export const STICK = {
	up: GlyphStick.GLYPH_STICK_UP,
	down: GlyphStick.GLYPH_STICK_DOWN,
	left: GlyphStick.GLYPH_STICK_LEFT,
	right: GlyphStick.GLYPH_STICK_RIGHT,
	diagonalUp: GlyphStick.GLYPH_STICK_DIAGONAL_UP,
	diagonalDown: GlyphStick.GLYPH_STICK_DIAGONAL_DOWN,
	diagonalShieldDown: GlyphStick.GLYPH_STICK_DIAGONAL_SHIELD_DOWN,
	modX: GlyphStick.GLYPH_STICK_MOD_X,
	modY: GlyphStick.GLYPH_STICK_MOD_Y,
	cStick: GlyphStick.GLYPH_STICK_C_STICK,
	cStickDiagonal: GlyphStick.GLYPH_STICK_C_STICK_DIAGONAL,
	cStickModX: GlyphStick.GLYPH_STICK_C_STICK_MOD_X,
	lightShield: GlyphStick.GLYPH_STICK_LIGHT_SHIELD,
	midShield: GlyphStick.GLYPH_STICK_MID_SHIELD,
	modXDiagonalShieldB: GlyphStick.GLYPH_STICK_MOD_X_DIAGONAL_SHIELD_B,
};
// Places from modX or modY
export const MOD = {
	side: GlyphModifierStick.GLYPH_MODIFIER_SIDE,
	sideA: GlyphModifierStick.GLYPH_MODIFIER_SIDE_A,
	sideB: GlyphModifierStick.GLYPH_MODIFIER_SIDE_B,
	sideShield: GlyphModifierStick.GLYPH_MODIFIER_SIDE_SHIELD,
	vertical: GlyphModifierStick.GLYPH_MODIFIER_VERTICAL,
	verticalA: GlyphModifierStick.GLYPH_MODIFIER_VERTICAL_A,
	verticalShield: GlyphModifierStick.GLYPH_MODIFIER_VERTICAL_SHIELD,
	diagonal: GlyphModifierStick.GLYPH_MODIFIER_DIAGONAL, // a point for each C direction: none, right, up, left, down
	diagonalB: GlyphModifierStick.GLYPH_MODIFIER_DIAGONAL_B,
	diagonalA: GlyphModifierStick.GLYPH_MODIFIER_DIAGONAL_A,
	diagonalShield: GlyphModifierStick.GLYPH_MODIFIER_DIAGONAL_SHIELD,
	diagonalShieldDown: GlyphModifierStick.GLYPH_MODIFIER_DIAGONAL_SHIELD_DOWN,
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
// Every Input Mode with its controller types, from the same place. The ones in
// the Glyph's menu have a label, and the games that it offers them for.
export type Controller = {
	mode: number;
	type: number;
	moves: [from: number, to: number][]; // functions that arrive as another one
	label?: string;
	games?: number[];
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

// Places in the values of Official: diagonal + Z, with ModX and with ModY
export const OFFICIAL_Z = {
	[STICK.modX]: GlyphStick.GLYPH_STICK_OFFICIAL_MOD_X_Z,
	[STICK.modY]: GlyphStick.GLYPH_STICK_OFFICIAL_MOD_Y_Z,
};

// In the order of the Glyph's menu
export const AXES = [
	GlyphSocdAxis.GLYPH_SOCD_AXIS_LEFT_STICK_HORIZONTAL,
	GlyphSocdAxis.GLYPH_SOCD_AXIS_LEFT_STICK_VERTICAL,
	GlyphSocdAxis.GLYPH_SOCD_AXIS_C_STICK_HORIZONTAL,
	GlyphSocdAxis.GLYPH_SOCD_AXIS_C_STICK_VERTICAL,
	GlyphSocdAxis.GLYPH_SOCD_AXIS_DPAD_HORIZONTAL,
	GlyphSocdAxis.GLYPH_SOCD_AXIS_DPAD_VERTICAL,
];
export const SOCD_MODES = [
	SOCDAxisMode.SOCD_AXIS_MODE_NEUTRAL,
	SOCDAxisMode.SOCD_AXIS_MODE_LAST_WIN,
	SOCDAxisMode.SOCD_AXIS_MODE_FIRST_WIN,
	SOCDAxisMode.SOCD_AXIS_MODE_UP_PRIORITY,
	SOCDAxisMode.SOCD_AXIS_MODE_OFF,
];
export const socdModeFits = (axis: GlyphSocdAxis, mode: SOCDAxisMode) =>
	(mode !== SOCDAxisMode.SOCD_AXIS_MODE_UP_PRIORITY ||
		[
			GlyphSocdAxis.GLYPH_SOCD_AXIS_DPAD_VERTICAL,
			GlyphSocdAxis.GLYPH_SOCD_AXIS_LEFT_STICK_VERTICAL,
			GlyphSocdAxis.GLYPH_SOCD_AXIS_C_STICK_VERTICAL,
		].includes(axis)) &&
	(mode !== SOCDAxisMode.SOCD_AXIS_MODE_OFF ||
		[
			GlyphSocdAxis.GLYPH_SOCD_AXIS_DPAD_VERTICAL,
			GlyphSocdAxis.GLYPH_SOCD_AXIS_DPAD_HORIZONTAL,
		].includes(axis));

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

// The functions that are upstream's gamepad buttons
const GAMEPAD = namesOf(GlyphFunction, 'GLYPH_FUNCTION_').slice(
	GlyphFunction.GLYPH_FUNCTION_B1,
	GlyphFunction.GLYPH_FUNCTION_E12 + 1,
);
type Names = Record<string, string>;
// packReport() in src/drivers/gamecube/gamecube_protocol.cpp
const GAMECUBE: Names = {
	...{ B1: 'A', B2: 'B', B3: 'X', B4: 'Y', R1: 'Z', L2: 'L', R2: 'R' },
	...{ S2: 'Start', S1: 'D-pad left', A1: 'D-pad right' },
};
const CONSOLES: [string, Names, InputMode?][] = [
	['GameCube / Wii', GAMECUBE],
	['PC / Xbox', UPSTREAM.xinput, InputMode.INPUT_MODE_XINPUT],
	['Switch', UPSTREAM.switch, InputMode.INPUT_MODE_SWITCH_PRO],
	['Switch 2', UPSTREAM.switch2, InputMode.INPUT_MODE_SWITCH2_PRO],
	['PlayStation', UPSTREAM.ps4, InputMode.INPUT_MODE_PS4],
	['Generic USB', UPSTREAM.dinput, InputMode.INPUT_MODE_GENERIC],
];

// What a function is on each console, '' for nothing. An empty list if it is no gamepad button.
export const onConsoles = (
	fn: number,
	controllers: Controller[],
): [string, string][] => {
	if (!GAMEPAD[fn - 1]) return [];
	return CONSOLES.map(([label, names, mode]) => {
		const moves = controllers.find(
			(c) => c.mode === mode && c.type === 0,
		)?.moves;
		const to = moves?.find(([from]) => from === fn)?.[1] ?? fn;
		const name = names[GAMEPAD[to - 1]] ?? '-';
		if (name === '-') return [label, ''];
		return [label, names === UPSTREAM.dinput ? `Button ${name}` : name];
	});
};
