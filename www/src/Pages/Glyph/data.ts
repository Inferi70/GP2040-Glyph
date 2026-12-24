import { InputMode, SwitchProControllerType } from '@proto/enums';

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
	buttons: number[]; // a function for each button
	socd: number[];
	sticks: number[];
	palette: number[]; // red, green and blue of 16 colours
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

// Centre of each button in the order of BUTTONS, on a picture 128 wide.
// From the official firmware's screen layout; the MB row is not in there.
export const SPOTS = [
	[35, 27],
	[25, 22],
	[15, 23],
	[6, 29],
	[24, 32],
	[55, 25],
	[46, 19],
	[35, 17], // prettier-ignore
	[93, 27],
	[102, 23],
	[112, 24],
	[122, 29],
	[93, 17],
	[102, 13],
	[112, 14],
	[122, 19], // prettier-ignore
	[101, 34],
	[64, 30],
	[74, 25],
	[84, 25],
	[64, 20],
	[74, 15],
	[84, 15],
	[72, 35], // prettier-ignore
	[38, 52],
	[46, 58],
	[46, 46],
	[38, 40],
	[30, 46],
	[59, 50], // prettier-ignore
	[90, 52],
	[82, 58],
	[82, 46],
	[90, 40],
	[98, 46], // prettier-ignore
	[6, 4],
	[16, 4],
	[26, 4],
	[36, 4],
	[46, 4],
	[56, 4],
	[66, 4], // prettier-ignore
];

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

// The points that the Wider wavedash replaces in every Melee Profile
export const WIDER: Record<number, number> = {
	[STICK.modX + MOD.diagonalShield]: 54,
	[STICK.modX + MOD.diagonalShield + 1]: 25,
	[STICK.modXDiagonalShieldB]: 72,
	[STICK.modXDiagonalShieldB + 1]: 34,
};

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
