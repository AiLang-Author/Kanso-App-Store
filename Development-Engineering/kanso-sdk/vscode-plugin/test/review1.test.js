'use strict';
// What the first review of the lanes changed and must stay.
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const beapi = require('../lib/beapi');
const docs = require('../lib/docs');
const rdef = require('../lib/rdef');

test('a method with overloads has a text on one of them', () => {
	const { members } = beapi.load().classes.BString;
	const signatures = members.filter(one => one[0] === 'SetTo').map(one => one[2]);
	assert.ok(signatures.length > 1);
	assert.ok(signatures.some(one => docs.lookup('BString', one)));
});

test('what Kanso does differently is in the data, and no entity is left', () => {
	assert.ok(docs.differences('BNetworkInterface', 'HasLink').length > 0);
	assert.deepEqual(docs.differences('BWindow', 'constructor'), []);
	assert.doesNotMatch(JSON.stringify(docs.load()), /&apos;|&quot;|&lt;/);
});

test('a page nobody checked says so, and Haiku\'s text does not', () => {
	const page = docs.classPage('BSlider').members.find(one => one.source === 'Kanso');
	assert.equal(page.unreviewed, true);
	const checked = docs.classPage('BWindowStack').members.find(one => one.name === 'AddWindowAt');
	assert.equal(checked.unreviewed, false);
	assert.ok(docs.classPage('BButton').members.every(one =>
		one.source !== 'Haiku' || !one.unreviewed));
});

test('kanso-rc: a quote in the name, and a compiler that hangs', async t => {
	const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-rc-'));
	t.after(() => fs.rmSync(dir, { recursive: true, force: true }));
	const bin = path.join(dir, 'host/bin');
	fs.mkdirSync(bin, { recursive: true });
	const rc = path.join(bin, 'kanso-rc');
	const script = path.join(dir, 'a"b.rdef');
	fs.writeFileSync(script, 'one\nnope\n');
	fs.writeFileSync(rc, '#!/bin/sh\nfor last; do :; done\n'
		+ 'n=$(grep -n nope "$last" | cut -d: -f1)\n'
		+ 'echo "kanso-rc: Error! $last:$n syntax error" >&2\nexit 1\n', { mode: 0o755 });
	const [problem] = (await rdef.check(script, { buildrootDir: dir })).problems;
	assert.deepEqual([problem.file, problem.line], [script, 2]);
	fs.writeFileSync(rc, '#!/bin/sh\nexec sleep 30\n', { mode: 0o755 });
	const hung = await rdef.check(script, { buildrootDir: dir }, 300);
	assert.notEqual(hung.status, 'pass');
});

test('no placeholder is shown as documentation, and Haiku\'s class text stays', () => {
	const data = docs.load();
	for (const known of Object.values(data.classes)) {
		assert.doesNotMatch(known.summary || '', /^\s*undocumented/i);
		for (const text of Object.values(known.members))
			assert.doesNotMatch(text.summary || '', /^\s*undocumented/i);
	}
	assert.doesNotMatch(data.classes.BWindow.summary, /^This page adds/);
	assert.match(data.classes.BWindow.members[docs.plain(
		'status_t Perform(perform_code code, void* data)')].summary, /PERFORM_CODE_SET_LAYOUT/);
});
