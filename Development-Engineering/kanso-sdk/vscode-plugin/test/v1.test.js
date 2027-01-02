'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const apps = require('../lib/app');

function folder(t) {
	const made = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-v1-'));
	t.after(() => fs.rmSync(made, { recursive: true, force: true }));
	return made;
}

test('a native package already in the package directory is found', t => {
	const dir = folder(t);
	const name = 'first-night-1.0.1-x86_64.kpac';
	fs.mkdirSync(path.join(dir, 'r5'), { recursive: true });
	const kept = path.join(dir, 'r5', name);
	fs.writeFileSync(kept, 'kpac');
	const app = { kind: 'native', packageName: 'first-night', version: '1.0.1' };
	const settings = { packageDir: dir, nativeBuildDir: path.join(dir, 'native-build') };
	assert.equal(apps.packageFile(app, settings), kept);
	const built = path.join(dir, 'native-build', 'kpac', name);
	fs.mkdirSync(path.dirname(built), { recursive: true });
	fs.writeFileSync(built, 'new');
	assert.equal(apps.packageFile(app, settings), built);
});

test('a missing package is the path the build would write', t => {
	const dir = folder(t);
	const app = { kind: 'native', packageName: 'v1probe', version: '1.0.0' };
	const settings = { packageDir: dir, nativeBuildDir: path.join(dir, 'native-build') };
	assert.equal(apps.packageFile(app, settings),
		path.join(dir, 'native-build', 'kpac', 'v1probe-1.0.0-x86_64.kpac'));
});
