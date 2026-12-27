import { useEffect, useState } from 'react';
import {
	Alert,
	Badge,
	Button,
	Col,
	Form,
	ListGroup,
	Nav,
	Row,
} from 'react-bootstrap';

import useGlyphStore, { GlyphReply } from '../../Store/useGlyphStore';
import { useRememberedTab } from '../../Hooks/useRememberedTab';
import { GlyphProfile, MAX_PROFILES, MELEE } from './data';
import {
	ButtonsTab,
	ColorsTab,
	ProfileTab,
	ShieldsTab,
	SocdTab,
	SticksTab,
	TabProps,
	TournamentTab,
} from './tabs';
import Refusal from './Refusal';
import useText from './useText';
import './index.scss';

const PAGES = {
	profile: ProfileTab,
	buttons: ButtonsTab,
	sticks: SticksTab,
	shields: ShieldsTab,
	socd: SocdTab,
	colors: ColorsTab,
	tournament: TournamentTab,
};

type Offer = { rule: string; change: (profile: GlyphProfile) => void };

export default function GlyphPage() {
	const t = useText();
	const { draft, saved, builtIns, load, change, undo, save } = useGlyphStore();
	const [chosen, setChosen] = useState<number>();
	const [page, setPage] = useRememberedTab('glyph', 'profile');
	const [offer, setOffer] = useState<Offer>();
	const [reply, setReply] = useState<GlyphReply>();
	const [status, setStatus] = useState('');
	const [saving, setSaving] = useState(false);
	const [failed, setFailed] = useState(false);

	const start = () => {
		setFailed(false);
		load().catch(() => setFailed(true));
	};
	useEffect(() => {
		// Changes that are not saved yet stay while other pages are open
		if (draft === saved) start();
	}, []);

	if (failed)
		return (
			<Alert variant="danger">
				{t('load-error')}{' '}
				<Button size="sm" onClick={start}>
					{t('Common:try-again')}
				</Button>
			</Alert>
		);
	if (!draft)
		return (
			<div className="d-flex justify-content-center align-items-center loading">
				<div className="spinner-border" role="status" />
			</div>
		);

	const { profiles, activeProfile } = draft;
	const index = Math.min(chosen ?? activeProfile, profiles.length - 1);
	const profile = profiles[index];
	const isSaved = draft === saved;

	const select = (index: number) => {
		setChosen(index);
		setOffer(undefined);
	};
	const goTo = (page: string | null) => {
		setPage(page);
		setOffer(undefined);
	};
	const clearMessages = () => {
		setOffer(undefined);
		setReply(undefined);
		setStatus('');
	};
	const edit: TabProps['edit'] = (edit, brokenRule) => {
		clearMessages();
		if (brokenRule && profile.tournament)
			setOffer({ rule: brokenRule, change: edit });
		else change(({ profiles }) => edit(profiles[index]));
	};
	const acceptOffer = () => {
		change(({ profiles }) => {
			profiles[index].tournament = false;
			offer?.change(profiles[index]);
		});
		clearMessages();
	};
	const add = (builtIn: number) => {
		change(({ profiles }) => profiles.push(structuredClone(builtIns[builtIn])));
		select(profiles.length);
		setPage('profile');
	};
	const handleSave = async () => {
		clearMessages();
		setSaving(true);
		setStatus(t('saving'));
		try {
			const reply = await save();
			setStatus('');
			if (reply.success) return;
			setReply(reply);
			if (reply.profile !== undefined && reply.profile >= 0)
				setChosen(reply.profile);
		} catch {
			setStatus(t('save-failed'));
		} finally {
			setSaving(false);
		}
	};

	const Page = PAGES[page as keyof typeof PAGES];
	const addProfile = (
		<Form.Select
			className="mt-2"
			value=""
			aria-label={t('add-label', { count: profiles.length, max: MAX_PROFILES })}
			disabled={profiles.length >= MAX_PROFILES}
			onChange={(e) => add(Number(e.target.value))}
		>
			<option value="" disabled>
				{t('add-label', { count: profiles.length, max: MAX_PROFILES })}
			</option>
			{builtIns.map(({ name }, i) => (
				<option key={name} value={i}>
					{t('add-based-on', { name })}
				</option>
			))}
		</Form.Select>
	);

	return (
		<Row className="glyph-page">
			<Col md={3} className="mb-3">
				<ListGroup className="d-none d-md-flex">
					{profiles.map(({ name }, i) => (
						<ListGroup.Item
							action
							key={i}
							active={i === index}
							className="d-flex align-items-center gap-2"
							onClick={() => select(i)}
						>
							<span className="text-break">{name}</span>
							{i === activeProfile && (
								<Badge bg="secondary" className="ms-auto">
									{t('in-use-label')}
								</Badge>
							)}
						</ListGroup.Item>
					))}
				</ListGroup>
				<Form.Select
					className="d-md-none"
					aria-label={t('profile-label')}
					value={index}
					onChange={(e) => select(Number(e.target.value))}
				>
					{profiles.map(({ name }, i) => (
						<option key={i} value={i}>
							{name}
							{i === activeProfile && ` (${t('in-use-label')})`}
						</option>
					))}
				</Form.Select>
				{addProfile}
			</Col>
			<Col md={9}>
				<div className="d-flex align-items-center gap-2 mb-2">
					<h1 className="m-0 text-break">{profile.name}</h1>
					{profile.game === MELEE && (
						<Badge bg={profile.tournament ? 'success' : 'secondary'}>
							{t(profile.tournament ? 'tournament-on' : 'tournament-off')}
						</Badge>
					)}
				</div>
				<Nav
					variant="tabs"
					className="mb-3 d-none d-md-flex"
					activeKey={page}
					onSelect={goTo}
				>
					{Object.keys(PAGES).map((key) => (
						<Nav.Item key={key}>
							<Nav.Link as="button" eventKey={key}>
								{t(`page-${key}`)}
							</Nav.Link>
						</Nav.Item>
					))}
				</Nav>
				<Form.Select
					className="mb-3 d-md-none"
					aria-label={t('page-label')}
					value={page}
					onChange={(e) => goTo(e.target.value)}
				>
					{Object.keys(PAGES).map((key) => (
						<option key={key} value={key}>
							{t(`page-${key}`)}
						</option>
					))}
				</Form.Select>

				<Page
					key={index}
					profile={profile}
					index={index}
					edit={edit}
					goTo={goTo}
					select={select}
				/>

				<div className="glyph-save">
					{offer && (
						<Alert variant="warning" className="mb-2">
							<strong>{t('offer-title')}</strong>
							<div>{offer.rule}</div>
							<div className="mt-2 d-flex gap-2 flex-wrap">
								<Button size="sm" variant="warning" onClick={acceptOffer}>
									{t('offer-accept')}
								</Button>
								<Button size="sm" variant="secondary" onClick={clearMessages}>
									{t('offer-refuse')}
								</Button>
							</div>
						</Alert>
					)}
					{reply && (
						<Refusal
							reply={reply}
							name={profiles[reply.profile ?? -1]?.name}
							onTurnOff={() => {
								change(
									({ profiles }) =>
										(profiles[reply.profile as number].tournament = false),
								);
								handleSave();
							}}
						/>
					)}
					<div className="d-flex align-items-center gap-2 flex-wrap">
						{/* Saving now would drop the change that the question is about */}
						<Button
							onClick={handleSave}
							disabled={saving || offer !== undefined}
						>
							{t('save-label')}
						</Button>
						<Button
							variant="secondary"
							onClick={() => {
								clearMessages();
								undo();
							}}
						>
							{t('undo-label')}
						</Button>
						<span className="text-secondary" role="status">
							{status || t(isSaved ? 'all-saved' : 'not-saved')}
						</span>
					</div>
				</div>
			</Col>
		</Row>
	);
}
