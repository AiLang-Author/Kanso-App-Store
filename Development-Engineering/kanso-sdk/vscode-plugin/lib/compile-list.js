'use strict';
// A compile_commands.json for applications that have not been built yet.
//
// Without one, clangd knows only the open file: an application that keeps its
// headers in folders of its own shows errors, and rename and "find references"
// stop at the open file. The list goes in the extension's own storage, never
// in the application folder. A real build's list is always preferred.

const fs = require('fs');
const path = require('path');

const NAME = 'compile_commands.json';
const SOURCE = /\.(cpp|cc|cxx|c)$/i;
const HEADER = /\.(h|hh|hpp|hxx|inc)$/i;
const SKIP = /^(\..*|node_modules|pristine|stage|cache|objects\..*)$/;
const INCLUDE = /^[ \t]*#[ \t]*(?:include|import)[ \t]*([<"])([^>"\n]+)[>"]/gm;
const MAX_FILES = 6000;
const MAX_DEPTH = 10;
const MAX_TEXT = 1024 * 1024;
const MAX_APPS = 40;

/** Sources and headers under dir, bounded. Links are not followed. */
function collect(dir) {
	const sources = [];
	const headers = [];
	const stack = [{ dir, depth: 0 }];
	while (stack.length > 0 && sources.length + headers.length < MAX_FILES) {
		const next = stack.pop();
		let entries;
		try {
			entries = fs.readdirSync(next.dir, { withFileTypes: true });
		} catch {
			continue;
		}
		for (const entry of entries) {
			const full = path.join(next.dir, entry.name);
			if (entry.isDirectory()) {
				if (next.depth < MAX_DEPTH && !SKIP.test(entry.name))
					stack.push({ dir: full, depth: next.depth + 1 });
			} else if (entry.isFile() && SOURCE.test(entry.name)) {
				sources.push(full);
			} else if (entry.isFile() && HEADER.test(entry.name)) {
				headers.push(full);
			}
		}
	}
	return { sources: sources.sort(), headers: headers.sort() };
}

/** How many leading folders two paths share. */
function shared(left, right) {
	const a = left.split(path.sep);
	const b = right.split(path.sep);
	let count = 0;
	while (count < a.length && count < b.length && a[count] === b[count])
		count += 1;
	return count;
}

/**
 * The application's own folders its #include lines need. A folder needed only
 * by "quotes" is not searched for <angles>, so a header of the application
 * cannot stand in for a system header of the same name.
 */
function includeFolders(files, systemDir) {
	const byName = new Map();
	for (const header of files.headers) {
		const name = path.basename(header);
		if (!byName.has(name))
			byName.set(name, []);
		byName.get(name).push(header);
	}
	const quote = new Set();
	const angle = new Set();
	for (const file of [...files.sources, ...files.headers]) {
		let text;
		try {
			if (fs.statSync(file).size > MAX_TEXT)
				continue;
			text = fs.readFileSync(file, 'utf8');
		} catch {
			continue;
		}
		for (const match of text.matchAll(INCLUDE)) {
			const wanted = path.normalize(match[2].trim());
			if (path.isAbsolute(wanted) || wanted.startsWith('..'))
				continue;
			if (match[1] === '"' && fs.existsSync(path.join(path.dirname(file), wanted)))
				continue;
			if (match[1] === '<' && systemDir && fs.existsSync(path.join(systemDir, wanted)))
				continue;
			const found = (byName.get(path.basename(wanted)) || [])
				.filter(one => one.endsWith(path.sep + wanted));
			if (found.length === 0)
				continue;
			found.sort((a, b) => shared(b, file) - shared(a, file) || a.length - b.length);
			const folder = found[0].slice(0, -(wanted.length + 1));
			(match[1] === '<' ? angle : quote).add(folder);
		}
	}
	return { quote: [...quote].sort(), angle: [...angle].sort() };
}

/** Compile commands for every source of the application. */
function entriesFor(app, options) {
	const files = collect(app.dir);
	const folders = includeFolders(files, options.headers);
	const own = [
		...folders.quote.flatMap(one => ['-iquote', one]),
		// After the system's folders, so nothing of the system is hidden.
		...folders.angle.flatMap(one => ['-idirafter', one]),
	];
	const cxx = options.compiler || 'g++';
	const cc = cxx.replace(/g\+\+$/, 'gcc');
	return files.sources.map(file => {
		const plainC = /\.c$/i.test(file) && !file.endsWith('.C');
		const flags = plainC
			? options.flags.filter(one => !one.startsWith('-std=c++'))
			: options.flags;
		return {
			directory: app.dir, file,
			arguments: [plainC ? cc : cxx, ...own, ...flags, '-c', file],
		};
	});
}

/**
 * Put the application's commands in <dir>/compile_commands.json and keep those
 * of the applications opened before it. Returns true when the file changed.
 */
function write(dir, app, options) {
	const fresh = entriesFor(app, options);
	if (fresh.length === 0)
		return false;
	const file = path.join(dir, NAME);
	let before = '';
	let old = [];
	try {
		before = fs.readFileSync(file, 'utf8');
		const parsed = JSON.parse(before);
		if (Array.isArray(parsed))
			old = parsed.filter(one => one && typeof one.directory === 'string');
	} catch {
		old = [];
	}
	const others = [...new Set(old.map(one => one.directory))]
		.filter(one => one !== app.dir && fs.existsSync(one)).slice(0, MAX_APPS - 1);
	const kept = old.filter(one => others.includes(one.directory));
	const known = old.some(one => one.directory === app.dir);
	// Same order when nothing changed, so clangd does not read it again.
	const list = known
		? [...new Set(old.map(one => one.directory))]
			.flatMap(one => (one === app.dir ? fresh : kept.filter(it => it.directory === one)))
		: [...fresh, ...kept];
	const text = `${JSON.stringify(list, null, 1)}\n`;
	if (text === before)
		return false;
	fs.mkdirSync(dir, { recursive: true });
	const temporary = `${file}.${process.pid}.new`;
	fs.writeFileSync(temporary, text);
	fs.renameSync(temporary, file);
	return true;
}

module.exports = { collect, includeFolders, entriesFor, write };
