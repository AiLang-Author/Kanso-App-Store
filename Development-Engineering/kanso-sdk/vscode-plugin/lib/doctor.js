'use strict';
// Looks at what this computer has, and says what is missing and what to do.
// Each line: { id, title, state: ok | missing | optional, detail, fix, setting }

const path = require('path');
const { run } = require('./run');
const { setupLine } = require('./clangd');
const { tool, baseProvides, isFile, isFolder, TRIPLE } = require('./settings');
const { hasJson } = require('./checks');
const remote = require('./remote');

// The compiler kpac-sign.sh accepts, for 2027.
const COMPILER_MAJOR = 13;
// `gdb -i dap` is what the debugger speaks, new in GDB 14.
const GDB_MAJOR = 14;

function line(id, title, ok, detail, fix, extra = {}) {
	const state = ok ? 'ok' : (extra.optional ? 'optional' : 'missing');
	return { id, title, state, detail, fix: ok ? '' : fix, setting: extra.setting || '' };
}

async function output(file, args) {
	const done = await run(file, args);
	return done.code === 0 ? done.stdout.trim() : '';
}

function checkStore(settings) {
	const found = isFile(tool(settings, 'kpac-sign.sh')) && settings.storeDir !== '';
	const lines = [line('store', 'App Store checkout', found,
		settings.storeDir || 'not set',
		'Clone github.com/AiLang-Author/Kanso-App-Store and choose its folder.',
		{ setting: 'storeDir' })];
	if (!found)
		return lines;
	const json = hasJson(tool(settings, 'app-folder-check.py'))
		&& hasJson(tool(settings, 'kpac-install-check.py'));
	lines.push(line('json', 'Checks report line by line', json,
		json ? 'the checks have --json' : 'the checks have no --json option',
		'Update the App Store checkout. Without it a check says only pass or fail.',
		{ optional: true }));
	return lines;
}

async function checkCompiler(settings) {
	const file = settings.native ? '/usr/bin/gcc'
		: path.join(settings.buildrootDir, 'host/bin', `${TRIPLE}-gcc`);
	const version = isFile(file) ? await output(file, ['-dumpfullversion']) : '';
	const good = version.split('.')[0] === String(COMPILER_MAJOR);
	let detail = `none at ${file}`;
	if (version)
		detail = `GCC ${version}`;
	let fix = 'Build the image once with scripts/kanso-buildroot.sh in the Kanso '
		+ 'OS checkout, or choose a Buildroot output folder that has it.';
	if (settings.native)
		fix = 'Install the kanso-sdk package from the App Store.';
	if (version && !good) {
		fix = `kpac-sign.sh accepts GCC ${COMPILER_MAJOR} only. `
			+ 'Kanso OS SDK release 2026.4 on GitHub has GCC 12.3. '
			+ 'The kanso-sdk package has 13.2.';
	}
	return line('compiler', 'Kanso compiler', good, detail, fix,
		{ setting: settings.native ? '' : 'buildrootDir' });
}

async function checkKpac(settings) {
	// kpac without a command prints its usage. A program for another machine,
	// or one with a library missing, does not start.
	const done = isFile(settings.kpac) ? await run(settings.kpac, []) : null;
	const works = done !== null && done.stderr.includes('usage');
	return line('kpac', 'kpac program', works,
		works ? settings.kpac : `none that runs at ${settings.kpac}`,
		'Build the Kanso OS checkout for this computer: '
		+ 'cmake -B build && cmake --build build --target kpac.',
		{ setting: 'kpac' });
}

async function checkTools(settings) {
	const lines = [];
	for (const name of ['python3', 'cmake', 'ninja', 'git', 'ssh', 'tar']) {
		const flag = name === 'ssh' ? '-V' : '--version';
		const done = await run(name, [flag]);
		const text = (done.stdout || done.stderr).trim().split('\n')[0];
		lines.push(line(name, name, done.code === 0, done.code === 0 ? text : 'not found',
			`Install ${name}.`));
	}
	const done = await run('gdb', ['--version']);
	const version = /(\d+)\.\d+/.exec(done.stdout.split('\n')[0] || '');
	const good = done.code === 0 && version && Number(version[1]) >= GDB_MAJOR;
	lines.push(line('gdb', `GDB ${GDB_MAJOR} or newer`, good,
		done.code === 0 ? done.stdout.split('\n')[0] : 'not found',
		settings.native ? 'Kanso has no gdb package yet. Debug from another computer.'
			: 'Install GDB 14 or newer to debug.', { optional: true }));
	return lines;
}

async function checkMachine(settings) {
	try {
		const machine = await remote.about(settings);
		const lines = [line('machine', 'Kanso machine for tests', true,
			remote.machineLine(machine), '')];
		lines.push(line('desktop', 'Its desktop is running', machine.desktop === 'yes',
			machine.desktop === 'yes' ? 'app_server is up' : 'app_server is not running',
			'Sign in on the machine.', { optional: true }));
		lines.push(line('gdbserver', 'Its gdbserver', Boolean(machine.gdbserver),
			machine.gdbserver || 'not found',
			'Use the QEMU development image. It has gdbserver.', { optional: true }));
		return lines;
	} catch (error) {
		return [line('machine', 'Kanso machine for tests', false, error.message,
			'Start one with run-qemu.sh in the Kanso OS checkout, or set the '
			+ 'address of a PC that takes your SSH key for root.',
			{ setting: 'host', optional: true })];
	}
}

async function examine(settings) {
	const kansoOs = isFile(path.join(settings.osDir, 'cmake/KansoApps.cmake'));
	const lines = [
		...checkStore(settings),
		line('os', 'Kanso OS checkout', kansoOs,
			kansoOs ? settings.osDir : `none at ${settings.osDir}`,
			'Clone github.com/AiLang-Author/Kanso-Operating-System and choose its '
			+ 'folder. Native applications and the smoke test need it.',
			{ setting: 'osDir' }),
		await checkCompiler(settings),
		await checkKpac(settings),
		...await checkTools(settings),
		await setupLine(),
	];
	const base = baseProvides(settings);
	lines.push(line('base', 'List of the base system\'s libraries', isFile(base),
		isFile(base) ? base : `none at ${base}`, settings.native
			? 'It is part of the system. Update Kanso.'
			: 'It is made with the image, by scripts/kanso-buildroot.sh.'));
	if (!settings.native) {
		const toolchain = path.join(settings.buildrootDir,
			'host/share/buildroot/toolchainfile.cmake');
		lines.push(line('toolchain', 'CMake file for native applications',
			isFile(toolchain), isFile(toolchain) ? toolchain : `none at ${toolchain}`,
			'It is made with the image, by scripts/kanso-buildroot.sh. Ports do '
			+ 'not need it.', { optional: true }));
		const target = path.join(settings.buildrootDir, 'target');
		lines.push(line('target', 'Base system files', isFolder(target), target,
			'They are made with the image, by scripts/kanso-buildroot.sh.',
			{ optional: true }));
	}
	lines.push(...await checkMachine(settings));
	return { ready: lines.every(one => one.state !== 'missing'), lines };
}

module.exports = { examine };
