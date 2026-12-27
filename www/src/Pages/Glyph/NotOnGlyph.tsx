import { Badge, Form } from 'react-bootstrap';
import useText from './useText';

// Why upstream's setting above it cannot be used on a Glyph
const NotOnGlyph = ({ id }: { id: string }) => {
	const t = useText();
	return (
		<Form.Text className="d-flex align-items-baseline gap-2">
			<Badge bg="warning" text="dark" pill aria-hidden>
				!
			</Badge>
			<span>{t(id)}</span>
		</Form.Text>
	);
};

export default NotOnGlyph;
