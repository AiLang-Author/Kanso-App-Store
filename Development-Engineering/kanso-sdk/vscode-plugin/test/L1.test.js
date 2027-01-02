'use strict';

const assert = require('assert');
const test = require('node:test');
const { changesApplication, splitWords, describe, heyLine, readReply, field, fieldNumber } = require('../lib/inspect');

test('hey words with quotes, spaces, $ and a line break stay one argument', () => {
	const line = heyLine(['My App', "it's", '$HOME', 'a\nb']);
	assert.equal(line, "timeout 8 hey --json 'My App' 'it'\\''s' '$HOME' 'a\nb'");
	assert.equal(heyLine(['DeskNotes', 'count', 'Window'], 3),
		'timeout 3 hey --json DeskNotes count Window');
	assert.equal(changesApplication('Set'), true);
	assert.equal(changesApplication('get'), false);
	assert.equal(changesApplication('quit'), true);
	// `let Window 0 do MoveBy` and a bare message such as `pres` change it too.
	assert.equal(changesApplication('let'), true);
	assert.equal(changesApplication('pres'), true);
	assert.equal(changesApplication(''), true);
	assert.deepEqual(splitWords('create Canvas with name="My Canvas" and size=1'),
		['create', 'Canvas', 'with', 'name="My Canvas"', 'and', 'size=1']);
	assert.deepEqual(splitWords("  it's  "), ["it's"]);
	assert.equal(describe({ what: 'B_REPLY', fields: [{ name: 'result', value: '"Hi"' }] }),
		'result: "Hi"');
});

test('a JSON reply is the only thing that counts', () => {
	const reply = readReply('{"ok":true,"what":"B_REPLY","fields":'
		+ '[{"name":"result","type":"B_INT32_TYPE","value":"2 (0x00000002)","number":2}]}');
	assert.equal(fieldNumber(reply, 'result'), 2);
	assert.equal(field(reply, 'result'), '2 (0x00000002)');
	assert.throws(() => readReply('Reply BMessage(B_REPLY):\n   "result" (B_INT32_TYPE) : 1\n'),
		/did not print JSON/);
	assert.throws(() => readReply(''), /did not print JSON/);
	assert.throws(() => readReply('{"ok":false}\n{"ok":false,"error":"x"}\n'),
		/did not print JSON/);
});
