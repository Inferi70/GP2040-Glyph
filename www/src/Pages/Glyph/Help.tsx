import { ReactNode, useState } from 'react';
import { Button, Modal } from 'react-bootstrap';
import { useTranslation } from 'react-i18next';

type Texts = {
	title: string;
	intro?: string[];
	items?: [string, string][];
	notes?: string[];
};

// A ? that opens an explanation: help.<id> in the texts, with anything else,
// such as a table, between its items and its notes
const Help = ({ id, children }: { id: string; children?: ReactNode }) => {
	const { t } = useTranslation('Glyph');
	const [show, setShow] = useState(false);
	const texts = t(`Glyph:help.${id}`, { returnObjects: true }) as Texts;
	const { title, intro = [], items = [], notes = [] } = texts;
	const label = t('Glyph:help-label', { title });

	return (
		<>
			<Button
				variant="outline-primary"
				className="glyph-help"
				aria-label={label}
				title={label}
				onClick={() => setShow(true)}
			>
				?
			</Button>
			<Modal
				scrollable
				size="lg"
				show={show}
				onHide={() => setShow(false)}
				aria-label={title}
			>
				<Modal.Header closeButton>
					<Modal.Title>{title}</Modal.Title>
				</Modal.Header>
				<Modal.Body className="glyph-help-text">
					{intro.map((text) => (
						<p key={text}>{text}</p>
					))}
					{items.length > 0 && (
						<dl className="row mb-0">
							{items.map(([term, text]) => (
								<div className="d-sm-flex mb-2" key={term}>
									<dt className="col-sm-4 pe-3">{term}</dt>
									<dd className="col-sm-8 mb-0">{text}</dd>
								</div>
							))}
						</dl>
					)}
					{children}
					{notes.map((text) => (
						<p key={text} className="mt-2 mb-0">
							{text}
						</p>
					))}
				</Modal.Body>
			</Modal>
		</>
	);
};

export default Help;
