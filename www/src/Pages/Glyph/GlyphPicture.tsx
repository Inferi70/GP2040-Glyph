import { CSSProperties } from 'react';

import { BUTTONS, MB1, SPOTS } from './data';
import useText from './useText';

type Look = {
	sign: string;
	name: string;
	className?: string;
	fill?: string;
	color?: string;
};

type Props = {
	look: (button: number) => Look;
	onClick: (button: number) => void;
	disabled?: (button: number) => boolean;
};

// A picture of the Glyph with buttons to click
const GlyphPicture = ({ look, onClick, disabled = () => false }: Props) => {
	const t = useText();
	return (
		<svg
			className="glyph-picture"
			viewBox="0 -1 128 66"
			role="group"
			aria-label={t('picture-label')}
		>
			<rect className="screen" x="73" y="0.6" width="14" height="7" rx="0.8" />
			{BUTTONS.map((button, i) => {
				const [x, y] = SPOTS[i];
				const { sign, name, className = '', fill, color } = look(i);
				const style: CSSProperties = { fill };
				const click = () => !disabled(i) && onClick(i);
				return (
					<g
						key={button}
						className={className}
						role="button"
						tabIndex={disabled(i) ? -1 : 0}
						aria-disabled={disabled(i)}
						aria-label={`${button}: ${name}`}
						onClick={click}
						onKeyDown={(e) => {
							if (e.key !== 'Enter' && e.key !== ' ') return;
							e.preventDefault();
							click();
						}}
					>
						<title>{`${button}: ${name}`}</title>
						{i >= MB1 ? (
							<rect
								x={x - 4.6}
								y={y - 3}
								width="9.2"
								height="6"
								rx="1.5"
								style={style}
							/>
						) : (
							<circle
								cx={x}
								cy={y}
								r={button === 'LT6' ? 5 : 4.35}
								style={style}
							/>
						)}
						<text
							x={x}
							y={y}
							style={{ fill: color }}
							className={['medium', 'long'][sign.length - 4] ?? ''}
						>
							{sign}
						</text>
					</g>
				);
			})}
		</svg>
	);
};

export default GlyphPicture;
