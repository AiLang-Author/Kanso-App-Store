#!/usr/bin/env node
'use strict';
// Makes data/beapi.json, the index behind BeAPI completion and hover.
//
// usage: make-api-index.js <Kanso OS checkout | header folder> [output]
//
// The headers are read by clang, so the signatures are the compiler's and not
// a guess. Run it again when the headers change. Needs clang++ on PATH.
//
// Format: { headers: [name], classes: { name: { header, bases, members } },
// constants: { name: header }, functions: { name: [header, signature] } }.
// A member is [name, kind, signature, access]: kind m method, c constructor,
// f field; access p public, r protected. Private members are left out.

const fs = require('fs');
const os = require('os');
const path = require('path');
const { spawnSync } = require('child_process');

const FLAT = 'src/kanso/libs/include/flat';
// The public kits. The other headers are private or are for drivers.
const KITS = ['app', 'kernel', 'device', 'interface', 'locale', 'media', 'midi', 'midi2',
	'storage', 'support', 'translation', 'game', 'mail', 'opengl', 'net'];
const PRIVATE = /private|^_|^(ServerInterface|DataExchange|ResourcesContainer|\w*Defs?Private|PEF|ResourcesDefs|DynamicBuffer|TimedEventQueuePrivate|ServerMemoryAllocator|ServerReadOnlyMemory|TypeOps|WorkspacesPrivate|AppServerLink|LinkReceiver|LinkSender|PortLink|PictureDataWriter|locks|util|TranslatorWindow)\.h$/i;

function clang(folder, file, extra) {
	return spawnSync('clang++', ['-std=c++17', '-fsyntax-only', '-Wno-everything',
		'-I', folder, ...extra, file],
	{ encoding: 'utf8', maxBuffer: 4 * 1024 * 1024 * 1024 });
}

/** Headers of the public kits that compile on their own. */
function usableHeaders(folder, scratch) {
	const usable = [];
	for (const name of fs.readdirSync(folder).sort()) {
		if (!name.endsWith('.h') || PRIVATE.test(name))
			continue;
		const real = fs.realpathSync(path.join(folder, name));
		if (!KITS.includes(path.basename(path.dirname(real))))
			continue;
		const file = path.join(scratch, 'one.cpp');
		fs.writeFileSync(file, `#include <${name}>\n`);
		if (clang(folder, file, []).status === 0)
			usable.push(name);
		else
			console.error(`left out, it does not compile alone: ${name}`);
	}
	return usable;
}

/** Walk clang's tree. It names a file only when the file changes. */
class Reader {
	constructor(folder, headers) {
		this.names = new Map(headers.map(name =>
			[fs.realpathSync(path.join(folder, name)), name]));
		this.file = '';
		this.index = { headers, classes: {}, constants: {}, functions: {} };
	}

	place(node) {
		for (const spot of [node.loc, node.range && node.range.begin]) {
			const at = spot && (spot.expansionLoc || spot);
			if (at && at.file)
				this.file = at.file;
		}
	}

	header() {
		if (!this.cache)
			this.cache = new Map();
		if (!this.cache.has(this.file)) {
			let real = '';
			try {
				real = fs.realpathSync(this.file);
			} catch { /* a built-in place */ }
			this.cache.set(this.file, this.names.get(real) || '');
		}
		return this.cache.get(this.file);
	}

	/** Visit every node in order, so that the current file stays right. */
	track(node) {
		this.place(node);
		for (const inner of node.inner || [])
			this.track(inner);
	}

	top(nodes) {
		for (const node of nodes) {
			this.place(node);
			const header = this.header();
			if (node.kind === 'CXXRecordDecl' && node.completeDefinition && node.name)
				this.record(node, header);
			else if (node.kind === 'EnumDecl')
				this.constants(node, header);
			else if (node.kind === 'LinkageSpecDecl' || node.kind === 'NamespaceDecl')
				this.group(node);
			else
				this.global(node, header);
		}
	}

	group(node) {
		// Names inside BPrivate are not for applications.
		if (node.name && /private/i.test(node.name))
			this.track(node);
		else
			this.top(node.inner || []);
	}

	global(node, header) {
		if (header && node.kind === 'FunctionDecl' && !node.name.startsWith('_')
				&& !node.name.startsWith('operator')) {
			this.index.functions[node.name] = [header, signature(node)];
		}
		if (header && node.kind === 'VarDecl' && /^B_|^be_/.test(node.name || ''))
			this.index.constants[node.name] = header;
		for (const inner of node.inner || [])
			this.track(inner);
	}

	constants(node, header) {
		for (const inner of node.inner || []) {
			if (header && inner.kind === 'EnumConstantDecl')
				this.index.constants[inner.name] = header;
			this.track(inner);
		}
	}

	record(node, header) {
		const members = [];
		let access = node.tagUsed === 'class' ? 'private' : 'public';
		for (const inner of node.inner || []) {
			this.place(inner);
			if (inner.kind === 'AccessSpecDecl')
				access = inner.access;
			else if (inner.kind === 'EnumDecl' && access !== 'private')
				this.constants(inner, header);
			else if (access !== 'private' && !inner.isImplicit)
				member(inner, access, members);
			this.track(inner);
		}
		if (!header || node.name.startsWith('_'))
			return;
		this.index.classes[node.name] = {
			header, members,
			bases: (node.bases || []).filter(base => base.access === 'public')
				.map(base => base.type.qualType),
		};
	}
}

const MEMBER_KINDS = {
	CXXMethodDecl: 'm', CXXConstructorDecl: 'c', FieldDecl: 'f' };

function member(node, access, members) {
	const kind = MEMBER_KINDS[node.kind];
	if (!kind || !node.name || node.explicitlyDeleted
			|| node.name.startsWith('_') || node.name.startsWith('operator'))
		return;
	const text = kind === 'f'
		? `${node.type.qualType} ${node.name}`.replace(/ ([*&]+)/g, '$1') : signature(node);
	members.push([node.name, kind, text, access === 'public' ? 'p' : 'r']);
}

/** `status_t Archive(BMessage *data, bool deep = …) const` */
function signature(node) {
	const parameters = (node.inner || [])
		.filter(inner => inner.kind === 'ParmVarDecl')
		.map(one => [one.type.qualType, one.name].filter(Boolean).join(' ')
			+ (one.init ? ' = …' : ''));
	if (node.variadic)
		parameters.push('...');
	const type = node.type.qualType;
	const returned = node.kind === 'CXXConstructorDecl' ? ''
		: type.slice(0, type.indexOf('(')).trim() + ' ';
	const before = [node.virtual && 'virtual', node.storageClass === 'static' && 'static']
		.filter(Boolean).map(word => word + ' ').join('');
	const after = /\)\s*const\b[^)]*$/.test(type) ? ' const' : '';
	return `${before}${returned}${node.name}(${parameters.join(', ')})${after}`
		.replace(/ ([*&]+)/g, '$1');
}

function main() {
	const [given, output = path.join(__dirname, '../data/beapi.json')] =
		process.argv.slice(2);
	if (!given) {
		console.error('usage: make-api-index.js <Kanso OS checkout | header folder> [output]');
		process.exit(2);
	}
	const inside = path.join(given, FLAT);
	const folder = path.resolve(fs.existsSync(inside) ? inside : given);
	const scratch = fs.mkdtempSync(path.join(os.tmpdir(), 'beapi-'));
	try {
		const headers = usableHeaders(folder, scratch);
		const all = path.join(scratch, 'all.cpp');
		fs.writeFileSync(all, headers.map(name => `#include <${name}>\n`).join(''));
		const tree = path.join(scratch, 'tree.json');
		const handle = fs.openSync(tree, 'w');
		const done = spawnSync('clang++', ['-std=c++17', '-fsyntax-only',
			'-Wno-everything', '-I', folder, '-Xclang', '-ast-dump=json', all],
		{ stdio: ['ignore', handle, 'inherit'] });
		fs.closeSync(handle);
		if (done.status !== 0)
			throw new Error('clang could not read the headers together');
		console.error(`${headers.length} headers, tree of ${
			Math.round(fs.statSync(tree).size / 1048576)} MB`);
		const reader = new Reader(folder, headers);
		reader.top(readTopLevel(tree));
		fs.writeFileSync(output, JSON.stringify(reader.index) + '\n');
		const { classes, constants, functions } = reader.index;
		console.error(`${Object.keys(classes).length} classes, `
			+ `${Object.keys(constants).length} constants, `
			+ `${Object.keys(functions).length} functions in ${output}`);
	} finally {
		fs.rmSync(scratch, { recursive: true, force: true });
	}
}

/**
 * The declarations at the top of the tree, one after another. A string cannot
 * hold the whole file, and clang indents it, so each one is cut out by the
 * lines that begin and end it.
 */
function* readTopLevel(file) {
	const OPEN = '    {';
	const CLOSE = /^    \},?$/;
	const handle = fs.openSync(file, 'r');
	const block = Buffer.alloc(1 << 24);
	const { StringDecoder } = require('string_decoder');
	const decoder = new StringDecoder('utf8');
	let rest = '';
	let lines = null;
	for (let got = fs.readSync(handle, block); got > 0; got = fs.readSync(handle, block)) {
		const all = (rest + decoder.write(block.subarray(0, got))).split('\n');
		rest = all.pop();
		for (const text of all) {
			if (text === OPEN)
				lines = [];
			if (lines)
				lines.push(text);
			if (lines && CLOSE.test(text)) {
				yield JSON.parse(lines.join('\n').replace(/,$/, ''));
				lines = null;
			}
		}
	}
	fs.closeSync(handle);
}

main();
