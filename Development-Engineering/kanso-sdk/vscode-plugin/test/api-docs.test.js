'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const { plain, PageCheck } = require('../scripts/api-docs.js');

const INDEX = JSON.parse(fs.readFileSync(path.join(__dirname, '../data/beapi.json'), 'utf8'));
const GOOD = fs.readFileSync(path.join(__dirname, '../docs/api/interface/BWindowStack.md'), 'utf8');

function problems(t, text) {
	const folder = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-page-'));
	t.after(() => fs.rmSync(folder, { recursive: true, force: true }));
	const file = path.join(folder, 'BWindowStack.md');
	fs.writeFileSync(file, text);
	return new PageCheck({ name: 'BWindowStack', file }, INDEX, 'all', '').run().join('\n');
}

test('signatures: defaults, spaces and virtual make no difference', () => {
	assert.equal(plain('virtual void F(int a = B_X | B_Y, BRect r = BRect(0, 0)) const;'),
		plain('void F( int a = …, BRect r = … ) const'));
	assert.notEqual(plain('void F(int32 a)'), plain('void F(uint32 a)'));
	assert.notEqual(plain('int32 F() const'), plain('int32 F()'));
});

test('a good page passes', t => assert.equal(problems(t, GOOD), ''));

test('a page that is wrong fails', t => {
	assert.match(problems(t, GOOD.replace('### CountWindows', '### NumberOfWindows')),
		/CountWindows is missing\nNumberOfWindows is not a public/);
	assert.match(problems(t, GOOD.replace('int32 CountWindows()', 'uint32 CountWindows()')),
		/do not have "uint32 CountWindows/);
	assert.match(problems(t, GOOD.replace('bool HasWindow(const BMessenger& window);\n', '')),
		/HasWindow\(const BMessenger&window\)" is not there/);
	assert.match(problems(t, GOOD.replace('Returns the number', 'It probably returns the number')),
		/read the source/);
	assert.match(problems(t, GOOD.replace(/Source: .*:117`\n/, '')), /no Source/);
});
