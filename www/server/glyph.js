// Lets the development server act as a Glyph: BOARD=GlyphMK6 npm run dev
// The settings go through the firmware's own code, so build the PC tests first
// (see tests/glyph/CMakeLists.txt). They are forgotten when the server stops.
import { execFileSync } from 'child_process';
import { fileURLToPath } from 'url';

const program = fileURLToPath(
	new URL('../../build/tests/web_dev', import.meta.url),
);
let settings = '';

const run = (sent = '') => {
	const input = `${settings}\n${sent}\n`;
	const lines = execFileSync(program, { input }).toString().split('\n');
	settings = lines[0];
	return lines;
};

export default (app) => {
	app.get('/api/getFirmwareVersion', (req, res) =>
		res.send({
			version: 'local-dev-server',
			boardConfigLabel: 'Glyph',
			boardConfigFileName: 'GP2040-CE_local-dev-server_GlyphMK6',
			boardConfig: 'GlyphMK6',
		}),
	);
	app.get('/api/getGlyphOptions', (req, res) =>
		res.type('json').send(run()[0]),
	);
	app.get('/api/getGlyphBuiltIns', (req, res) =>
		res.type('json').send(run()[1]),
	);
	app.get('/api/getGlyphConsoles', (req, res) =>
		res.type('json').send(run()[3]),
	);
	app.post('/api/setGlyphOptions', (req, res) =>
		res.type('json').send(run(JSON.stringify(req.body))[2]),
	);
};
