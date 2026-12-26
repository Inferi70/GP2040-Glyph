import { useState } from 'react';
import { Form } from 'react-bootstrap';

type Props = {
	id?: string;
	label?: string;
	value: number;
	max?: number;
	required?: boolean; // or 0, shown as an empty box
	range?: boolean;
	disabled?: boolean;
	onCommit: (value: number) => void;
	onFocus?: () => void;
};

// Reports a value once, when it is finished
const NumberBox = ({
	id,
	label,
	value,
	max = 127,
	required = false,
	range = false,
	disabled,
	onCommit,
	onFocus,
}: Props) => {
	const [text, setText] = useState<string>();
	const min = required ? 1 : 0;

	const commit = () => {
		if (text === undefined) return;
		setText(undefined);
		if (text === '' && required) return;
		const next = Math.min(max, Math.max(min, Math.round(Number(text)) || 0));
		if (next !== value) onCommit(next);
	};
	const shared = {
		id,
		'aria-label': label,
		min,
		max,
		disabled,
		value: text ?? (value || ''),
		onChange: (e: React.ChangeEvent<HTMLInputElement>) =>
			setText(e.target.value),
		onBlur: commit,
		onFocus,
	};

	return range ? (
		<div className="d-flex align-items-center gap-2">
			<Form.Range {...shared} onPointerUp={commit} onKeyUp={commit} />
			<strong className="glyph-number text-end">{shared.value}</strong>
		</div>
	) : (
		<Form.Control
			{...shared}
			className={`glyph-number ${max > 999 ? 'wide' : ''}`}
			size="sm"
			type="number"
			inputMode="numeric"
			placeholder="–"
			onKeyDown={(e) => e.key === 'Enter' && commit()}
		/>
	);
};

export default NumberBox;
