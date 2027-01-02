'use strict';
// Writes docs/test-record.txt. A record is only written from a run that
// happened: there is no way to pass a result in.

const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const { run } = require('./run');
const { isFile, scriptEnvironment } = require('./settings');
const { ppmToPng } = require('./png');
const { withFolder } = require('./temporary');
const { readOrigin, checkInstall } = require('./checks');
const { readPackage, programOf } = require('./package');
const remote = require('./remote');

const RECORD = 'docs/test-record.txt';
const SCREENSHOT = 'docs/screenshot.png';

/** Run scripts/kanso-app-smoke.sh for one program. */
async function smoke(program, settings, folder, options = {}) {
	const script = path.join(settings.osDir, 'scripts/kanso-app-smoke.sh');
	if (!isFile(script))
		throw new Error(`${script} is missing. Set the Kanso OS checkout.`);
	if (!remote.isLoopback(settings)) {
		throw new Error('kanso-app-smoke.sh tests a QEMU guest on this computer. '
			+ `The machine in the settings is ${settings.host}.`);
	}
	const user = settings.sessionUser ? ['--user', settings.sessionUser] : [];
	const done = await run('sh', [script, '--port', String(settings.port),
		'--monitor', settings.monitor, '--out', folder, ...user, program],
	{ env: scriptEnvironment(settings), signal: options.signal,
		onOutput: options.onOutput });
	return { ok: done.code === 0, output: (done.stdout + done.stderr).trim() };
}

/** The picture the smoke test took. It is a .ppm when Python has no Pillow. */
function screenshot(folder, program) {
	const png = path.join(folder, `${program}.png`);
	if (isFile(png))
		return fs.readFileSync(png);
	const ppm = path.join(folder, `${program}.ppm`);
	return isFile(ppm) ? ppmToPng(fs.readFileSync(ppm)) : null;
}

function today() {
	const now = new Date();
	const two = number => String(number).padStart(2, '0');
	return `${now.getFullYear()}-${two(now.getMonth() + 1)}-${two(now.getDate())}`;
}

function recordText(fields, notes) {
	const lines = Object.entries(fields).map(([key, value]) => `${key}: ${value}`);
	return lines.join('\n') + '\n\n' + notes.join('\n') + '\n';
}

/**
 * Copy a package to the test machine. One the installer would refuse is not
 * copied: it may hold files that belong to the system.
 */
async function deployPackage(file, settings, options = {}) {
	const check = await checkInstall(file, settings, options);
	if (check.status !== 'pass') {
		const why = check.findings.map(finding => finding.message);
		throw new Error(['Not copied: the installation check did not pass.',
			...why, check.note].filter(Boolean).join('\n'));
	}
	await remote.deploy(file, settings, options);
}

/**
 * Copy the package to the test machine, test it, and write the record when the
 * test is good. Resolves with { ok, output, file }.
 */
async function testPackage(app, file, settings, options = {}) {
	const say = options.onOutput || (() => {});
	const info = await readPackage(settings.kpac, file);
	const program = programOf(app, info);
	if (!program)
		throw new Error('The package has no program in /usr/bin.');
	const machine = await remote.about(settings);
	say(`Copying ${info.name} ${info.version} to ${remote.machineLine(machine)}\n`);
	await deployPackage(file, settings, options);
	const origin = await readOrigin(file, settings);
	const fields = {
		date: today(), commit: origin ? origin.commit : 'not recorded',
		version: info.version, machine: remote.machineLine(machine),
	};
	const tested = app.window
		? await testWindow(app, program, settings, options)
		: { ok: true, output: '',
			result: `--version ${await remote.versionLine(program, settings)}` };
	if (!tested.ok)
		return { ok: false, output: tested.output, file: '' };
	if (options.writeRecord === false)
		return { ok: true, output: tested.output || tested.result, file: '' };
	fields.result = tested.result;
	if (tested.picture)
		fields.screenshot = SCREENSHOT;
	const target = path.join(app.dir, RECORD);
	fs.mkdirSync(path.dirname(target), { recursive: true });
	if (tested.picture)
		fs.writeFileSync(path.join(app.dir, SCREENSHOT), tested.picture);
	fs.writeFileSync(target, recordText(fields, notes(file, app, program, origin)));
	return { ok: true, output: tested.output, file: target };
}

/**
 * A record for a test that a person does, on a real PC for example. The
 * machine and the result are left empty, so the folder check goes on asking
 * for them until that person has filled them in.
 */
function blankRecord(app, commit) {
	return recordText({ date: today(), commit, version: app.version,
		machine: '', result: '', ...(app.window ? { screenshot: SCREENSHOT } : {}) },
	['Checked      ', 'Not tested   ']);
}

async function testWindow(app, program, settings, options) {
	return withFolder('kanso-smoke-', async folder => {
		const tested = await smoke(program, settings, folder, options);
		if (!tested.ok)
			return tested;
		const picture = screenshot(folder, program);
		if (!picture) {
			return { ok: false, output: `${tested.output}\n${program} opened its `
				+ `window, but there is no screenshot: no QEMU monitor at `
				+ `${settings.monitor}. A record of OK needs one.` };
		}
		return { ok: true, output: tested.output, result: 'OK', picture };
	});
}

function notes(file, app, program, origin) {
	const sum = crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex');
	const lines = [
		`Package      ${path.basename(file)}`,
		`             SHA-256 ${sum}`,
		'Install      Copied into the test system over SSH. Not installed with the',
		'             App Store or kpac install.',
	];
	if (origin && origin.dirty) {
		lines.push('Source       The folder had uncommitted changes when this was built.');
	}
	lines.push(app.window
		? `Checked      ${program} starts, opens a window and quits when asked.`
		: `Checked      ${program} --version runs.`);
	lines.push('Not tested   Everything else.');
	return lines;
}

module.exports = { testPackage, deployPackage, blankRecord, smoke, recordText, RECORD, SCREENSHOT };
