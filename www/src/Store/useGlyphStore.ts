import { create } from 'zustand';
import isEqual from 'lodash/isEqual';

import Http from '../Services/Http';
import { baseUrl } from '../Services/WebApi';
import {
	Controller,
	GlyphProfile,
	GlyphSettings,
	MELEE,
	StickConsole,
} from '../Pages/Glyph/data';

const BYTE_FIELDS = [
	'buttons',
	'socd',
	'sticks',
	'palette',
	'buttonColors',
] as const;

export type GlyphReply = { success: boolean; error?: string; profile?: number };

type ByteField = (typeof BYTE_FIELDS)[number];
type SentProfile = Omit<GlyphProfile, ByteField | 'usbSticks'> &
	Record<ByteField | 'usbSticks', string>;

const convert = <From, To>(
	profile: Record<ByteField, From>,
	change: (field: From) => To,
) =>
	Object.fromEntries(
		BYTE_FIELDS.map((key) => [key, change(profile[key])]),
	) as Record<ByteField, To>;

const fromBase64 = (text: string) =>
	Array.from(atob(text), (char) => char.charCodeAt(0));
const toBase64 = (bytes: number[]) => btoa(String.fromCharCode(...bytes));

// 16 bits each, the low byte first
const toWords = (bytes: number[]) =>
	Array.from(
		{ length: bytes.length / 2 },
		(_, i) => bytes[2 * i] | (bytes[2 * i + 1] << 8),
	);
const fromWords = (words: number[]) =>
	words.flatMap((word) => [word & 255, word >> 8]);

const readProfiles = (profiles: SentProfile[]): GlyphProfile[] =>
	profiles.map((profile) => ({
		...profile,
		...convert(profile, fromBase64),
		usbSticks: toWords(fromBase64(profile.usbSticks)),
	}));

// Tournament does not use them, but they come back when it is turned off
export const hasOwnValues = (
	{ sticks, usbSticks, socd }: GlyphProfile,
	builtIns: GlyphProfile[],
) => {
	const genesis = builtIns.find(({ game }) => game === MELEE);
	return !isEqual(
		[sticks, usbSticks, socd],
		[genesis?.sticks, genesis?.usbSticks, genesis?.socd],
	);
};

// As the Glyph sends and takes them, which is also how they are in a backup
export const getGlyphOptions = async () =>
	(await Http.get(`${baseUrl}/api/getGlyphOptions`)).data;
export const setGlyphOptions = async (
	options: unknown,
): Promise<GlyphReply> => {
	const noAnswer = new Promise<never>((_, reject) =>
		setTimeout(() => reject(new Error('The Glyph did not answer')), 15000),
	);
	const sent = Http.post(`${baseUrl}/api/setGlyphOptions`, options);
	return (await Promise.race([sent, noAnswer])).data;
};

type State = {
	isGlyph?: boolean; // not known yet if undefined
	detectFailed: boolean;
	builtIns: GlyphProfile[];
	consoles: StickConsole[]; // on USB
	controllers: Controller[];
	// Stick values that the player cannot change: all of Official's in Rivals 2,
	// and those that the Wider wavedash replaces in Melee, by their places
	official: number[];
	wider: Record<number, number>;
	saved?: GlyphSettings;
	draft?: GlyphSettings; // stays while other pages are open
};

type Actions = {
	detect: () => Promise<void>;
	load: () => Promise<void>;
	change: (edit: (draft: GlyphSettings) => void) => void;
	undo: () => void;
	save: () => Promise<GlyphReply>;
};

const useGlyphStore = create<State & Actions>()((set, get) => ({
	detectFailed: false,
	builtIns: [],
	consoles: [],
	controllers: [],
	official: [],
	wider: {},

	detect: async () => {
		set({ detectFailed: false });
		for (let attempt = 0; attempt < 3; attempt++) {
			try {
				const { data } = await Http.get(`${baseUrl}/api/getFirmwareVersion`);
				set({ isGlyph: data.boardConfig === 'GlyphMK6' });
				return;
			} catch {
				await new Promise((resolve) => setTimeout(resolve, 1000));
			}
		}
		// No guess: a Glyph taken for another board would get a backup without its Profiles
		set({ detectFailed: true });
	},

	load: async () => {
		const before = get().draft;
		const options = await getGlyphOptions();
		const builtIns = await Http.get(`${baseUrl}/api/getGlyphBuiltIns`);
		const consoles = await Http.get(`${baseUrl}/api/getGlyphConsoles`);
		const saved = { ...options, profiles: readProfiles(options.profiles) };
		set(({ draft }) => ({
			builtIns: readProfiles(builtIns.data.profiles),
			...consoles.data,
			wider: Object.fromEntries(consoles.data.wider),
			saved,
			draft: draft === before ? saved : draft, // unless it was edited meanwhile
		}));
	},

	change: (edit) => {
		const draft = structuredClone(get().draft);
		if (!draft) return;
		edit(draft);
		set({ draft });
	},

	undo: () => set(({ saved }) => ({ draft: saved })),

	save: async () => {
		const { draft } = get();
		if (!draft) return { success: false };
		const reply = await setGlyphOptions({
			...draft,
			profiles: draft.profiles.map((profile) => ({
				...profile,
				...convert(profile, toBase64),
				usbSticks: toBase64(fromWords(profile.usbSticks)),
			})),
		});
		if (reply.success) set({ saved: draft });
		return reply;
	},
}));

// Closing or reloading the page asks first while there is something to save
window.addEventListener('beforeunload', (event) => {
	const { draft, saved } = useGlyphStore.getState();
	if (draft !== saved) event.preventDefault();
});

export default useGlyphStore;
