import { useEffect, useState, useRef, useContext } from 'react';
import { AppContext } from '../Contexts/AppContext';
import { Alert, Button, Form, Col } from 'react-bootstrap';
import { useTranslation } from 'react-i18next';
import merge from 'lodash/merge';
import cloneDeep from 'lodash/cloneDeep';

import Section from '../Components/Section';
import WebApi from '../Services/WebApi';
import { hexToInt } from '../Services/Utilities';
import useGlyphStore, {
	getGlyphOptions,
	setGlyphOptions,
} from '../Store/useGlyphStore';
import Refusal from './Glyph/Refusal';

const FILE_EXTENSION = '.gp2040';
const FILENAME = 'gp2040ce_backup_{DATE}' + FILE_EXTENSION;

const API_BINDING = {
	display: {
		get: WebApi.getDisplayOptions,
		set: WebApi.setDisplayOptions,
	},
	splash: {
		get: WebApi.getSplashImage,
		set: WebApi.setSplashImage,
	},
	gamepad: {
		get: WebApi.getGamepadOptions,
		// The board sends the USB IDs as hex text, but takes them as numbers
		set: (options) =>
			WebApi.setGamepadOptions({
				...options,
				usbVendorID: hexToInt(options.usbVendorID),
				usbProductID: hexToInt(options.usbProductID),
			}),
	},
	keyboard: {
		get: WebApi.getKeyMappings,
		set: WebApi.setKeyMappings,
	},
	ledOptions: {
		get: WebApi.getLedOptions,
		set: WebApi.setLedOptions,
	},
	ledAnimations: {
		get: WebApi.getAnimationOptions,
		set: WebApi.setAnimationOptions,
	},
	ledLayout: {
		get: WebApi.getLightsDataOptions,
		set: WebApi.setLightsDataOptions,
	},
	macros: {
		get: WebApi.getMacroAddonOptions,
		set: WebApi.setMacroAddonOptions,
	},
	pins: {
		get: WebApi.getPinMappings,
		set: WebApi.setPinMappings,
	},
	profiles: {
		get: WebApi.getProfileOptions,
		set: WebApi.setProfileOptions,
	},
	profileKeyboard: {
		get: WebApi.getProfileKeyMappings,
		set: WebApi.setProfileKeyMappings,
	},
	heTrigger: {
		get: WebApi.getHETriggerCalibrations,
		set: WebApi.setHETriggerCalibrations,
	},
	addons: {
		get: WebApi.getAddonsOptions,
		set: WebApi.setAddonsOptions,
	},
	// new api, add it here
	// "example":	{get: WebApi.getNewAPI,			set: WebApi.setNewAPI},
};

// The Glyph has no Hall-effect triggers, and does not save their settings
const { heTrigger, ...SHARED_API_BINDING } = API_BINDING;
const GLYPH_API_BINDING = {
	...SHARED_API_BINDING,
	glyph: { get: getGlyphOptions, set: setGlyphOptions },
	// Not its pins. They are fixed, and the screen's are in there too
	usbPort: {
		get: async (setLoading) => {
			const { peripheral } = await WebApi.getPeripheralOptions(setLoading);
			const { enabled, disablePulldowns } = peripheral.usb0;
			return { enabled, disablePulldowns };
		},
		set: (usb0) => WebApi.setPeripheralOptions({ peripheral: { usb0 } }),
	},
};

export default function BackupPage() {
	const { isGlyph, load: loadGlyph } = useGlyphStore();
	const apiBinding = isGlyph ? GLYPH_API_BINDING : API_BINDING;
	const [glyphRefusal, setGlyphRefusal] = useState(null);
	const [failed, setFailed] = useState([]); // the parts that could not be restored

	const inputFileSelect = useRef();

	const [optionState, setOptionStateData] = useState({});
	const [reading, setReading] = useState(true);
	const [importOptions, setImportOptions] = useState({});
	const [exportOptions, setExportOptions] = useState({});

	const [noticeMessage, setNoticeMessage] = useState('');
	const [saveMessage, setSaveMessage] = useState('');
	const [loadMessage, setLoadMessage] = useState('');
	const { setLoading } = useContext(AppContext);

	const { t } = useTranslation('');

	const readOptions = async () => {
		setReading(true);
		let exportData = {};
		for (const [key, func] of Object.entries(apiBinding)) {
			try {
				exportData[key] = await func.get(setLoading);
			} catch (error) {
				console.error(error);
			}
		}
		setOptionStateData((prev) => ({ ...prev, ...exportData }));
		setReading(false);
	};
	// A backup must not leave out what it was asked for
	const missing = Object.keys(apiBinding).filter(
		(key) => exportOptions[key] && optionState[key] === undefined,
	);

	useEffect(() => {
		readOptions();

		let defaults = {};
		for (const [key] of Object.entries(apiBinding)) {
			defaults[key] = true;
		}
		setImportOptions(defaults);
		setExportOptions(defaults);
	}, [apiBinding]);

	// The Glyph takes all of it or nothing, and says why not
	const restoreGlyph = async (options) => {
		const reply = await setGlyphOptions(options);
		if (!reply.success) {
			setGlyphRefusal({ reply, options });
		} else {
			await loadGlyph(); // the Glyph page may still have the old ones
		}
		const glyph = await getGlyphOptions();
		setOptionStateData((prev) => ({ ...prev, glyph }));
		return reply.success;
	};

	const validateValues = (data, nextData) => {
		// Handle array cases - always use backup data for arrays to allow clearing
		if (Array.isArray(nextData)) {
			return nextData;
		}

		return merge(cloneDeep(data), nextData);
	};

	// Returns the parts that failed
	const setOptionsToAPIStorage = async (options) => {
		setGlyphRefusal(null);
		const failed = [];
		for (const [key, func] of Object.entries(apiBinding)) {
			const values = options[key];
			if (values) {
				try {
					const result = await (key === 'glyph' ? restoreGlyph : func.set)(
						values,
					);
					// Most of them do not throw, but return false, nothing or the board's error
					if (!result || result.error) failed.push(key);
				} catch (error) {
					console.error(error);
					failed.push(key);
				}
			}
		}
		return failed;
	};

	const handleSave = async () => {
		let exportData = {};
		for (const [key, value] of Object.entries(exportOptions)) {
			if (value && optionState[key] !== undefined) {
				exportData[key] = optionState[key];
			}
		}

		const fileDate = new Date().toISOString().replace(/[^0-9]/g, '');
		const name = FILENAME.replace('{DATE}', fileDate);
		const json = JSON.stringify(exportData);
		const file = new Blob([json], { type: 'text/json;charset=utf-8' });

		let a = document.createElement('a');
		a.href = URL.createObjectURL(file);
		a.download = name;
		a.innerHTML = 'Save Backup';

		let container = document.getElementById('root');
		container.appendChild(a);

		a.click();
		a.remove();

		setSaveMessage(t('BackupPage:saved-success-message', { name }));

		setTimeout(() => {
			setSaveMessage('');
		}, 5000);
	};

	const handleFileSelect = (ev) => {
		const input = ev.target;
		if (!input) {
			setNoticeMessage(`Unknown browser error, missing event data!`);
			return;
		}
		if (input.files.length === 0) {
			setNoticeMessage(`No files are loaded.`);
			return;
		}

		const fileName = input.files[0].name;

		let reader = new FileReader();
		reader.onload = async function () {
			let fileData = undefined;
			try {
				fileData = JSON.parse(reader.result);
			} catch (e) {
				// error dialog
				setNoticeMessage(`Failed to parse data for ${fileName}!`);
				return;
			}
			if (!fileData) {
				setNoticeMessage(`No file data found for ${fileName}`);
				return;
			}

			let filteredData = {};
			for (const [key, value] of Object.entries(importOptions)) {
				if (value && fileData[key] !== undefined) {
					// The Glyph's Profiles are not mixed with the ones it has now
					const validData =
						key === 'glyph'
							? fileData[key]
							: validateValues(optionState[key], fileData[key]);
					filteredData[key] = validData;
				}
			}

			if (Object.keys(filteredData).length > 0) {
				const nextOptions = { ...optionState, ...filteredData };
				setOptionStateData(nextOptions);

				setLoadMessage(`Loading ${fileName}...`);
				setNoticeMessage('');
				setFailed([]);

				// write to internal storage
				const failed = await setOptionsToAPIStorage(filteredData); // Only send the filtered data, not the entire state
				setFailed(failed);
				setLoadMessage(failed.length > 0 ? '' : `Loaded ${fileName}`);

				setTimeout(() => {
					setLoadMessage('');
				}, 5000);
			}
		};
		reader.onerror = () => {
			setNoticeMessage(`Error occured while reading ${fileName}.`);
		};
		reader.readAsText(input.files[0]);
	};

	return (
		<>
			<Section title={t('BackupPage:save-header-text')}>
				<Col>
					<Form.Group className={'row mb-3'}>
						<div className={'col'}>
							{Object.entries(apiBinding).map(([key]) => (
								<Form.Check
									id={`export_${key}`}
									key={`export_${key}`}
									label={t('BackupPage:save-export-option-label', {
										api: t(`BackupPage:api-${key}-text`),
									})}
									type={'checkbox'}
									checked={exportOptions[key] ?? false}
									onChange={() => {
										setExportOptions((prev) => ({
											...prev,
											[key]: !prev[key],
										}));
									}}
								/>
							))}
						</div>
					</Form.Group>
					{!reading && missing.length > 0 && (
						<Alert variant="danger">
							{t('BackupPage:missing-text', {
								names: missing
									.map((key) => t(`BackupPage:api-${key}-text`))
									.join(', '),
							})}{' '}
							<Button size="sm" onClick={readOptions}>
								{t('Common:try-again')}
							</Button>
						</Alert>
					)}
					<div
						style={{
							display: 'flex',
							flexDirection: 'row',
						}}
					>
						<Button
							type="submit"
							onClick={handleSave}
							disabled={reading || missing.length > 0}
						>
							{t('Common:button-save-label')}
						</Button>
						<div
							style={{
								height: '100%',
								paddingLeft: 24,
								fontWeight: 600,
								color: 'darkcyan',
								alignSelf: 'center',
							}}
						>
							{saveMessage ? saveMessage : null}
						</div>
					</div>
				</Col>
			</Section>
			<Section title={t('BackupPage:load-header-text')}>
				{glyphRefusal && (
					<Refusal
						reply={glyphRefusal.reply}
						name={
							glyphRefusal.options.profiles?.[glyphRefusal.reply.profile]?.name
						}
						onTurnOff={async () => {
							const options = cloneDeep(glyphRefusal.options);
							options.profiles[glyphRefusal.reply.profile].tournament = false;
							const failed = await setOptionsToAPIStorage({ glyph: options });
							setFailed((prev) => [
								...prev.filter((key) => key !== 'glyph'),
								...failed,
							]);
						}}
					/>
				)}
				{failed.length > 0 && (
					<Alert variant="danger">
						{t('BackupPage:failed-text', {
							names: failed
								.map((key) => t(`BackupPage:api-${key}-text`))
								.join(', '),
						})}
					</Alert>
				)}
				<div className="alert alert-warning">
					{t(`BackupPage:pin-version-warning-text`)}
				</div>
				<Col>
					<Form.Group className={'row mb-3'}>
						<div className={'col'}>
							{Object.entries(apiBinding).map(([key]) => (
								<Form.Check
									id={`import_${key}`}
									key={`import_${key}`}
									label={t('BackupPage:load-export-option-label', {
										api: t(`BackupPage:api-${key}-text`),
									})}
									type={'checkbox'}
									checked={importOptions[key] ?? false}
									onChange={() => {
										setImportOptions((prev) => ({
											...prev,
											[key]: !prev[key],
										}));
									}}
								/>
							))}
						</div>
					</Form.Group>
					<input
						ref={inputFileSelect}
						type={'file'}
						accept={FILE_EXTENSION}
						style={{ display: 'none' }}
						onChange={handleFileSelect.bind(this)}
					/>
					<div
						style={{
							display: 'flex',
							flexDirection: 'row',
						}}
					>
						<Button
							onClick={() => {
								inputFileSelect.current.click();
							}}
						>
							{t('Common:button-load-label')}
						</Button>
						<div
							style={{
								height: '100%',
								paddingLeft: 24,
								fontWeight: 600,
								color: 'darkcyan',
								alignSelf: 'center',
							}}
						>
							<span>{loadMessage ? loadMessage : null}</span>
							<span style={{ color: 'red', fontWeight: 'bold' }}>
								{noticeMessage ? noticeMessage : null}
							</span>
						</div>
					</div>
				</Col>
			</Section>
		</>
	);
}
