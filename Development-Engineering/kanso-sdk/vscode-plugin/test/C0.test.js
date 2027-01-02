'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const clangd = require('../lib/clangd');
const { resolve, TRIPLE } = require('../lib/settings');

function folder(t) {
	const made = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-c0-'));
	t.after(() => fs.rmSync(made, { recursive: true, force: true }));
	return made;
}

function settings(dir) {
	return resolve({
		osDir: path.join(dir, 'os'),
		buildrootDir: path.join(dir, 'br'),
		packageDir: path.join(dir, 'packages'),
		storeDir: path.join(dir, 'store'),
	}, {});
}

function appAt(dir, extra = {}) {
	const root = path.join(dir, 'Games', 'probe');
	fs.mkdirSync(root, { recursive: true });
	fs.writeFileSync(path.join(root, 'MainWindow.cpp'), 'int main(){return 0;}\n');
	return {
		dir: root, kind: 'native', name: 'Probe', packageName: 'probe',
		version: '1.0.0', ...extra,
	};
}

function compiler(dir, settingsOf) {
	const file = clangd.compilerOf(settingsOf);
	fs.mkdirSync(path.dirname(file), { recursive: true });
	fs.writeFileSync(file, '');
	const headers = path.join(dir, 'os', 'src', 'kanso', 'libs', 'include', 'flat');
	fs.mkdirSync(headers, { recursive: true });
	fs.writeFileSync(path.join(headers, 'String.h'), '#include <string.h>\nclass BString {};\n');
	fs.writeFileSync(path.join(headers, 'Window.h'), 'class BWindow {};\n');
	const root = path.join(dir, 'br', 'host', TRIPLE, 'sysroot');
	fs.mkdirSync(root, { recursive: true });
	return { file, headers, root };
}

function database(file, dir) {
	fs.mkdirSync(path.dirname(file), { recursive: true });
	fs.writeFileSync(file, JSON.stringify([{
		directory: dir,
		file: path.join(dir, 'MainWindow.cpp'),
		arguments: ['g++', '-c', path.join(dir, 'MainWindow.cpp')],
	}]));
}

test('missing compile commands: headers, and nothing written in the app', t => {
	const dir = folder(t);
	const configured = settings(dir);
	const app = appAt(dir);
	const { file, headers, root } = compiler(dir, configured);
	const before = fs.readdirSync(app.dir);
	const plan = clangd.plan(app, configured);
	assert.deepEqual(fs.readdirSync(app.dir), before);
	assert.equal(plan.database.file, '');
	assert.equal(plan.hidden, false);
	assert.deepEqual(plan.arguments, [`--query-driver=${file}`]);
	assert.equal(/[*?]/.test(plan.arguments[0]), false);
	assert.deepEqual(plan.fallbackFlags, [
		'-std=c++17', '-Wno-multichar', `-I${headers}`,
		`--sysroot=${root}`, `--target=${TRIPLE}`,
	]);
	assert.equal(fs.existsSync(path.join(app.dir, '.clangd')), false);
	assert.equal(fs.existsSync(path.join(app.dir, 'compile_commands.json')), false);
});

test('native and sdk compile databases, and one that does not list the app', t => {
	const dir = folder(t);
	const configured = settings(dir);
	const app = appAt(dir);
	compiler(dir, configured);
	const native = path.join(configured.nativeBuildDir, 'compile_commands.json');
	database(native, app.dir);
	const plan = clangd.plan(app, configured);
	assert.equal(plan.database.file, native);
	assert.equal(plan.database.kind, 'native');
	assert.equal(plan.arguments[1], `--compile-commands-dir=${configured.nativeBuildDir}`);

	const otherDir = path.join(dir, 'Games', 'other');
	fs.mkdirSync(otherDir, { recursive: true });
	const missed = clangd.plan({ ...app, name: 'Other', dir: otherDir }, configured);
	assert.equal(missed.database.file, '');
	assert.equal(missed.database.error, '');
});

test('on Kanso the sdk-build database is the one that is used', t => {
	const dir = folder(t);
	const configured = { ...settings(dir), native: true };
	const app = appAt(dir);
	const sdk = path.join(configured.packageDir, 'sdk-build', app.name, 'compile_commands.json');
	database(sdk, app.dir);
	database(path.join(configured.nativeBuildDir, 'compile_commands.json'), app.dir);
	const plan = clangd.plan(app, configured);
	assert.equal(plan.database.kind, 'sdk');
	assert.equal(plan.database.file, sdk);
	assert.equal(plan.fallbackFlags.some(arg => arg.startsWith('--sysroot=')), false);
});

test('a port database in the work folder, including a bad file beside it', t => {
	const dir = folder(t);
	const configured = settings(dir);
	const app = appAt(dir, { kind: 'port', packageName: 'probe', version: '1.2.3' });
	const work = path.join(configured.packageDir, 'work', 'probe-1.2.3');
	fs.mkdirSync(path.join(work, 'build'), { recursive: true });
	fs.writeFileSync(path.join(work, 'compile_commands.json'), '{');
	const good = path.join(work, 'build', 'compile_commands.json');
	database(good, app.dir);
	const plan = clangd.plan(app, configured);
	assert.equal(plan.database.file, good);
	assert.equal(plan.database.kind, 'port');
	assert.equal(plan.database.error, '');
});

test('bad compile commands: not json, not a list, unreadable, too large', t => {
	const dir = folder(t);
	const configured = settings(dir);
	const app = appAt(dir);
	const file = path.join(configured.nativeBuildDir, 'compile_commands.json');
	fs.mkdirSync(path.dirname(file), { recursive: true });
	fs.writeFileSync(file, '{');
	assert.equal(clangd.findDatabase(app, configured).error, 'not json');
	fs.writeFileSync(file, '{"file":"x"}');
	assert.equal(clangd.findDatabase(app, configured).error, 'not a list');
	fs.writeFileSync(file, '[]');
	fs.chmodSync(file, 0);
	try {
		// root reads everything
		if (process.getuid() !== 0)
			assert.equal(clangd.findDatabase(app, configured).error, 'unreadable');
	} finally {
		fs.chmodSync(file, 0o644);
	}
	fs.writeFileSync(file, '[');
	fs.truncateSync(file, clangd.MAX_DATABASE + 1);
	assert.equal(clangd.findDatabase(app, configured).error, 'too large');
	assert.equal(clangd.plan(null, configured).database.file, '');
	assert.equal(clangd.plan({ kind: 'port', dir: app.dir, packageName: '..', version: '1' },
		configured).database.file, '');
});

test('String.h must not be used as string.h', t => {
	const dir = folder(t);
	const headers = path.join(dir, 'include', 'kanso');
	fs.mkdirSync(headers, { recursive: true });
	fs.writeFileSync(path.join(headers, 'String.h'), 'class BString {};\n');
	assert.equal(clangd.cStringHidden(headers), false);
	fs.symlinkSync('String.h', path.join(headers, 'string.h'));
	assert.equal(clangd.cStringHidden(headers), true);
	const configured = { ...settings(dir), native: true };
	const app = appAt(dir);
	const hidden = clangd.plan(app, configured, { nativeHeaders: headers });
	assert.equal(hidden.headers, headers);
	assert.equal(hidden.hidden, true);
	assert.deepEqual(hidden.fallbackFlags, ['-std=c++17', '-Wno-multichar']);
	assert.equal(hidden.arguments.some(flag => flag.startsWith('-I')), false);
});

test('C files ask the gcc beside g++', t => {
	const dir = folder(t);
	const both = ['x-g++', 'x-gcc'].map(name => path.join(dir, name));
	fs.writeFileSync(both[0], '');
	assert.equal(clangd.driverArgument(both[0]), `--query-driver=${both[0]}`);
	fs.writeFileSync(both[1], '');
	assert.equal(clangd.driverArgument(both[0]), `--query-driver=${both.join(',')}`);
});

test('a header folder that is not Kanso is not a query-driver pattern', t => {
	const dir = folder(t);
	const star = path.join(dir, 'g++*');
	fs.writeFileSync(star, '');
	assert.equal(clangd.driverArgument(star), '');
	assert.equal(clangd.driverArgument(path.join(dir, 'no-such-g++')), '');
	assert.equal(clangd.driverArgument('/usr/bin/*'), '');
	const configured = settings(dir);
	assert.deepEqual(clangd.plan({ kind: 'native', name: 'Probe', dir: '' }, configured).arguments, []);
});

test('decide: ask once, never replace a user setting', () => {
	const wanted = { arguments: ['--query-driver=/usr/bin/g++'], fallbackFlags: ['-std=c++17'] };
	const empty = { arguments: { origin: 'default', value: [] },
		fallbackFlags: { origin: 'default', value: [] } };
	const first = clangd.decide(empty, null, wanted);
	assert.equal(first.ask, true);
	assert.deepEqual(first.updates, wanted);

	const again = clangd.decide({
		arguments: { origin: 'global', value: wanted.arguments },
		fallbackFlags: { origin: 'global', value: wanted.fallbackFlags },
	}, wanted, { ...wanted, arguments: ['--query-driver=/opt/g++'] });
	assert.equal(again.ask, false);
	assert.deepEqual(again.updates, { arguments: ['--query-driver=/opt/g++'] });
	assert.deepEqual(again.blocked, []);

	const user = clangd.decide({
		arguments: { origin: 'workspace', value: ['--query-driver=**'] },
		fallbackFlags: { origin: 'global', value: ['-I/mine'] },
	}, null, wanted);
	assert.equal(user.updates, null);
	assert.deepEqual(user.blocked.sort(), ['arguments', 'fallbackFlags']);

	const folderValue = clangd.decide({
		arguments: { origin: 'folder', value: ['--log=verbose'] },
		fallbackFlags: { origin: 'default', value: [] },
	}, null, wanted);
	assert.deepEqual(folderValue.blocked, ['arguments']);
	assert.deepEqual(folderValue.updates.fallbackFlags, wanted.fallbackFlags);
	assert.equal(Object.hasOwn(folderValue.updates, 'arguments'), false);
});

test('clangd version text, a missing program, and a program that fails', async t => {
	assert.equal(clangd.parseVersion('clangd version 21.1.8\nFeatures: linux\n'), '21.1.8');
	assert.equal(clangd.parseVersion('nope'), '');
	const dir = folder(t);
	const missing = await clangd.setupLine(path.join(dir, 'no-clangd'));
	assert.equal(missing.state, 'optional');
	assert.equal(missing.detail, 'not found');
	assert.match(missing.fix, /Open VSX/);
	assert.match(missing.fix, /GCC 13/);

	const good = path.join(dir, 'clangd');
	fs.writeFileSync(good, '#!/bin/sh\necho "clangd version 9.8.7"\n');
	fs.chmodSync(good, 0o755);
	const found = await clangd.setupLine(good);
	assert.deepEqual(
		{ state: found.state, detail: found.detail, fix: found.fix },
		{ state: 'ok', detail: 'clangd 9.8.7', fix: '' });

	const bad = path.join(dir, 'bad-clangd');
	fs.writeFileSync(bad, '#!/bin/sh\necho broke >&2\nexit 1\n');
	fs.chmodSync(bad, 0o755);
	const failed = await clangd.setupLine(bad);
	assert.equal(failed.state, 'optional');
	assert.equal(failed.detail, 'not found');
});

test('the real flat headers do not hide string.h', t => {
	const flat = path.join(os.homedir(), 'kanso-wt/main/src/kanso/libs/include/flat');
	if (!fs.existsSync(path.join(flat, 'String.h'))) {
		t.skip('no Kanso OS checkout');
		return;
	}
	assert.equal(clangd.cStringHidden(flat), false);
	const flags = clangd.fallbackFlags(resolve({
		osDir: path.join(os.homedir(), 'kanso-wt/main'),
		buildrootDir: path.join(os.homedir(), 'kanso-br'),
		packageDir: path.join(os.tmpdir(), 'kanso-c0-unused'),
	}, {}));
	assert.equal(flags.some(flag => flag === `-I${flat}`), true);
	assert.equal(flags.some(flag => flag.includes(`${path.sep}string.h`)), false);
});
