import { useTranslation } from 'react-i18next';

// React escapes already, so a name or "Z / R1" goes in as it is
const useText = () => {
	const { t } = useTranslation('Glyph');
	return (key: string, values: object = {}) =>
		t(`Glyph:${key}`, { ...values, interpolation: { escapeValue: false } });
};

export default useText;
