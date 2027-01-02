'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const { spawnSync } = require('child_process');
const { checkCatalog } = require('../scripts/check-differences.js');

const ROOT = path.join(__dirname, '..');
const INDEX = JSON.parse(fs.readFileSync(path.join(ROOT, 'data/beapi.json'), 'utf8'));
const COMMIT = '8ef060a273ba52e98d99f49b9ad3c5ae775e326e';

function note(extra) {
	return {
		kind: 'different',
		text: 'The caller sees this.',
		source: 'docs/plan/API_DIFFERENCES.md:1',
		code: 'src/kanso/kits/app/Roster.cpp:1',
		commit: COMMIT,
		...extra
	};
}

function tree(t, files) {
	const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-d9-'));
	t.after(() => fs.rmSync(dir, { recursive: true, force: true }));
	for (const [name, text] of Object.entries(files)) {
		const full = path.join(dir, name);
		fs.mkdirSync(path.dirname(full), { recursive: true });
		fs.writeFileSync(full, text);
	}
	return dir;
}

test('a known name with every field passes', t => {
	const dir = tree(t, {
		'docs/plan/API_DIFFERENCES.md': 'line\n',
		'src/kanso/kits/app/Roster.cpp': 'line\n'
	});
	assert.deepEqual(checkCatalog({ 'BRoster::Launch': [note()] }, INDEX, dir), []);
});

test('a name that is not in the index fails', () => {
	const problems = checkCatalog({ 'NotAClass::Launch': [note()] }, INDEX, '');
	assert.match(problems.join('\n'), /NotAClass::Launch: not in data\/beapi.json/);
});

test('a missing field fails', () => {
	const broken = note();
	delete broken.code;
	const problems = checkCatalog({ 'BRoster::Launch': [broken] }, INDEX, '');
	assert.match(problems.join('\n'), /missing field code/);
});

test('a kind that is not one of the three fails', () => {
	const problems = checkCatalog({
		'BRoster::Launch': [note({ kind: 'maybe' })]
	}, INDEX, '');
	assert.match(problems.join('\n'), /kind is not different, missing, or added/);
});

test('a source line that does not exist fails', t => {
	const dir = tree(t, {
		'docs/plan/API_DIFFERENCES.md': 'only\n',
		'src/kanso/kits/app/Roster.cpp': 'only\n'
	});
	const problems = checkCatalog({
		'BRoster::Launch': [note({ code: 'src/kanso/kits/app/Roster.cpp:40' })]
	}, INDEX, dir);
	assert.match(problems.join('\n'), /code line 40 does not exist/);
	const missing = checkCatalog({
		'BRoster::Launch': [note({ source: 'docs/plan/NO_SUCH.md:1' })]
	}, INDEX, dir);
	assert.match(missing.join('\n'), /source file is missing/);
});

const OS = process.env.KANSO_OS_DIR || '';

test('the catalog passes against the index and the OS checkout', () => {
	const catalog = JSON.parse(fs.readFileSync(
		path.join(ROOT, 'docs/api/differences.json'), 'utf8'));
	// Without KANSO_OS_DIR the source lines are not looked at.
	assert.deepEqual(checkCatalog(catalog, INDEX, OS), []);
	assert.deepEqual(checkCatalog(null, INDEX, OS), ['the catalog is not an object']);
});

test('the command fails on a broken file and accepts the real catalog', t => {
	const dir = tree(t, {});
	const bad = path.join(dir, 'bad.json');
	fs.writeFileSync(bad, '{"Nope::Nope":[{"kind":"different","text":"x"}]}\n');
	const script = path.join(ROOT, 'scripts/check-differences.js');
	const failed = spawnSync(process.execPath, [script, bad], { encoding: 'utf8' });
	assert.equal(failed.status, 1);
	assert.match(failed.stdout, /not in data\/beapi.json/);
	assert.match(failed.stdout, /missing field source/);
	const ok = spawnSync(process.execPath,
		OS ? [script, '--os', OS] : [script], { encoding: 'utf8' });
	assert.equal(ok.status, 0, ok.stdout + ok.stderr);
	const usage = spawnSync(process.execPath, [script, '--os'], { encoding: 'utf8' });
	assert.equal(usage.status, 2);
});
