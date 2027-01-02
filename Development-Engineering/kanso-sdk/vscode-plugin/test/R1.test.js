'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const rdef = require('../lib/rdef');
const { resolve } = require('../lib/settings');

function folder(t) {
	const made = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-r1-'));
	t.after(() => fs.rmSync(made, { recursive: true, force: true }));
	return made;
}

function walk(dir, out) {
	for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
		if (entry.name === 'haiku-upstream' || entry.name === '.git')
			continue;
		const full = path.join(dir, entry.name);
		if (entry.isDirectory())
			walk(full, out);
		else if (entry.name.endsWith('.rdef'))
			out.push(full);
	}
}

const SQUARE = Buffer.from([
	0x6e, 0x63, 0x69, 0x66, 1, 3, 200, 10, 20, 1, 10, 4,
	48, 48, 80, 48, 80, 80, 48, 80, 1, 10, 0, 1, 0, 0,
]);

test('kanso-rc: a missing file and a broken script', async t => {
	const settings = resolve({});
	const dir = folder(t);
	const missing = path.join(dir, 'missing.rdef');
	const broken = path.join(dir, 'broken.rdef');
	fs.writeFileSync(broken, 'resource app_version {\n\tnope = 1;\n};\n');
	const gone = await rdef.check(missing, settings);
	const bad = await rdef.check(broken, settings);
	if (!rdef.rcProgram(settings)) {
		assert.equal(gone.status, 'not run');
		assert.equal(gone.note, 'Not run');
		assert.equal(bad.status, 'not run');
		assert.equal(bad.note, 'Not run');
		return;
	}
	assert.equal(gone.status, 'fail');
	assert.match(gone.problems[0].message, /not found/);
	assert.equal(bad.status, 'fail');
	assert.equal(bad.problems[0].line, 2);
	assert.match(bad.problems[0].message, /syntax error/);
	const good = path.join(dir, 'good.rdef');
	fs.writeFileSync(good, 'resource app_flags B_SINGLE_LAUNCH;\n');
	const ok = await rdef.check(good, settings);
	assert.equal(ok.status, 'pass');
	assert.deepEqual(ok.problems, []);
});

test('kanso-rc: settings with no compiler are not a pass', async t => {
	const dir = folder(t);
	const file = path.join(dir, 'gone.rdef');
	const result = await rdef.check(file, { osDir: dir, buildrootDir: dir });
	assert.equal(rdef.rcProgram({ osDir: dir, buildrootDir: dir }), '');
	assert.equal(result.status, 'not run');
	assert.equal(result.note, 'Not run');
	assert.deepEqual(result.problems, []);
});

test('completion: app_version, app_flags and file_types', () => {
	const version = 'resource app_version {\n\tmaj';
	const fields = rdef.complete(version, version.length);
	assert.deepEqual(fields.items.map(item => item.label), ['major']);
	assert.equal(version[fields.from], 'm');

	const flags = 'resource app_flags B_';
	const values = rdef.complete(flags, flags.length);
	assert.ok(values.items.some(item => item.label === 'B_SINGLE_LAUNCH'));
	assert.equal(values.items.length, rdef.FLAG_VALUES.length);

	const variety = 'resource app_version {\n\tvariety = B_';
	const kinds = rdef.complete(variety, variety.length);
	assert.ok(kinds.items.some(item => item.label === 'B_APPV_FINAL'));

	const types = 'resource file_types message {\n\t"ty';
	const quoted = rdef.complete(types, types.length);
	assert.deepEqual(quoted.items, [{ label: '"types"', detail: 'message' }]);
	assert.equal(types[quoted.from], '"');
});

test('HVIF: a square, a gradient and a command path draw', () => {
	const square = rdef.drawIcon(SQUARE, 64);
	assert.equal(square.parsed, true);
	assert.equal(square.drawn, true);
	assert.equal(square.png[0], 0x89);
	assert.equal(square.png[1], 0x50);
	assert.equal(square.png[2], 0x4e);
	assert.equal(square.png[3], 0x47);
	const pixel = (x, y) => square.rgba.slice((y * 64 + x) * 4, (y * 64 + x) * 4 + 4);
	assert.deepEqual([...pixel(32, 32)], [200, 10, 20, 255]);
	assert.deepEqual([...pixel(0, 0)], [0, 0, 0, 0]);

	const gradient = Buffer.from([
		0x6e, 0x63, 0x69, 0x66, 1, 2, 0, 0, 2,
		0, 200, 10, 20, 255, 255, 10, 20, 200, 255,
		1, 10, 4, 48, 48, 80, 48, 80, 80, 48, 80,
		1, 10, 0, 1, 0, 0,
	]);
	const faded = rdef.drawIcon(gradient, 32);
	assert.equal(faded.drawn, true);
	assert.ok(faded.opaque > 0);

	const commands = Buffer.from([
		0x6e, 0x63, 0x69, 0x66, 1, 3, 10, 180, 40,
		1, 6, 3, 42, 48, 48, 80, 48, 64, 80,
		1, 10, 0, 1, 0, 0,
	]);
	assert.equal(rdef.drawIcon(commands, 32).drawn, true);

	const broken = rdef.drawIcon(Buffer.from([0x6e, 0x63, 0x69, 0x66, 1]));
	assert.equal(broken.parsed, false);
	assert.equal(broken.drawn, false);
	assert.match(broken.error, /truncated HVIF/);
	assert.equal(rdef.drawIcon(Buffer.from('nope')).error, 'not an HVIF icon');
});

test('HVIF: every icon outside haiku-upstream draws', { timeout: 180000 }, () => {
	const root = resolve({}).osDir;
	if (!fs.existsSync(root)) {
		console.log('OS tree: Not run');
		return;
	}
	const files = [];
	walk(root, files);
	let icons = 0;
	let drawn = 0;
	const failed = [];
	for (const file of files) {
		const text = fs.readFileSync(file, 'utf8');
		for (const icon of rdef.iconsIn(text)) {
			icons += 1;
			const picture = rdef.drawIcon(icon.bytes, 64);
			if (picture.drawn)
				drawn += 1;
			else
				failed.push(`${path.relative(root, file)}:${icon.line} ${picture.error}`);
		}
	}
	console.log(`rdef files ${files.length}, HVIF icons ${icons}, drawn ${drawn}`);
	assert.equal(failed.length, 0, failed.slice(0, 8).join('\n'));
	assert.equal(files.length, 142);
	assert.equal(icons, 397);
	assert.equal(drawn, 397);
});
