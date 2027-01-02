'use strict';

const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const { spawnSync } = require('node:child_process');

const script = path.join(__dirname, '..', 'scripts', 'pack-native.sh');

function folder(t) {
	const made = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-p1-'));
	t.after(() => fs.rmSync(made, { recursive: true, force: true }));
	return made;
}

function tool(dir, name) {
	const file = path.join(dir, name);
	fs.writeFileSync(file, '#!/bin/sh\nexit 0\n');
	fs.chmodSync(file, 0o755);
	return file;
}

// A checkout-shaped tree and an application folder. Nothing is compiled.
function layout(t) {
	const root = folder(t);
	const osDir = path.join(root, 'os');
	const bin = path.join(root, 'bin');
	const br = path.join(root, 'br');
	const app = path.join(root, 'Games', 'conway');
	fs.mkdirSync(path.join(osDir, 'cmake'), { recursive: true });
	fs.writeFileSync(path.join(osDir, 'cmake', 'KansoOne.cmake'), '# one\n');
	fs.mkdirSync(path.join(br, 'host', 'share', 'buildroot'), { recursive: true });
	fs.writeFileSync(path.join(br, 'host', 'share', 'buildroot', 'toolchainfile.cmake'), '# tc\n');
	fs.mkdirSync(path.join(br, 'host', 'bin'), { recursive: true });
	fs.mkdirSync(bin, { recursive: true });
	fs.mkdirSync(app, { recursive: true });
	fs.writeFileSync(path.join(app, 'CMakeLists.txt'),
		'kanso_port_program(Conway\n\tPACKAGE_SECTION demos\n)\n');
	const kpac = tool(bin, 'kpac');
	const rc = tool(bin, 'kanso-rc');
	const env = {
		PATH: bin,
		HOME: root,
		KANSO_OS_DIR: osDir,
		KANSO_BR_OUT: br,
		KANSO_KPAC: kpac,
		KANSO_RC: rc,
	};
	return { root, app, env };
}

function run(args, env) {
	return spawnSync(script, args, { env, encoding: 'utf8' });
}

test('usage is refused', () => {
	const done = run([], { PATH: '/usr/bin', HOME: os.homedir() });
	assert.equal(done.status, 2);
	assert.match(done.stderr, /usage:/);
});

test('a missing folder is refused', t => {
	const root = folder(t);
	const done = run(['--dry-run', path.join(root, 'nope')], {
		PATH: '/usr/bin', HOME: root,
	});
	assert.equal(done.status, 1);
	assert.match(done.stderr, /not a directory/);
});

test('a folder with no CMakeLists is refused', t => {
	const root = folder(t);
	const app = path.join(root, 'app');
	fs.mkdirSync(app);
	const done = run(['--dry-run', app], { PATH: '/usr/bin', HOME: root });
	assert.equal(done.status, 1);
	assert.match(done.stderr, /CMakeLists/);
});

test('dry-run asks for one application and not every port', t => {
	const { app, env } = layout(t);
	const done = run(['--dry-run', app], env);
	assert.equal(done.status, 0, done.stderr);
	assert.match(done.stdout, /arg -DKANSO_ONE_APP=/);
	assert.match(done.stdout, /arg -DKANSO_KPAC=/);
	assert.match(done.stdout, /arg -DKANSO_RC=/);
	assert.doesNotMatch(done.stdout, /KANSO_BUILD_PORTS/);
	assert.doesNotMatch(done.stdout, /kpac create/);
});

test('a missing kpac is refused', t => {
	const { app, env } = layout(t);
	delete env.KANSO_KPAC;
	env.PATH = '/usr/bin';
	const done = run(['--dry-run', app], env);
	assert.equal(done.status, 1);
	assert.match(done.stderr, /KANSO_KPAC/);
});

test('a missing kanso-rc is refused', t => {
	const { app, env, root } = layout(t);
	delete env.KANSO_RC;
	env.PATH = '/usr/bin';
	env.KANSO_BR_OUT = path.join(root, 'no-rc');
	fs.mkdirSync(path.join(env.KANSO_BR_OUT, 'host', 'share', 'buildroot'), { recursive: true });
	fs.writeFileSync(path.join(env.KANSO_BR_OUT, 'host', 'share', 'buildroot', 'toolchainfile.cmake'), '#\n');
	fs.mkdirSync(path.join(env.KANSO_BR_OUT, 'host', 'bin'), { recursive: true });
	const done = run(['--dry-run', app], env);
	assert.equal(done.status, 1);
	assert.match(done.stderr, /kanso-rc/);
});

test('an application that is not a port is refused before configure', t => {
	const { app, env, root } = layout(t);
	fs.writeFileSync(path.join(app, 'CMakeLists.txt'), 'add_executable(x x.c)\n');
	const build = path.join(root, 'build');
	const done = run([app, build], env);
	assert.equal(done.status, 1);
	assert.match(done.stderr, /kanso_port_program/);
	assert.equal(fs.existsSync(build), false);
});
