import { create } from 'zustand';
import isEqual from 'lodash/isEqual';

import Http from '../Services/Http';
import { baseUrl } from '../Services/WebApi';
import { GlyphProfile, GlyphSettings, MELEE } from '../Pages/Glyph/data';

const BYTE_FIELDS = [
	'buttons',
	'socd',
	'sticks',
	'palette',
	'buttonColors',
] as const;

export type GlyphReply = { success: boolean; error?: string; profile?: number };

type ByteField = (typeof BYTE_FIELDS)[number];
type SentProfile = Omit<GlyphProfile, ByteField> & Record<ByteField, string>;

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

const readProfiles = (profiles: SentProfile[]): GlyphProfile[] =>
	profiles.map((profile) => ({ ...profile, ...convert(profile, fromBase64) }));

// Tournament does not use them, but they come back when it is turned off
export const hasOwnValues = (
	{ sticks, socd }: GlyphProfile,
	builtIns: GlyphProfile[],
) => {
	const genesis = builtIns.find(({ game }) => game === MELEE);
	return !isEqual([sticks, socd], [genesis?.sticks, genesis?.socd]);
};

// As the Glyph sends and takes them, which is also how they are in a backup
export const getGlyphOptions = async () =>
	(await Http.get(`${baseUrl}/api/getGlyphOptions`)).data;
export const setGlyphOptions = async (options: unknown): Promise<GlyphReply> =>
	(await Http.post(`${baseUrl}/api/setGlyphOptions`, options)).data;

type State = {
	isGlyph?: boolean; // not known yet if undefined
	builtIns: GlyphProfile[];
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
	builtIns: [],

	detect: async () => {
		try {
			const { data } = await Http.get(`${baseUrl}/api/getFirmwareVersion`);
			set({ isGlyph: data.boardConfig === 'GlyphMK6' });
		} catch {
			set({ isGlyph: false });
		}
	},

	load: async () => {
		const options = await getGlyphOptions();
		const builtIns = await Http.get(`${baseUrl}/api/getGlyphBuiltIns`);
		const saved = { ...options, profiles: readProfiles(options.profiles) };
		set({
			builtIns: readProfiles(builtIns.data.profiles),
			saved,
			draft: saved,
		});
	},

	change: (edit) => {
		const draft = structuredClone(get().draft);
		if (!draft) return;
		edit(draft);
		set({ draft });
	},

	undo: () => set(({ saved }) => ({ draft: saved })),

	save: async () => {
		const { draft, builtIns } = get();
		if (!draft) return { success: false };
		const reply = await setGlyphOptions({
			...draft,
			profiles: draft.profiles.map((profile) => ({
				...profile,
				...convert(profile, toBase64),
				keepsOwnValues: profile.tournament && hasOwnValues(profile, builtIns),
			})),
		});
		if (reply.success) set({ saved: draft });
		return reply;
	},
}));

export default useGlyphStore;
