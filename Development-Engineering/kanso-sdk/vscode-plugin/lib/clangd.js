'use strict';
// Where clangd finds a Kanso application's compile commands and headers.
// Nothing here writes into an application folder. A clangd setting the user
// set is not changed: decide() says which values may be written.

const fs = require('fs');
const path = require('path');
const { run } = require('./run');
const { isFile, isFolder, TRIPLE } = require('./settings');

const EXTENSION_ID = 'llvm-vs-code-extensions.vscode-clangd';
const FLAT = path.join('src', 'kanso', 'libs', 'include', 'flat');
const NATIVE_HEADERS = '/usr/include/kanso';
const MAX_DATABASE = 64 * 1024 * 1024;
const MAX_WALK = 4000;
const WALK_DEPTH = 6;
const NAME = /^[A-Za-z0-9_+.~-]+$/;
const INSTALL = 'IntelliSense needs the clangd program and the extension '
	+ 'llvm-vs-code-extensions.vscode-clangd from Open VSX. No account or API key '
	+ 'is needed. On Kanso the program has to come from a package built with '
	+ 'GCC 13, as kpac-sign.sh accepts no other.';

/** The C++ compiler clangd may ask for system headers. One path, no glob. */
function compilerOf(settings) {
	if (!settings)
		return '';
	if (settings.native)
		return '/usr/bin/g++';
	return path.join(settings.buildrootDir || '', 'host', 'bin', `${TRIPLE}-g++`);
}

/**
 * `--query-driver` for that compiler and its C half, or '' when it is missing
 * or a pattern. A build compiles .c files with gcc beside g++.
 */
function driverArgument(file) {
	if (typeof file !== 'string' || file === '' || /[*?[\],]/.test(file))
		return '';
	if (!isFile(file))
		return '';
	const forC = file.replace(/g\+\+$/, 'gcc');
	const files = forC !== file && isFile(forC) ? [file, forC] : [file];
	return `--query-driver=${files.join(',')}`;
}

/** Sysroot of the cross compiler. Empty on Kanso, where the build is native. */
function sysrootOf(settings) {
	if (!settings || settings.native)
		return '';
	return path.join(settings.buildrootDir || '', 'host', TRIPLE, 'sysroot');
}

/** Flat Kanso headers, or /usr/include/kanso when this machine is Kanso. */
function headerDir(settings, paths = {}) {
	if (!settings)
		return '';
	const nativeHeaders = paths.nativeHeaders || NATIVE_HEADERS;
	if (settings.native && isFolder(nativeHeaders))
		return nativeHeaders;
	const flat = path.join(settings.osDir || '', FLAT);
	if (isFolder(flat))
		return flat;
	if (isFolder(nativeHeaders))
		return nativeHeaders;
	return '';
}

/** True when opening string.h in this folder reads String.h. */
function cStringHidden(dir) {
	if (!dir)
		return false;
	const be = path.join(dir, 'String.h');
	const cName = path.join(dir, 'string.h');
	if (!isFile(be))
		return false;
	let beStat;
	let cStat;
	try {
		beStat = fs.statSync(be);
		cStat = fs.statSync(cName);
	} catch {
		return false;
	}
	return beStat.dev === cStat.dev && beStat.ino === cStat.ino;
}

/** Flags for a file that is not in a compile database yet. */
function fallbackFlags(settings, paths = {}) {
	const headers = headerDir(settings, paths);
	if (!headers)
		return [];
	const flags = ['-std=c++17', '-Wno-multichar'];
	if (!cStringHidden(headers))
		flags.push(`-I${headers}`);
	const root = sysrootOf(settings);
	if (root && isFolder(root)) {
		flags.push(`--sysroot=${root}`);
		flags.push(`--target=${TRIPLE}`);
	}
	return flags;
}

/** Parse compile_commands.json, or say why it cannot be used. */
function readDatabase(file) {
	let text;
	try {
		const size = fs.statSync(file).size;
		if (size > MAX_DATABASE)
			return { ok: false, error: 'too large', entries: null };
		text = fs.readFileSync(file, 'utf8');
	} catch {
		return { ok: false, error: 'unreadable', entries: null };
	}
	let parsed;
	try {
		parsed = JSON.parse(text);
	} catch {
		return { ok: false, error: 'not json', entries: null };
	}
	if (!Array.isArray(parsed))
		return { ok: false, error: 'not a list', entries: null };
	return { ok: true, error: '', entries: parsed };
}

/** True when a compile command builds a file inside the application. */
function mentions(entries, dir) {
	const root = path.resolve(dir) + path.sep;
	for (const entry of entries) {
		if (!entry || typeof entry.file !== 'string')
			continue;
		const base = typeof entry.directory === 'string' ? entry.directory : dir;
		const full = path.resolve(base, entry.file);
		if (full.startsWith(root))
			return true;
	}
	return false;
}

/** compile_commands.json files under root, bounded, skipping unpacked trees. */
function filesNamed(root, name) {
	const found = [];
	const stack = [{ dir: root, depth: 0 }];
	let seen = 0;
	while (stack.length > 0 && seen < MAX_WALK) {
		const next = stack.pop();
		seen += 1;
		let entries;
		try {
			entries = fs.readdirSync(next.dir, { withFileTypes: true });
		} catch {
			continue;
		}
		for (const entry of entries) {
			if (entry.name.startsWith('.') || entry.name === 'pristine'
					|| entry.name === 'stage' || entry.name === 'cache')
				continue;
			const full = path.join(next.dir, entry.name);
			if (entry.isFile() && entry.name === name)
				found.push(full);
			else if (entry.isDirectory() && next.depth < WALK_DEPTH)
				stack.push({ dir: full, depth: next.depth + 1 });
		}
	}
	return found;
}

/** A path that stays inside the packages folder. */
function safeJoin(parent, name) {
	if (!parent || !NAME.test(name || ''))
		return '';
	return path.join(parent, name);
}

/** Places a build may have written compile_commands.json. Read only. */
function databaseCandidates(app, settings) {
	const files = [];
	const add = file => {
		if (file && isFile(file) && !files.includes(file))
			files.push(file);
	};
	if (app.kind === 'native') {
		const sdk = safeJoin(path.join(settings.packageDir || '', 'sdk-build'), app.name);
		const native = settings.nativeBuildDir || '';
		const ordered = settings.native ? [sdk, native] : [native, sdk];
		for (const dir of ordered)
			add(dir ? path.join(dir, 'compile_commands.json') : '');
		return files;
	}
	if (app.kind === 'port') {
		const leaf = NAME.test(app.packageName || '') && NAME.test(app.version || '')
			? `${app.packageName}-${app.version}` : '';
		const work = leaf ? path.join(settings.packageDir || '', 'work', leaf) : '';
		if (work && isFolder(work)) {
			add(path.join(work, 'compile_commands.json'));
			for (const file of filesNamed(work, 'compile_commands.json'))
				add(file);
		}
	}
	if (typeof app.dir === 'string') {
		add(path.join(app.dir, 'build', 'compile_commands.json'));
		add(path.join(app.dir, 'work', 'compile_commands.json'));
	}
	return files;
}

/** Which build produced this database. */
function databaseKind(file, app, settings) {
	const dir = path.resolve(path.dirname(file));
	if (settings.nativeBuildDir && dir === path.resolve(settings.nativeBuildDir))
		return 'native';
	if (dir.split(path.sep).includes('sdk-build'))
		return 'sdk';
	if (app.kind === 'port')
		return 'port';
	return 'app';
}

/** The compile database that lists this application, or an empty result. */
function findDatabase(app, settings) {
	const empty = { file: '', dir: '', kind: '', error: '' };
	if (!app || typeof app.dir !== 'string' || app.dir === '')
		return empty;
	let error = '';
	for (const file of databaseCandidates(app, settings || {})) {
		const read = readDatabase(file);
		if (!read.ok) {
			error = read.error;
			continue;
		}
		error = '';
		if (!mentions(read.entries, app.dir))
			continue;
		return {
			file, dir: path.dirname(file), error: '',
			kind: databaseKind(file, app, settings || {}),
		};
	}
	return { ...empty, error };
}

/** What to tell the clangd extension. `arguments` are its server arguments. */
function plan(app, settings, paths = {}) {
	const headers = headerDir(settings, paths);
	const database = findDatabase(app, settings);
	const args = [];
	const driver = driverArgument(compilerOf(settings));
	if (driver)
		args.push(driver);
	// Before the first build: the list this extension keeps in its own storage.
	const own = !database.dir && Boolean(paths.listDir);
	if (database.dir || own)
		args.push(`--compile-commands-dir=${database.dir || paths.listDir}`);
	return {
		compiler: compilerOf(settings),
		arguments: args,
		fallbackFlags: fallbackFlags(settings, paths),
		database,
		own,
		headers,
		hidden: Boolean(headers) && cStringHidden(headers),
	};
}

/** Same strings in the same order. */
function same(left, right) {
	if (!Array.isArray(left) || !Array.isArray(right) || left.length !== right.length)
		return false;
	for (let index = 0; index < left.length; index++) {
		if (left[index] !== right[index])
			return false;
	}
	return true;
}

/** True when this clangd value was set by the user, not by us. */
function userOwns(key, slot, applied) {
	const origin = slot && slot.origin;
	if (origin === 'workspace' || origin === 'folder')
		return true;
	if (origin !== 'global')
		return false;
	if (!applied || !Object.prototype.hasOwnProperty.call(applied, key))
		return true;
	return !same(applied[key], slot.value || []);
}

/**
 * Which clangd settings may be written. `applied` is what we wrote last, or
 * null before the first write. A workspace value is never replaced.
 */
function decide(slots, applied, wanted) {
	const updates = {};
	const blocked = [];
	for (const key of ['arguments', 'fallbackFlags']) {
		const slot = (slots && slots[key]) || { origin: 'default', value: [] };
		const value = Array.isArray(slot.value) ? slot.value : [];
		const next = (wanted && wanted[key]) || [];
		if (userOwns(key, { ...slot, value }, applied)) {
			blocked.push(key);
			continue;
		}
		if (!same(value, next))
			updates[key] = next;
	}
	const changing = Object.keys(updates).length > 0;
	return {
		updates: changing ? updates : null,
		ask: applied == null && changing,
		blocked,
	};
}

/** The version line from `clangd --version`, or ''. */
function parseVersion(text) {
	const match = /clangd version (\S+)/.exec(text || '');
	return match ? match[1] : '';
}

/** One optional setup-page line: the version, or how to get clangd. */
async function setupLine(file = 'clangd') {
	const done = await run(file, ['--version']);
	const text = `${done.stdout}\n${done.stderr}`.trim();
	if (done.code !== 0) {
		return {
			id: 'clangd', title: 'clangd', state: 'optional',
			detail: 'not found', fix: INSTALL, setting: '',
		};
	}
	const version = parseVersion(text);
	return {
		id: 'clangd', title: 'clangd', state: 'ok',
		detail: version ? `clangd ${version}` : (text.split('\n')[0] || 'clangd'),
		fix: '', setting: '',
	};
}

module.exports = {
	EXTENSION_ID, INSTALL, MAX_DATABASE, compilerOf, driverArgument, headerDir,
	cStringHidden, fallbackFlags, findDatabase, plan, decide, parseVersion,
	setupLine,
};
