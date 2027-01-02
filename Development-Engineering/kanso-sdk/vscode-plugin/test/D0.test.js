'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const docs = require('../lib/docs');
const { plain } = require('../scripts/api-docs');
const { run, build, readDoxygen } = require('../scripts/make-api-docs');
const { Server } = require('../lib/mcp');
const { resolve } = require('../lib/settings');

const COMMIT = '2733eb2f35bdb6d79519b8ee0dae18ffe456ce7c';
const ROOT = path.join(__dirname, '..');

function folder(t) {
	const made = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-d0-'));
	t.after(() => fs.rmSync(made, { recursive: true, force: true }));
	return made;
}

function writeDox(dir, name, body) {
	fs.mkdirSync(dir, { recursive: true });
	fs.writeFileSync(path.join(dir, name), body);
}

test('signatures: the same plain form as the page checker', () => {
	const samples = [
		'virtual status_t SetIcon(const BBitmap* icon, uint32 flags = …)',
		'void F(int a = B_X | B_Y, BRect r = BRect(0, 0)) const',
		'status_t AddWindowAt(const BWindow* window, int32 position)',
	];
	for (const sample of samples)
		assert.equal(docs.plain(sample), plain(sample));
	assert.equal(docs.comparable('BButton::BBehavior Behavior() const'),
		docs.comparable('BBehavior Behavior() const'));
	assert.notEqual(docs.shape('void F(int32 count)'), docs.shape('void F(uint32 count)'));
	assert.equal(docs.shape('void F(int32 count)'), docs.shape('void F(int32 value)'));
});

test('doxygen: markup is text, and a file without the notice is refused', () => {
	const read = readDoxygen(`/*
 * Copyright 2011 Haiku, Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
/*!
	\\class BFoo Foo.h
	\\brief Press <span class="keycap">Enter</span> and \\c B_OK.
	\\image html missing.png
*/`);
	assert.match(read.items[0].brief, /Press Enter and B_OK/);
	assert.doesNotMatch(read.items[0].brief, /<|\\c/);
	assert.equal(read.copyright, 'Copyright 2011 Haiku, Inc. All rights reserved.');
	const hidden = readDoxygen('Copyright 1999 Nobody.\n\\brief Secret.\n');
	assert.equal(MIT(hidden), false);
});

function MIT(read) {
	return /MIT Licen[cs]e/.test(JSON.stringify(read));
}

test('import: drop a method we do not have, and mark a different signature', t => {
	const root = folder(t);
	const dir = path.join(root, 'docs/user/interface');
	writeDox(dir, 'Skip.dox', 'Copyright 2001 Someone.\n\\fn void BFoo::Secret()\n\\brief Hidden.\n');
	writeDox(dir, 'Foo.dox', `/*
 * Copyright 2011 Haiku, Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
/*!
	\\class BFoo Foo.h
	\\ingroup interface
	\\brief A small control.
*/
/*!
	\\fn void BFoo::Go(int32 value)
	\\brief Starts it.
	\\param value How far.
	\\return B_OK when it starts.
*/
/*!
	\\fn void BFoo::Missing()
	\\brief Not in Kanso.
*/
/*!
	\\fn void BFoo::Stop(int flags)
	\\brief Stops it.
*/
`);
	const index = { headers: ['Foo.h'], constants: {}, functions: {},
		classes: { BFoo: { header: 'Foo.h', bases: ['BView'], members: [
			['Go', 'm', 'void Go(int32 count)', 'p'],
			['Stop', 'm', 'void Stop(int flags)', 'p'],
		] } } };
	const data = build({ checkout: root, index, pages: path.join(root, 'none') });
	assert.equal(data.mit, 1);
	assert.equal(data.files, 2);
	assert.match(data.classes.BFoo.summary, /small control/);
	assert.equal(data.classes.BFoo.source, 'Haiku');
	const members = data.classes.BFoo.members;
	const go = members[docs.plain('void Go(int32 count)')];
	const stop = members[docs.plain('void Stop(int flags)')];
	assert.equal(go.differs, true);
	assert.match(go.summary, /Starts/);
	assert.equal(go.parameters[0].name, 'value');
	assert.match(go.returns, /B_OK/);
	assert.equal(stop.differs, false);
	assert.equal(JSON.stringify(data).includes('Not in Kanso'), false);
	assert.equal(JSON.stringify(data).includes('Hidden'), false);
	assert.ok(data.omitted.includes('image') === false);
});

test('import: a missing checkout and a bad invocation cannot run', t => {
	assert.equal(run([]), 2);
	assert.equal(run(['/no/such/haiku-checkout']), 2);
	const root = folder(t);
	const out = path.join(root, 'out.json');
	fs.mkdirSync(path.join(root, 'docs/user'), { recursive: true });
	writeDox(path.join(root, 'docs/user'), 'Empty.dox',
		'Distributed under the terms of the MIT License.\n');
	assert.equal(run([root, '--out', out]), 0);
	assert.equal(JSON.parse(fs.readFileSync(out, 'utf8')).mit, 1);
	assert.equal(fs.existsSync(path.join(ROOT, 'data/api/out.json')), false);
});

test('the built reference has the three texts the editor has to show', () => {
	const data = docs.load();
	assert.equal(data.commit, COMMIT);
	assert.equal(data.mit, 220);
	assert.ok(data.omitted.includes('image'));
	assert.ok(data.omitted.includes('var'));
	assert.equal(data.omitted.includes('brief'), false);
	assert.equal(data.omitted.includes('param'), false);
	const icon = docs.lookup('BButton',
		'virtual status_t SetIcon(const BBitmap* icon, uint32 flags = …)');
	assert.equal(icon.source, 'Haiku');
	assert.equal(icon.differs, false);
	assert.match(icon.summary, /bitmap/i);
	assert.ok(icon.parameters.some(one => one.name === 'icon'));
	assert.match(icon.returns, /B_OK/);
	const received = docs.lookup('BWindow',
		'virtual void MessageReceived(BMessage* message)');
	assert.equal(received.source, 'Haiku');
	assert.equal(received.differs, false);
	assert.match(received.summary, /message/i);
	assert.equal(received.parameters[0].name, 'message');
	const added = docs.lookup('BWindowStack',
		'status_t AddWindowAt(const BWindow* window, int32 position)');
	assert.equal(added.source, 'Kanso');
	assert.equal(added.differs, false);
	assert.match(added.summary, /HasWindow/);
	assert.match(added.place, /WindowStack\.cpp:55/);
	const sent = docs.lookup('BWindow',
		'virtual void DispatchMessage(BMessage* message, BHandler* handler)');
	assert.equal(sent.differs, true);
	assert.match(sent.summary, /never call DispatchMessage/);
	const page = docs.classPage('BWindowStack');
	assert.equal(page.kit, 'interface');
	assert.equal(page.source, 'Kanso');
	assert.match(page.summary, /app_server/);
	assert.ok(docs.search('SetIcon').some(one => one.name === 'BButton'));
	assert.deepEqual(docs.search(''), []);
	assert.equal(docs.lookup('NoSuch', 'void F()'), null);
	const notice = fs.readFileSync(path.join(ROOT, 'THIRD_PARTY.md'), 'utf8');
	assert.match(notice, new RegExp(COMMIT));
	assert.match(notice, /Distributed under the terms of the MIT License/);
});

test('kanso_api returns the text with the signature', async () => {
	const sent = [];
	const server = new Server(resolve({}, {}), '0', message => sent.push(message));
	await server.receive(JSON.stringify({ jsonrpc: '2.0', id: 1, method: 'tools/call',
		params: { name: 'kanso_api', arguments: { name: 'BButton::SetIcon' } } }));
	const body = sent[0].result.content[0].text;
	assert.match(body, /SetIcon/);
	assert.match(body, /bitmap/i);
	assert.match(body, /Haiku/);
	await server.receive(JSON.stringify({ jsonrpc: '2.0', id: 2, method: 'tools/call',
		params: { name: 'kanso_api', arguments: { name: 'BWindowStack::AddWindowAt' } } }));
	const stack = sent[1].result.content[0].text;
	assert.match(stack, /Kanso/);
	assert.match(stack, /HasWindow/);
});

test('the reference page does not turn data into markup', () => {
	const page = fs.readFileSync(path.join(ROOT, 'media/docs.js'), 'utf8');
	const style = fs.readFileSync(path.join(ROOT, 'media/docs.css'), 'utf8');
	assert.match(page, /textContent/);
	assert.match(page, /ArrowDown/);
	assert.match(page, /Escape/);
	assert.doesNotMatch(page, /innerHTML|insertAdjacentHTML|outerHTML|document\.write/);
	assert.doesNotMatch(style, /#[0-9a-fA-F]{3,8}\b/);
	const host = fs.readFileSync(path.join(ROOT, 'src/docs.js'), 'utf8');
	assert.match(host, /kanso\.apiReference/);
	assert.doesNotMatch(host, /innerHTML/);
});
