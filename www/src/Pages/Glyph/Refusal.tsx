import { Alert, Button } from 'react-bootstrap';

import { GlyphReply } from '../../Store/useGlyphStore';
import useText from './useText';

type Props = {
	reply: GlyphReply;
	name?: string; // of the Profile it is about
	onTurnOff: () => void;
};

// Why the Glyph did not take the settings. It checks them all itself.
const Refusal = ({ reply: { error }, name, onTurnOff }: Props) => {
	const t = useText();
	const what = t(`refused.${error}`);
	return (
		<Alert variant="danger" className="mb-2">
			<strong>{t('refused-title')}</strong>
			<div>{name ? t('refused-where', { name, what }) : what}</div>
			{error?.startsWith('rule') && (
				<Button
					className="mt-2"
					size="sm"
					variant="warning"
					onClick={onTurnOff}
				>
					{t('refused-turn-off', { name })}
				</Button>
			)}
		</Alert>
	);
};

export default Refusal;
