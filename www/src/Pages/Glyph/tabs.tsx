import { ReactNode, useState } from 'react';
import { Alert, Button, Col, Form, Nav, Row, Table } from 'react-bootstrap';
import { Trans, useTranslation } from 'react-i18next';
import { NavLink } from 'react-router-dom';

import Section from '../../Components/Section';
import FormControl from '../../Components/FormControl';
import FormSelect from '../../Components/FormSelect';
import useGlyphStore, { hasOwnValues } from '../../Store/useGlyphStore';
import {
	AXES,
	BUTTONS,
	CONTROLLERS,
	FUNCTION_GROUPS,
	FUNCTION_SIGNS,
	GAMECUBE_FULL,
	GlyphProfile,
	GlyphSettings,
	MAX_PROFILES,
	MB1,
	MELEE,
	MOD,
	NAME_LENGTH,
	NO_PLUG,
	OFFICIAL_Z,
	REQUIRED,
	RIVALS2,
	SOCD_MODES,
	STICK,
	StickConsole,
	USB_FULL,
	colorOf,
	defaultsFor,
	paletteHex,
	percentOf,
	setColorOf,
	sharedOutputs,
	sidesOf,
	socdModeFits,
	stepsOn,
	tiltOf,
	FN,
	TURBO,
	onConsoles,
} from './data';
import GlyphPicture from './GlyphPicture';
import Help from './Help';
import NumberBox from './NumberBox';
import StickPlot, { PlotPoint } from './StickPlot';
import { useRememberedTab } from '../../Hooks/useRememberedTab';
import useText from './useText';

export type TabProps = {
	profile: GlyphProfile;
	index: number;
	// Changes the Profile. With Tournament on and a rule given, asks first.
	edit: (change: (profile: GlyphProfile) => void, brokenRule?: string) => void;
	goTo: (page: string) => void;
	select: (index: number) => void;
};

const useSharedText = () => {
	const t = useText();
	return (buttons: number[]) =>
		sharedOutputs(buttons)
			.map(({ fn, buttons }) =>
				t('both-do', {
					buttons: buttons.map((button) => BUTTONS[button]).join(' + '),
					fn: t(`functions.${fn}`),
				}),
			)
			.join(', ');
};

// With Tournament on the Glyph uses these instead of the Profile's own
const useValuesInUse = (profile: GlyphProfile) => {
	const builtIns = useGlyphStore(({ builtIns }) => builtIns);
	const genesis = builtIns.find(({ game }) => game === MELEE);
	return profile.tournament && genesis ? genesis : profile;
};

const Locked = ({ profile }: { profile: GlyphProfile }) => {
	const t = useText();
	const builtIns = useGlyphStore(({ builtIns }) => builtIns);
	if (!profile.tournament) return null;
	return (
		<Alert variant="info" className="py-2">
			{t('locked-by-tournament')}{' '}
			{hasOwnValues(profile, builtIns) && t('own-values-kept')}
		</Alert>
	);
};

// A page's name with its help
const Title = ({ page }: { page: string }) => {
	const t = useText();
	return (
		<span className="d-flex align-items-center gap-2">
			{t(`page-${page}`)} <Help id={page} />
		</span>
	);
};

const LabelWithHelp = ({ id, text }: { id: string; text: string }) => (
	<div className="form-label d-flex align-items-center gap-2">
		{text} <Help id={id} />
	</div>
);

const GAMES = [0, 1, 2, 3, 4, 5, 6];

const isGoodName = (name: string) => /^(?=.*[!-~])[ -~]{1,16}$/.test(name);

export const ProfileTab = ({ profile, index, edit, select }: TabProps) => {
	const t = useText();
	const { draft, builtIns, controllers, change } = useGlyphStore();
	const { profiles, activeProfile, buttonViewer } = draft as GlyphSettings;

	const move = (to: number) => {
		change((draft) => {
			const [moved] = draft.profiles.splice(index, 1);
			draft.profiles.splice(to, 0, moved);
			if (activeProfile === index) draft.activeProfile = to;
			else if (activeProfile === to) draft.activeProfile = index;
		});
		select(to);
	};
	const copy = () => {
		change((draft) => {
			const name = `${profile.name.slice(0, NAME_LENGTH - 2)} 2`;
			draft.profiles.push({ ...structuredClone(profile), name });
		});
		select(profiles.length);
	};
	const remove = () => {
		if (!confirm(t('delete-confirm', { name: profile.name }))) return;
		const last = profiles.length - 2;
		change((draft) => {
			draft.profiles.splice(index, 1);
			if (activeProfile > index || activeProfile > last)
				draft.activeProfile = Math.max(0, activeProfile - 1);
		});
		select(Math.min(index, last));
	};

	const plugs = controllers.filter(({ games }) =>
		games?.includes(profile.game),
	);
	const plugKey = (mode: number, type: number) => `${mode} ${type}`;
	const plug =
		profile.lastInputMode === NO_PLUG
			? plugKey(NO_PLUG, 0)
			: plugKey(profile.lastInputMode, profile.lastInputType);
	const plugIsListed =
		profile.lastInputMode === NO_PLUG ||
		plugs.some(({ mode, type }) => plugKey(mode, type) === plug);

	return (
		<>
			<Section title={t('page-profile')}>
				<Row className="g-3">
					<Col sm={6}>
						<FormControl
							id="glyph-name"
							label={t('name-label')}
							value={profile.name}
							maxLength={NAME_LENGTH}
							isInvalid={!isGoodName(profile.name)}
							error={t('refused.name')}
							onChange={(e) => {
								const name = (e.target as HTMLInputElement).value;
								edit((profile) => (profile.name = name));
							}}
						/>
						<Form.Text>{t('name-help')}</Form.Text>
					</Col>
					<Col sm={6}>
						<div className="form-label d-flex align-items-center gap-2">
							{t('game-label')}
							<Help id="game">
								{GAMES.map((game) => {
									const [purpose, ...changes] = t(`games-explained.${game}`, {
										joinArrays: '\n',
									}).split('\n');
									return (
										<div key={game} className="mb-3">
											<h3 className="h6 fw-bold mb-1">{t(`games.${game}`)}</h3>
											<p className="mb-1">{purpose}</p>
											<ul className="mb-0 ps-3">
												{changes.map((text) => (
													<li key={text}>{text}</li>
												))}
											</ul>
										</div>
									);
								})}
							</Help>
						</div>
						<FormSelect
							aria-label={t('game-label')}
							value={profile.game}
							onChange={(e) => {
								const game = Number(e.target.value);
								edit((profile) => {
									profile.game = game;
									if (game !== MELEE) profile.tournament = false;
								});
							}}
						>
							{GAMES.map((game) => (
								<option key={game} value={game}>
									{t(`games.${game}`)}
								</option>
							))}
						</FormSelect>
						<Form.Text>{t('game-help')}</Form.Text>
					</Col>
					<Col sm={6}>
						<FormSelect
							label={t('plug-label')}
							aria-label={t('plug-label')}
							value={plug}
							onChange={(e) => {
								const [mode, type] = e.target.value.split(' ').map(Number);
								edit((profile) => {
									profile.lastInputMode = mode;
									profile.lastInputType = type;
								});
							}}
						>
							<option value={plugKey(NO_PLUG, 0)}>{t('plug-nothing')}</option>
							{!plugIsListed && (
								<option value={plug}>
									{controllers.find((c) => plugKey(c.mode, c.type) === plug)
										?.label ?? t('plug-other', { mode: profile.lastInputMode })}
								</option>
							)}
							{plugs.map(({ label, mode, type }) => (
								<option key={label} value={plugKey(mode, type)}>
									{label}
								</option>
							))}
						</FormSelect>
						<Form.Text>{t('plug-help')}</Form.Text>
					</Col>
				</Row>
				<div className="d-flex gap-2 flex-wrap mt-3">
					{index !== activeProfile && (
						<Button
							onClick={() => change((draft) => (draft.activeProfile = index))}
						>
							{t('use-label')}
						</Button>
					)}
					<Button
						variant="secondary"
						disabled={profiles.length >= MAX_PROFILES}
						onClick={copy}
					>
						{t('copy-label')}
					</Button>
					<Button
						variant="secondary"
						disabled={index === 0}
						onClick={() => move(index - 1)}
					>
						{t('move-up-label')}
					</Button>
					<Button
						variant="secondary"
						disabled={index === profiles.length - 1}
						onClick={() => move(index + 1)}
					>
						{t('move-down-label')}
					</Button>
					<Button
						variant="secondary"
						onClick={() =>
							change((draft) => {
								draft.profiles[index] = defaultsFor(profile, index, builtIns);
							})
						}
					>
						{t('reset-label')}
					</Button>
					<Button
						variant="danger"
						disabled={profiles.length < 2}
						onClick={remove}
					>
						{t('delete-label')}
					</Button>
				</div>
			</Section>
			<Section title={t('all-profiles-title')}>
				<Form.Check
					type="switch"
					id="glyph-button-viewer"
					label={t('button-viewer-label')}
					checked={buttonViewer}
					onChange={(e) =>
						change((draft) => (draft.buttonViewer = e.target.checked))
					}
				/>
			</Section>
		</>
	);
};

// What the chosen function does: a sentence, or its name on each console
const Explained = ({ fn }: { fn: number }) => {
	const t = useText();
	const controllers = useGlyphStore(({ controllers }) => controllers);
	const consoles = onConsoles(fn, controllers);
	const group = Object.entries(FUNCTION_GROUPS).find(([, fns]) =>
		(fns as number[]).includes(fn),
	)?.[0];
	if (consoles.length)
		return (
			<div className="glyph-consoles mt-3">
				<Values
					head={[t('console'), t('console-gets')]}
					rows={consoles.map(([label, name]) => [
						label,
						name || <span className="text-secondary">{t('functions.0')}</span>,
					])}
				/>
				<p className="form-text">{t('consoles-help')}</p>
			</div>
		);
	const key = fn >= TURBO ? (fn === TURBO ? 'turbo' : 'macro') : fn === FN ? 'fn' : group; // prettier-ignore
	return ['modifiers', 'shields', 'turbo', 'macro', 'fn'].includes(
		key ?? '',
	) ? (
		<p className="mt-3 mb-2">{t(`explained.${key}`)}</p>
	) : null;
};

// Every gamepad button, and what it is on each console
const AllFunctions = () => {
	const t = useText();
	const controllers = useGlyphStore(({ controllers }) => controllers);
	const consoles = onConsoles(1, controllers).map(([label]) => label);
	const buttons = Object.values(FUNCTION_GROUPS)
		.flat()
		.map((fn) => ({
			fn,
			names: onConsoles(fn, controllers).map(([, name]) => name),
		}))
		.filter(({ names }) => names.some(Boolean));
	return (
		<Values
			head={[t('function-label'), ...consoles]}
			rows={buttons.map(({ fn, names }) => [
				t(`functions.${fn}`),
				...names.map((name) => name || '–'),
			])}
		/>
	);
};

export const ButtonsTab = ({ profile, edit }: TabProps) => {
	const t = useText();
	const sharedText = useSharedText();
	const [chosen, setChosen] = useState<number>();

	const choose = (button: number, fn: number) => {
		const buttons = profile.buttons.with(button, fn);
		edit(
			(profile) => (profile.buttons = buttons),
			sharedOutputs(buttons).length
				? t('offer-buttons', { shared: sharedText(buttons) })
				: undefined,
		);
	};

	return (
		<Section
			title={
				<span className="d-flex align-items-center gap-2">
					{t('page-buttons')}
					<Help id="buttons">
						<AllFunctions />
					</Help>
				</span>
			}
		>
			<p>{t('buttons-intro')}</p>
			<GlyphPicture
				look={(i) => ({
					sign: FUNCTION_SIGNS[profile.buttons[i]] || BUTTONS[i],
					name: t(`functions.${profile.buttons[i]}`),
					className: `${profile.buttons[i] ? '' : 'unused'} ${i === chosen ? 'chosen' : ''}`,
				})}
				onClick={setChosen}
			/>
			<Row className="mt-3 g-2 align-items-center">
				{chosen === undefined ? (
					<Col className="text-secondary">{t('buttons-none-chosen')}</Col>
				) : (
					<>
						<Col xs="auto">
							<strong>{BUTTONS[chosen]}</strong>
						</Col>
						<Col sm={5}>
							<Form.Select
								aria-label={t('function-of', { button: BUTTONS[chosen] })}
								value={profile.buttons[chosen]}
								onChange={(e) => choose(chosen, Number(e.target.value))}
							>
								<option value={0}>{t('functions.0')}</option>
								{Object.entries(FUNCTION_GROUPS).map(([group, functions]) => (
									<optgroup key={group} label={t(`groups.${group}`)}>
										{functions.map((fn) => (
											<option key={fn} value={fn}>
												{t(`functions.${fn}`)}
											</option>
										))}
									</optgroup>
								))}
							</Form.Select>
						</Col>
					</>
				)}
			</Row>
			{chosen !== undefined && <Explained fn={profile.buttons[chosen]} />}
			<Form.Text>{t('buttons-help')}</Form.Text>
		</Section>
	);
};

const Values = ({
	head,
	rows,
}: {
	head?: string[];
	rows: [string, ...ReactNode[]][];
}) => (
	<Table size="sm" className="glyph-values">
		{head && (
			<thead>
				<tr>
					{head.map((text) => (
						<th key={text}>{text}</th>
					))}
				</tr>
			</thead>
		)}
		<tbody>
			{rows.map(([label, ...cells]) => (
				<tr key={label}>
					<td>{label}</td>
					{cells.map((cell, i) => (
						<td key={i}>{cell}</td>
					))}
				</tr>
			))}
		</tbody>
	</Table>
);

const SIDES = ['left', 'right', 'up', 'down'];

// What each console gets for one USB value
const Sent = ({
	offset,
	label,
	tilt,
	consoles,
}: {
	offset: number;
	label: string;
	tilt: number;
	consoles: StickConsole[];
}) => {
	const t = useText();
	const sides = sidesOf(offset).toSorted();
	return (
		<div className="glyph-sent mt-3">
			<strong>
				{tilt
					? t('sent-title', { label, percent: percentOf(tilt, 2) })
					: t('sent-empty', { label })}
			</strong>
			{tilt > 0 && (
				<Values
					head={[t('console'), ...sides.map((side) => t(SIDES[side]))]}
					rows={consoles.map((console) => [
						console.name,
						...sides.map((side) => {
							const sent = stepsOn(console, offset, side, tilt);
							return sent
								? t('steps-of', {
										steps: sent.steps.toLocaleString('en'),
										size: sent.size.toLocaleString('en'),
									})
								: t('no-right-stick');
						}),
					])}
				/>
			)}
			<div className="form-text">{t('sent-help')}</div>
		</div>
	);
};

const stepsRange = ({ left, right }: StickConsole) => {
	const steps = [...left, ...right].map(([size]) => size);
	return [...new Set([Math.min(...steps), Math.max(...steps)])]
		.map((size) => size.toLocaleString('en'))
		.join('–');
};

// Every controller that the Glyph can be, and whose steps it sends
const AllControllers = ({ consoles }: { consoles: StickConsole[] }) => {
	const t = useText();
	const { t: any } = useTranslation();
	const controllers = useGlyphStore(({ controllers }) => controllers);
	const nameOf = (texts: string[]) => texts.map((key) => any(key)).join(': ');
	const find = ([mode, type]: [number, number]) =>
		CONTROLLERS.find((c) => c.mode === mode && c.type === type);
	const without = CONTROLLERS.filter(
		({ mode, type }) =>
			!consoles.some((c) => c.for.some(([m, t]) => m === mode && t === type)),
	);
	return (
		<>
			<Table size="sm" responsive>
				<thead>
					<tr>
						<th>{t('controllers-setting')}</th>
						<th>{t('controllers-menu')}</th>
						<th>{t('controllers-choose')}</th>
						<th>{t('controllers-steps')}</th>
					</tr>
				</thead>
				<tbody>
					{consoles.flatMap((console) =>
						console.for.map(([mode, type]) => (
							<tr key={`${mode} ${type}`}>
								<td>{nameOf(find([mode, type])?.texts ?? [])}</td>
								<td>
									{controllers.find((c) => c.mode === mode && c.type === type)
										?.label ?? '–'}
								</td>
								<td>
									<strong>{console.name}</strong>
								</td>
								<td>{stepsRange(console)}</td>
							</tr>
						)),
					)}
					<tr>
						<td>–</td>
						<td>{t('sticks-gamecube')}</td>
						<td>{t('controllers-gamecube')}</td>
						<td>{GAMECUBE_FULL}</td>
					</tr>
				</tbody>
			</Table>
			<p>
				{t('controllers-no-stick', {
					names: without.map(({ texts }) => nameOf(texts)).join(', '),
				})}
			</p>
		</>
	);
};

export const SticksTab = ({ profile, edit }: TabProps) => {
	const t = useText();
	const { consoles, ...locked } = useGlyphStore();
	const [page, setPage] = useState(1);
	const [list, setList] = useRememberedTab('glyph-sticks', 'gamecube');
	const [consoleName, setConsoleName] = useRememberedTab(
		'glyph-console',
		consoles[0].name,
	);
	const [chosen, setChosen] = useState<{ offset: number; label: string }>();
	const wider = profile.game === MELEE && profile.wavedash === 1;
	const official = profile.game === RIVALS2 && profile.rivals2Sticks === 1;
	// Tournament and Official send the same GameCube values everywhere
	const everywhere = official || profile.tournament;
	const usb = !everywhere && list === 'usb';
	const console =
		consoles.find(({ name }) => name === consoleName) ?? consoles[0];
	const inUse = useValuesInUse(profile);
	const own = usb ? inUse.usbSticks : inUse.sticks;
	const values = official
		? locked.official
		: own.map((value, offset) =>
				wider && offset in locked.wider
					? usb
						? tiltOf(locked.wider[offset])
						: locked.wider[offset]
					: value,
			);
	const full = usb ? USB_FULL : GAMECUBE_FULL;

	const box = (offset: number, label: string) => {
		const shared = {
			label,
			required: REQUIRED.includes(offset),
			disabled: official || (wider && offset in locked.wider),
		};
		if (!usb)
			return (
				<NumberBox
					key={offset}
					{...shared}
					value={values[offset]}
					onCommit={(value) =>
						edit(
							(profile) => (profile.sticks[offset] = value),
							t('offer-sticks'),
						)
					}
				/>
			);
		const tilt = values[offset];
		const [side] = sidesOf(offset);
		const sent = stepsOn(console, offset, side, tilt);
		return (
			<div key={`${console.name} ${offset}`}>
				{sent ? (
					<NumberBox
						{...shared}
						value={Math.min(sent.steps, sent.size)}
						max={sent.size}
						onFocus={() => setChosen({ offset, label })}
						onCommit={(steps) =>
							edit(
								(profile) =>
									(profile.usbSticks[offset] = Math.round(
										(steps * USB_FULL) / sent.size,
									)),
							)
						}
					/>
				) : (
					<span className="text-secondary">{t('no-right-stick')}</span>
				)}
				<div className="glyph-percent">{tilt ? percentOf(tilt) : '\u00a0'}</div>
			</div>
		);
	};
	const pair = (offset: number, label: string) => (
		<div className="d-flex gap-1">
			{box(offset, `${label}: ${t('x')}`)}
			{box(offset + 1, `${label}: ${t('y')}`)}
		</div>
	);
	const point = (offset: number, kind: string, up = 1): PlotPoint => ({
		x: values[offset],
		y: up * values[offset + 1],
		kind,
	});
	const isSet = ({ x, y }: PlotPoint) => x !== 0 || y !== 0;
	const bothSides = (points: PlotPoint[]) =>
		points
			.filter(isSet)
			.flatMap(({ x, y, kind }) => (x ? [-x, x] : [0]).map((x) => ({ x, y, kind }))); // prettier-ignore
	const labelled = (offset: number, label: string): [string, ReactNode] => [
		label,
		box(offset, label),
	];
	const labelledPair = (offset: number, label: string): [string, ReactNode] => [
		label,
		pair(offset, label),
	];

	const withoutModifier = () => (
		<Row>
			<Col md={6}>
				<Values
					rows={[
						labelled(STICK.up, t('up')),
						labelled(STICK.down, t('down')),
						labelled(STICK.left, t('left')),
						labelled(STICK.right, t('right')),
						labelledPair(STICK.diagonalUp, t('diagonal-up')),
						labelledPair(STICK.diagonalDown, t('diagonal-down')),
						...(official
							? [
									labelledPair(
										STICK.diagonalShieldDown,
										t('diagonal-shield-up'),
									),
								]
							: []),
						labelledPair(STICK.diagonalShieldDown, t('diagonal-shield-down')),
					]}
				/>
			</Col>
			<Col md={6}>
				<StickPlot
					full={full}
					whole
					points={[
						{ x: 0, y: values[STICK.up], kind: 'side' },
						{ x: 0, y: -values[STICK.down], kind: 'side' },
						{ x: -values[STICK.left], y: 0, kind: 'side' },
						{ x: values[STICK.right], y: 0, kind: 'side' },
						...bothSides([
							point(STICK.diagonalUp, 'diagonal'),
							point(STICK.diagonalDown, 'diagonal', -1),
							point(STICK.diagonalShieldDown, 'shield', -1),
							...(official ? [point(STICK.diagonalShieldDown, 'shield')] : []),
						]),
					]}
				/>
			</Col>
		</Row>
	);

	const withModifier = (start: number) => {
		const at = (key: keyof typeof MOD) => start + MOD[key];
		const cPoints = [0, 1, 2, 3, 4];
		const z = official ? OFFICIAL_Z[start] : undefined;
		return (
			<Row>
				<Col lg={6}>
					<Values
						head={[t('one-direction'), t('side'), t('up-down')]}
						rows={[
							[
								t('alone'),
								box(at('side'), t('side')),
								box(at('vertical'), t('up-down')),
							],
							[
								t('plus-a'),
								box(at('sideA'), `${t('side')} ${t('plus-a')}`),
								box(at('verticalA'), `${t('up-down')} ${t('plus-a')}`),
							],
							[
								t('plus-b'),
								box(at('sideB'), `${t('side')} ${t('plus-b')}`),
								null,
							],
							[
								t('plus-shield'),
								box(at('sideShield'), `${t('side')} ${t('plus-shield')}`),
								box(
									at('verticalShield'),
									`${t('up-down')} ${t('plus-shield')}`,
								),
							],
						]}
					/>
					<Values
						head={[t('diagonal'), t('x-y')]}
						rows={[
							labelledPair(at('diagonalA'), t('plus-a')),
							...(z ? [labelledPair(z, t('plus-z'))] : []),
							labelledPair(at('diagonalShield'), t('plus-shield')),
							labelledPair(at('diagonalShieldDown'), t('plus-shield-down')),
							...(start === STICK.modX
								? [labelledPair(STICK.modXDiagonalShieldB, t('plus-shield-b'))]
								: []),
						]}
					/>
				</Col>
				<Col lg={6}>
					<Values
						head={[t('diagonal'), t('x-y'), t('b-x-y')]}
						rows={cPoints.map((c) => {
							const label = t(`c-directions.${c}`);
							return [
								label,
								pair(at('diagonal') + 2 * c, label),
								pair(at('diagonalB') + 2 * c, `${label} ${t('plus-b')}`),
							];
						})}
					/>
					<StickPlot
						full={full}
						points={[
							{ x: values[at('side')], y: 0, kind: 'side' },
							{ x: 0, y: values[at('vertical')], kind: 'side' },
							...cPoints.map((c) => point(at('diagonal') + 2 * c, 'diagonal')),
							...cPoints.map((c) => point(at('diagonalB') + 2 * c, 'b')),
							point(at('diagonalA'), 'a'),
							point(at('diagonalShield'), 'shield'),
							...(z ? [point(z, 'z')] : []),
						].filter(isSet)}
					/>
				</Col>
			</Row>
		);
	};

	const forCStick = () => {
		const c = values[STICK.cStick];
		const sides = [
			{ x: 0, y: c, kind: 'side' },
			{ x: 0, y: -c, kind: 'side' },
			{ x: c, y: 0, kind: 'side' },
		];
		return (
			<Row>
				<Col md={6}>
					<Values
						rows={[
							labelled(STICK.cStick, t('one-direction')),
							labelledPair(STICK.cStickDiagonal, t('diagonal')),
							labelledPair(STICK.cStickModX, t('c-with-modx')),
						]}
					/>
				</Col>
				<Col md={6}>
					<StickPlot
						full={full}
						whole
						points={bothSides([
							...sides,
							point(STICK.cStickDiagonal, 'diagonal'),
							point(STICK.cStickDiagonal, 'diagonal', -1),
							point(STICK.cStickModX, 'modx'),
							point(STICK.cStickModX, 'modx', -1),
						])}
					/>
				</Col>
			</Row>
		);
	};

	return (
		<>
			<Locked profile={profile} />
			<Section title={t('page-sticks')}>
				{profile.game === MELEE && (
					<div
						className="mb-3"
						role="radiogroup"
						aria-label={t('wavedash-label')}
					>
						<LabelWithHelp id="wavedash" text={t('wavedash-label')} />
						{[0, 1].map((wavedash) => (
							<Form.Check
								inline
								key={wavedash}
								type="radio"
								id={`glyph-wavedash-${wavedash}`}
								label={t(`wavedash-options.${wavedash}`)}
								checked={profile.wavedash === wavedash}
								onChange={() =>
									edit((profile) => (profile.wavedash = wavedash))
								}
							/>
						))}
						<div className="form-text">{t('wavedash-help')}</div>
					</div>
				)}
				{profile.game === RIVALS2 && (
					<div
						className="mb-3"
						role="radiogroup"
						aria-label={t('rivals2-sticks-label')}
					>
						<LabelWithHelp id="stick-set" text={t('rivals2-sticks-label')} />
						{[0, 1].map((set) => (
							<Form.Check
								inline
								key={set}
								type="radio"
								id={`glyph-rivals2-sticks-${set}`}
								label={t(`rivals2-sticks-options.${set}`)}
								checked={profile.rivals2Sticks === set}
								onChange={() =>
									edit((profile) => (profile.rivals2Sticks = set))
								}
							/>
						))}
						<div className="form-text">{t('rivals2-sticks-help')}</div>
					</div>
				)}
				{everywhere ? (
					<p>{t('sticks-everywhere')}</p>
				) : (
					<Nav
						variant="tabs"
						className="mb-3"
						activeKey={list}
						onSelect={(key) => {
							setList(key);
							setChosen(undefined);
						}}
					>
						{['gamecube', 'usb'].map((key) => (
							<Nav.Item key={key}>
								<Nav.Link as="button" eventKey={key}>
									{t(`sticks-${key}`)}
								</Nav.Link>
							</Nav.Item>
						))}
						<Nav.Item className="align-self-center ms-2">
							<Help id="lists" />
						</Nav.Item>
					</Nav>
				)}
				<p className="mb-2">
					{t(usb ? 'sticks-usb-intro' : 'sticks-intro')}{' '}
					{official && t('official-help')} {wider && t('wider-help')}
				</p>
				{usb && (
					<div className="mb-3 col-sm-6">
						<div className="form-label d-flex align-items-center gap-2">
							{t('steps-label')}
							<Help id="steps">
								<AllControllers consoles={consoles} />
							</Help>
						</div>
						<FormSelect
							aria-label={t('steps-label')}
							value={console.name}
							onChange={(e) => setConsoleName(e.target.value)}
						>
							{consoles.map(({ name }) => (
								<option key={name}>{name}</option>
							))}
						</FormSelect>
					</div>
				)}
				<Nav
					variant="pills"
					className="mb-3"
					activeKey={page}
					onSelect={(key) => {
						setPage(Number(key));
						setChosen(undefined);
					}}
				>
					{[0, 1, 2, 3].map((i) => (
						<Nav.Item key={i}>
							<Nav.Link as="button" eventKey={i}>
								{t(`stick-pages.${i}`)}
							</Nav.Link>
						</Nav.Item>
					))}
					<Nav.Item className="align-self-center ms-2">
						<Help id="boxes" />
					</Nav.Item>
				</Nav>
				{page === 0 && withoutModifier()}
				{page === 1 && withModifier(STICK.modX)}
				{page === 2 && withModifier(STICK.modY)}
				{page === 3 && forCStick()}
				{usb && chosen && (
					<Sent
						offset={chosen.offset}
						label={`${t(`stick-pages.${page}`)}, ${chosen.label}`}
						tilt={values[chosen.offset]}
						consoles={consoles}
					/>
				)}
			</Section>
		</>
	);
};

export const ShieldsTab = ({ profile, edit }: TabProps) => {
	const t = useText();
	const { sticks } = useValuesInUse(profile);
	return (
		<>
			<Locked profile={profile} />
			<Section title={<Title page="shields" />}>
				<Row className="g-3">
					{(['light', 'mid'] as const).map((shield) => (
						<Col sm={6} key={shield}>
							<Form.Label htmlFor={`glyph-${shield}`}>
								{t(`${shield}-shield`)}
							</Form.Label>
							<NumberBox
								id={`glyph-${shield}`}
								range
								required
								value={sticks[STICK[`${shield}Shield`]]}
								onCommit={(value) =>
									edit(
										(profile) =>
											(profile.sticks[STICK[`${shield}Shield`]] = value),
										t('offer-shields'),
									)
								}
							/>
						</Col>
					))}
				</Row>
				<Form.Text>{t('shields-help')}</Form.Text>
				<Form.Check
					className="mt-3"
					type="switch"
					id="glyph-analog"
					label={t('analog-label')}
					checked={profile.analogTriggers}
					onChange={(e) =>
						edit((profile) => (profile.analogTriggers = e.target.checked))
					}
				/>
				<Form.Text>{t('analog-help')}</Form.Text>
			</Section>
		</>
	);
};

export const SocdTab = ({ profile, edit }: TabProps) => {
	const t = useText();
	const { socd } = useValuesInUse(profile);
	return (
		<>
			<Locked profile={profile} />
			<Section title={<Title page="socd" />}>
				<p>{t('socd-intro')}</p>
				<Row className="g-3">
					{AXES.map((axis) => (
						<Col sm={6} key={axis}>
							<FormSelect
								label={t(`axes.${axis}`)}
								aria-label={t(`axes.${axis}`)}
								value={socd[axis]}
								onChange={(e) => {
									const mode = Number(e.target.value);
									edit(
										(profile) => (profile.socd[axis] = mode),
										t('offer-socd'),
									);
								}}
							>
								{SOCD_MODES.filter((mode) => socdModeFits(axis, mode)).map(
									(mode) => (
										<option key={mode} value={mode}>
											{t(`socd-modes.${mode}`)}
										</option>
									),
								)}
							</FormSelect>
						</Col>
					))}
				</Row>
			</Section>
		</>
	);
};

export const ColorsTab = ({ profile, edit }: TabProps) => {
	const t = useText();
	const [chosen, setChosen] = useState(1);
	const hex = paletteHex(profile, chosen);
	const isEmpty = (color: number) =>
		color > 0 && paletteHex(profile, color) === '#000000';

	return (
		<Section title={t('page-colors')}>
			<p>{t('colors-intro')}</p>
			<div className="d-flex flex-wrap gap-2 mb-3">
				{Array.from({ length: 16 }, (_, color) => {
					const label = color
						? t('color-n', { n: color, hex: paletteHex(profile, color) })
						: t('color-none');
					return (
						<button
							key={color}
							type="button"
							className={`glyph-swatch ${color === chosen ? 'chosen' : ''}`}
							style={{ background: paletteHex(profile, color) }}
							title={label}
							aria-label={label}
							aria-pressed={color === chosen}
							onClick={() => setChosen(color)}
						>
							{color === 0 && t('color-none')}
							{isEmpty(color) && '+'}
						</button>
					);
				})}
			</div>
			<div className="d-flex gap-3 align-items-center flex-wrap mb-3">
				{chosen === 0 ? (
					<span>{t('color-none-help')}</span>
				) : (
					<label className="d-flex align-items-center gap-2">
						{t('color-label')}
						<Form.Control
							type="color"
							value={hex}
							onChange={(e) => {
								const value = parseInt(e.target.value.slice(1), 16);
								const rgb = [value >> 16, (value >> 8) & 255, value & 255];
								edit((profile) =>
									profile.palette.splice(chosen * 3, 3, ...rgb),
								);
							}}
						/>
					</label>
				)}
				{isEmpty(chosen) ? (
					<span>{t('color-empty-help')}</span>
				) : (
					<Button
						variant="secondary"
						size="sm"
						onClick={() =>
							edit((profile) => {
								for (let i = 0; i <= MB1; i++) setColorOf(profile, i, chosen);
							})
						}
					>
						{t('color-all')}
					</Button>
				)}
			</div>
			<GlyphPicture
				look={(i) => {
					if (i > MB1)
						return {
							sign: BUTTONS[i],
							name: t('color-no-light'),
							className: 'unused',
						};
					const color = colorOf(profile, i);
					const fill = paletteHex(profile, color);
					const [r, g, b] = [1, 3, 5].map((at) =>
						parseInt(fill.slice(at, at + 2), 16),
					);
					const bright = r * 0.299 + g * 0.587 + b * 0.114 > 110;
					return {
						sign: BUTTONS[i],
						name: color
							? t('color-n', { n: color, hex: fill })
							: t('color-none'),
						fill: fill === '#000000' ? '#111111' : fill,
						color: bright ? '#000000' : '#ffffff',
					};
				}}
				disabled={(i) => i > MB1 || isEmpty(chosen)}
				onClick={(i) =>
					edit((profile) =>
						setColorOf(profile, i, colorOf(profile, i) === chosen ? 0 : chosen),
					)
				}
			/>
			<Form.Text>
				<Trans
					i18nKey="Glyph:colors-help"
					components={[<NavLink key="0" to="/led-config" />]}
				/>
			</Form.Text>
		</Section>
	);
};

export const TournamentTab = ({ profile, edit, goTo }: TabProps) => {
	const t = useText();
	const sharedText = useSharedText();
	const builtIns = useGlyphStore(({ builtIns }) => builtIns);
	const { game, tournament, buttons } = profile;

	if (game !== MELEE)
		return (
			<Section title={t('page-tournament')}>
				{t('tournament-only-melee', { game: t(`games.${game}`) })}
			</Section>
		);

	const shared = sharedText(buttons);
	return (
		<Section title={<Title page="tournament" />}>
			<Form.Check
				type="switch"
				id="glyph-tournament"
				label={t('tournament-label')}
				checked={tournament}
				disabled={!!shared && !tournament}
				onChange={(e) =>
					edit((profile) => (profile.tournament = e.target.checked))
				}
			/>
			{shared && (
				<Alert variant="warning" className="mt-2">
					{t('tournament-first', { shared })}{' '}
					<Button
						variant="link"
						className="alert-link p-0"
						onClick={() => goTo('buttons')}
					>
						{t('page-buttons')}
					</Button>
				</Alert>
			)}
			<Table className="mt-3">
				<tbody>
					{[0, 1, 2, 3, 4].map((rule) => (
						<tr key={rule}>
							<td className="glyph-mark">
								{rule === 0 && shared ? '✗' : tournament ? '✓' : '–'}
							</td>
							<td>{t(`tournament-rules.${rule}`)}</td>
						</tr>
					))}
				</tbody>
			</Table>
			{hasOwnValues(profile, builtIns) && (
				<p>{t(tournament ? 'own-values-unused' : 'own-values-used')}</p>
			)}
			<Form.Text>{t('tournament-disclaimer')}</Form.Text>
		</Section>
	);
};
