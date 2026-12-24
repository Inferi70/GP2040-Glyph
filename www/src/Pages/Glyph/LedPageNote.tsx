import { Trans } from 'react-i18next';
import { NavLink } from 'react-router-dom';

// The lights are on no pin of upstream's, so its picture cannot colour them
const LedPageNote = () => (
	<p>
		<Trans
			i18nKey="Glyph:led-page-layout"
			components={[<NavLink key="0" to="/" />]}
		/>
	</p>
);

export default LedPageNote;
