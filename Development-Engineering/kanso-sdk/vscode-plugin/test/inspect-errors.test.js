'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const inspect = require('../lib/inspect');

// A stand-in ssh that prints and exits as told.
function withSsh(t, script) {
	const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-ssh-'));
	fs.writeFileSync(path.join(dir, 'ssh'), `#!/bin/sh\n${script}\n`, { mode: 0o755 });
	const before = process.env.PATH;
	process.env.PATH = `${dir}:${before}`;
	t.after(() => {
		process.env.PATH = before;
		fs.rmSync(dir, { recursive: true, force: true });
	});
}
const settings = {
	host: '127.0.0.1', port: 2222, sshUser: 'root', user: 'root', sessionUser: 'admin',
};

test('inspect: each way hey can be silent has its own message', async t => {
	await t.test('no connection', async t => {
		withSsh(t, 'echo "Connection refused" >&2; exit 255');
		await assert.rejects(inspect.ask(settings, ['App', 'get']),
			error => /does not answer.*refused/.test(error.message) && !/--json/.test(error.message));
	});
	await t.test('no hey', async t => {
		withSsh(t, 'echo "hey: not found" >&2; exit 127');
		await assert.rejects(inspect.ask(settings, ['App', 'get']), /hey is not on this/);
	});
	await t.test('the hey without --json', async t => {
		withSsh(t, 'exit 1');
		await assert.rejects(inspect.ask(settings, ['App', 'get']), /no --json option yet/);
	});
	await t.test('no answer in time', async t => {
		withSsh(t, 'exit 124');
		await assert.rejects(inspect.ask(settings, ['App', 'get']), /did not answer in time/);
	});
});
