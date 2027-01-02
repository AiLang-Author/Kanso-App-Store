'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const list = require('../lib/compile-list');
const clangd = require('../lib/clangd');

function tree(t, files) {
	const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-list-'));
	t.after(() => fs.rmSync(dir, { recursive: true, force: true }));
	for (const [name, text] of Object.entries(files)) {
		fs.mkdirSync(path.dirname(path.join(dir, name)), { recursive: true });
		fs.writeFileSync(path.join(dir, name), text);
	}
	return dir;
}

test('only the folders the #include lines need, quotes apart from angles', t => {
	const dir = tree(t, {
		'app/src/Main.cpp': '#include "Model.h"\n#include "net/Host.h"\n#include <own/Big.h>\n#include <Window.h>\n#include "Beside.h"\n',
		'app/src/Beside.h': '', 'app/model/Model.h': '', 'app/lib/net/Host.h': '',
		'app/third/own/Big.h': '', 'app/old/Window.h': '', 'app/unused/Never.h': '',
		'sys/Window.h': '',
	});
	const app = path.join(dir, 'app');
	const found = list.includeFolders(list.collect(app), path.join(dir, 'sys'));
	assert.deepEqual(found.quote, [path.join(app, 'lib'), path.join(app, 'model')]);
	assert.deepEqual(found.angle, [path.join(app, 'third')]);
});

test('the nearest of two headers with one name', t => {
	const dir = tree(t, {
		'a/src/One.cpp': '#include "Data.h"\n', 'a/include/Data.h': '', 'b/include/Data.h': '',
	});
	assert.deepEqual(list.includeFolders(list.collect(dir), '').quote, [path.join(dir, 'a/include')]);
});

test('C files get the C compiler and no C++ standard', t => {
	const dir = tree(t, { 'x.c': '', 'y.cpp': '' });
	const made = list.entriesFor({ dir }, { compiler: '/usr/bin/g++', flags: ['-std=c++17', '-I/k'] });
	assert.deepEqual(made.map(one => one.arguments), [
		['/usr/bin/gcc', '-I/k', '-c', path.join(dir, 'x.c')],
		['/usr/bin/g++', '-std=c++17', '-I/k', '-c', path.join(dir, 'y.cpp')],
	]);
});

test('write keeps other applications, drops deleted ones, and is quiet when nothing changed', t => {
	const dir = tree(t, { 'one/a.cpp': '', 'two/b.cpp': '', 'empty/readme': '' });
	const out = path.join(dir, 'storage', 'clangd');
	const options = { compiler: 'g++', flags: [], headers: '' };
	const app = name => ({ dir: path.join(dir, name) });
	const files = () => JSON.parse(fs.readFileSync(path.join(out, 'compile_commands.json'), 'utf8'))
		.map(one => path.basename(one.file)).sort();
	assert.equal(list.write(out, app('empty'), options), false);
	assert.equal(list.write(out, app('one'), options), true);
	assert.equal(list.write(out, app('two'), options), true);
	assert.equal(list.write(out, app('one'), options), false);
	assert.deepEqual(files(), ['a.cpp', 'b.cpp']);
	fs.rmSync(path.join(dir, 'two'), { recursive: true });
	fs.writeFileSync(path.join(dir, 'one', 'c.cpp'), '');
	assert.equal(list.write(out, app('one'), options), true);
	assert.deepEqual(files(), ['a.cpp', 'c.cpp']);
	fs.writeFileSync(path.join(out, 'compile_commands.json'), 'not json');
	assert.equal(list.write(out, app('one'), options), true);
	assert.deepEqual(files(), ['a.cpp', 'c.cpp']);
	assert.deepEqual(fs.readdirSync(path.join(dir, 'one')).sort(), ['a.cpp', 'c.cpp']);
});

test('a real build wins over the list this extension makes', t => {
	const dir = tree(t, { 'app/a.cpp': '' });
	const app = { kind: 'port', name: 'app', dir: path.join(dir, 'app') };
	const settings = { native: true, osDir: '', packageDir: dir };
	const before = clangd.plan(app, settings, { listDir: '/list' });
	assert.equal(before.own, true);
	assert.ok(before.arguments.includes('--compile-commands-dir=/list'));
	const build = path.join(dir, 'app', 'build');
	fs.mkdirSync(build);
	fs.writeFileSync(path.join(build, 'compile_commands.json'), JSON.stringify([
		{ directory: app.dir, file: 'a.cpp', command: 'g++ -c a.cpp' }]));
	const after = clangd.plan(app, settings, { listDir: '/list' });
	assert.equal(after.own, false);
	assert.ok(after.arguments.includes(`--compile-commands-dir=${build}`));
});
