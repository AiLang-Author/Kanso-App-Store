'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const zlib = require('zlib');
const apps = require('../lib/app');
const beapi = require('../lib/beapi');
const checks = require('../lib/checks');
const commands = require('../lib/commands');
const create = require('../lib/create');
const { ppmToPng, crc32 } = require('../lib/png');
const { parseInfo, programOf } = require('../lib/package');
const remote = require('../lib/remote');
const { resolve, toVariables } = require('../lib/settings');
const { Server, TOOLS } = require('../lib/mcp');

function folder(t) {
	const made = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-test-'));
	t.after(() => fs.rmSync(made, { recursive: true, force: true }));
	return made;
}

test('settings: given, then the variable, then the default', () => {
	const env = { KANSO_OS_DIR: '/os', KANSO_BR_OUT: '/br' };
	const settings = resolve({ osDir: '/mine', port: 2300 }, env);
	assert.equal(settings.osDir, '/mine');
	assert.equal(settings.buildrootDir, '/br');
	assert.equal(settings.packageDir, path.join(os.homedir(), 'kanso-kpac-out'));
	assert.equal(settings.port, 2300);
	assert.ok(!Object.keys(toVariables(settings)).some(name => /KEY/.test(name)));
});

test('CMake call: comments, quotes and names inside other words', () => {
	const text = `# kanso_port_program(Wrong)
if(X)
	kanso_port_program(NoteCounter # the target
		PACKAGE_SUMMARY "Counts (all) notes"
		PACKAGE_VERSION 1.2.3)
endif()`;
	assert.deepEqual(apps.cmakeCall(text, 'kanso_port_program'),
		['NoteCounter', 'PACKAGE_SUMMARY', 'Counts (all) notes', 'PACKAGE_VERSION', '1.2.3']);
	assert.equal(apps.cmakeCall('add_executable(x y)', 'kanso_port_program'), null);
});

test('new native application', t => {
	const tree = folder(t);
	const dir = create.create({ kind: 'native', tree, category: 'Games',
		name: 'TicTac', summary: 'A small game', author: 'Pat' });
	const app = apps.describe(dir);
	assert.equal(app.spec, 'Games/tictac');
	assert.deepEqual([app.kind, app.target, app.version, app.packageName, app.program],
		['native', 'TicTac', '1.0.0', 'tictac', 'TicTac']);
	assert.match(fs.readFileSync(path.join(tree, 'THIRD_PARTY.md'), 'utf8'), /\| tictac \|/);
	for (const file of fs.readdirSync(dir))
		assert.doesNotMatch(fs.readFileSync(path.join(dir, file), 'utf8'), /@[A-Z_]+@/);
	assert.throws(() => create.create({ kind: 'native', tree, category: 'Games',
		name: 'TicTac', summary: 'x', author: 'y' }), /exists already/);
});

test('new application: values that would break a file are refused', t => {
	const tree = folder(t);
	const good = { kind: 'port', tree, category: 'Games', name: 'foo', summary: 'A game',
		licence: 'MIT', home: 'https://a.org', source: 'https://a.org/f.tar.gz',
		version: '1', sha256: 'a'.repeat(64), system: 'make' };
	for (const bad of [{ summary: 'x"; rm -rf /' }, { summary: '$(id)' }, { summary: 'a\nb' },
		{ licence: '`id`' }, { version: '../1' }, { name: '../up' }, { name: 'a-b' },
		{ category: 'docs' }, { sha256: 'z' }, { source: 'file:///etc/passwd' }])
		assert.throws(() => create.create({ ...good, ...bad }), undefined, JSON.stringify(bad));
	assert.deepEqual(fs.readdirSync(tree), []);
	create.create(good);
});

test('THIRD_PARTY.md: the line goes to the end of the right table', () => {
	const text = '# L\n\n## Applications\n\n| P | V | L |\n|---|---|---|\n| a | 1 | x |\n\n## Native applications\n\n| P | V | L |\n|---|---|---|\n| b | 1 | y |\n';
	const lines = create.withThirdPartyLine(text, { kind: 'port', category: 'Games',
		folder: 'foo', version: '2', licence: 'MIT', home: 'https://a.org' }).split('\n');
	assert.equal(lines[7], '| foo | 2 | MIT. https://a.org |');
	assert.equal(lines[8], '');
});

test('kpac info', () => {
	const info = parseInfo('kpac\t1\tfoo\t1.0\tx86_64\tA foo\nkind\tcli\nrequires\tkanso_base\t>=\t2026.4\n'
		+ 'member\tdir\t0755\t0\t0\tusr/bin\nmember\tfile\t0755\t9\tabc\tusr/bin/foo\nsignature\tpresent\n');
	assert.deepEqual([info.name, info.version, info.kind, info.signed, info.requires],
		['foo', '1.0', 'cli', true, ['kanso_base']]);
	assert.equal(programOf(null, info), 'foo');
});

test('summary: a check that did not run is never a pass', () => {
	const one = (status, blocksSigning) => ({ status, blocksSigning, findings: [] });
	const signing = results => checks.summarize('f', { name: 'a', version: '1' }, results).signing;
	assert.equal(signing([one('pass', true), one('warning', false)]), 'accepted');
	assert.equal(signing([one('pass', true), one('notrun', true)]), 'unknown');
	assert.equal(signing([one('fail', true), one('notrun', true)]), 'refused');
	assert.equal(signing([one('pass', true), one('fail', false)]), 'accepted');
});

test('remote: names that are not names are refused', () => {
	const settings = resolve({}, {});
	assert.throws(() => remote.launchCommand('x; reboot', settings));
	assert.throws(() => remote.launchCommand('Tipster', { ...settings, sessionUser: 'a b' }));
	assert.throws(() => remote.sshArguments({ ...settings, host: '-oProxyCommand=id' }));
	assert.throws(() => commands.publish('f', { category: 'Games', tree: '/' }, settings, 'k', '-x'));
	assert.equal(remote.shellQuote("it's"), `'it'\\''s'`);
	assert.ok(remote.sshArguments({ ...settings, host: '192.0.2.10' })
		.includes('StrictHostKeyChecking=accept-new'));
	assert.match(require('../lib/inspect').jsonMissing('hey printed nothing'),
		/no --json option yet/);
	const target = remote.debugTarget('V2Probe', { ...settings, sessionUser: 'admin' });
	assert.equal(target.includes('\n'), false);
	assert.match(target, /gdbserver --once - \/usr\/bin\/V2Probe/);
});

test('PPM to PNG', () => {
	assert.equal(crc32(Buffer.from('123456789')), 0xcbf43926);
	const pixels = Buffer.from([255, 0, 0, 0, 255, 0, 0, 0, 255, 9, 9, 9]);
	const png = ppmToPng(Buffer.concat([Buffer.from('P6\n2 2\n255\n'), pixels]));
	const at = png.indexOf('IDAT');
	const rows = zlib.inflateSync(png.subarray(at + 4, at + 4 + png.readUInt32BE(at - 4)));
	assert.deepEqual([...rows], [0, 255, 0, 0, 0, 255, 0, 0, 0, 0, 255, 9, 9, 9]);
	assert.throws(() => ppmToPng(Buffer.from('P6\n2 2\n255\nxx')), /cut off/);
});

const index = beapi.load();
const HEADER = 'class MainWindow : public BWindow {\npublic:\n\tMainWindow();\nprivate:\n\tBStringView* fText;\n};\n';
const names = result => result.members.map(one => one.name);

test('BeAPI: members through a pointer, with what is inherited', () => {
	const text = 'void\nMainWindow::Go()\n{\n\tBButton* button = new BButton("a");\n\tbutton->';
	const found = beapi.complete(index, text, [HEADER]);
	assert.equal(found.type, 'BButton');
	assert.ok(names(found).includes('SetFlat'));
	assert.ok(names(found).includes('SetEnabled'), 'from BControl');
	assert.ok(names(found).includes('Invalidate'), 'from BView');
	assert.ok(!names(found).includes('LayoutInvalidated'), 'protected');
});

test('BeAPI: a field from the header, this and the class itself', () => {
	const body = 'void\nMainWindow::Go()\n{\n\t';
	assert.equal(beapi.complete(index, body + 'fText->', [HEADER]).type, 'BStringView');
	const own = beapi.complete(index, body + 'this->', [HEADER]);
	assert.equal(own.type, 'MainWindow');
	assert.ok(names(own).includes('SetTitle'));
	assert.ok(names(beapi.complete(index, body + 'SetTi', [HEADER])).includes('SetTitle'));
	assert.equal(beapi.complete(index, 'auto* view = new BView("a", 0);\nview->').type, 'BView');
	assert.deepEqual(beapi.complete(index, 'int number = 1;\nnumber.').members, []);
});

test('BeAPI: headers and looking up', () => {
	assert.ok(beapi.complete(index, '#include <Bu').headers.includes('Button.h'));
	assert.equal(beapi.complete(index, 'x').kind, 'none');
	assert.equal(beapi.lookUp(index, 'B_QUIT_REQUESTED')[0].header, 'AppDefs.h');
	assert.equal(beapi.lookUp(index, 'snooze')[0].signature, 'status_t snooze(bigtime_t amount)');
	assert.equal(beapi.lookUpMember(index, 'Invalidate', 'BButton')[0].owner, 'BView');
	assert.deepEqual(beapi.lookUp(index, 'constructor'), []);
});

test('agent server: handshake, errors, and no way to sign', async () => {
	const sent = [];
	const server = new Server(resolve({}, {}), '0', message => sent.push(message));
	const send = message => server.receive(JSON.stringify({ jsonrpc: '2.0', ...message }));
	await send({ id: 1, method: 'initialize', params: { protocolVersion: '2025-03-26' } });
	assert.equal(sent[0].result.protocolVersion, '2025-03-26');
	await send({ method: 'notifications/initialized' });
	assert.equal(sent.length, 1);
	await send({ id: 2, method: 'tools/list' });
	const tools = sent[1].result.tools;
	assert.ok(tools.every(one => /^[a-z_]+$/.test(one.name) && !('work' in one)));
	assert.ok(!tools.some(one => /sign|publish/.test(one.name)));
	await send({ id: 3, method: 'tools/call', params: { name: 'kanso_sign' } });
	assert.equal(sent[2].error.code, -32602);
	await send({ id: 4, method: 'tools/call', params: { name: 'kanso_build', arguments: { app: 'a/b', path: '/' } } });
	assert.match(sent[3].error.message, /no argument path/);
	await send({ id: 5, method: 'tools/call', params: { name: 'kanso_build', arguments: { app: '../../etc' } } });
	assert.equal(sent[4].result.isError, true);
	await server.receive('{');
	assert.equal(sent[5].error.code, -32700);
	await send({ id: 6, method: 'tools/call', params: { name: 'kanso_api', arguments: { name: 'BWindow::Show' } } });
	assert.match(sent[6].result.content[0].text, /virtual void Show\(\)/);
	assert.equal(TOOLS.length, 9);
});
