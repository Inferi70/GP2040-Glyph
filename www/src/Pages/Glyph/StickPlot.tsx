import { GAMECUBE_FULL, percentOf } from './data';
import useText from './useText';

export type PlotPoint = { x: number; y: number; kind: string };

const COLORS: Record<string, string> = {
	side: '#198754',
	diagonal: 'var(--bs-primary)',
	b: '#0d6efd',
	a: '#ab6b00',
	shield: '#fd7e14',
	modx: '#0d6efd',
	z: '#6f42c1',
};

type Props = {
	points: PlotPoint[]; // up and right positive
	whole?: boolean; // or only up and right
	full?: number; // the value at the edge
};

const StickPlot = ({ points, whole = false, full = GAMECUBE_FULL }: Props) => {
	const t = useText();
	const usb = full !== GAMECUBE_FULL;
	const place = (value: number) => (value / full) * 127;
	const shown = (value: number) =>
		usb ? percentOf(Math.abs(value)) : Math.abs(value);
	const kinds = [...new Set(points.map(({ kind }) => kind))];
	return (
		<div className="glyph-plot">
			<svg
				viewBox={whole ? '-134 -134 268 268' : '-8 -134 142 142'}
				role="img"
				aria-label={t('plot-label')}
			>
				<g fill="none" stroke="currentColor" strokeWidth={whole ? 1.2 : 0.6}>
					<path d="M-130 0H130M0 -130V130" />
					<circle r="127" opacity=".4" />
					{!usb && <circle r="80" opacity=".4" />}
				</g>
				{points.map(({ x, y, kind }, i) => (
					<circle
						key={i}
						cx={place(x)}
						cy={-place(y)}
						r={whole ? 5 : 2.6}
						fill={COLORS[kind]}
					>
						<title>{`${t(`plot-${kind}`)}: ${shown(x)}, ${shown(y)}`}</title>
					</circle>
				))}
			</svg>
			<div className="form-text">
				{kinds.map((kind) => (
					<span key={kind} className="me-2 text-nowrap">
						<span className="dot" style={{ background: COLORS[kind] }} />
						{t(`plot-${kind}`)}
					</span>
				))}
			</div>
		</div>
	);
};

export default StickPlot;
