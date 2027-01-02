'use strict';
// One application folder, <Category>/<app>, and the package it makes.
// The rules are APP_POLICY.md's; how it is built is kpac-port.sh's (ports) and
// kanso_port_program's (native applications).

const fs = require('fs');
const path = require('path');
const { isFile, isFolder } = require('./settings');

const SPEC = /^[A-Za-z0-9_-]+\/[A-Za-z0-9_+.-]+$/;
const NOT_CATEGORIES = new Set([
	'AGENT', 'App-Store-Scripts-Tools-Packager', 'docs', 'sources']);

function readText(file) {
	try {
		return fs.readFileSync(file, 'utf8');
	} catch {
		return '';
	}
}

/** Arguments of the first `name(...)` call in a CMake file, or null. */
function cmakeCall(text, name) {
	const start = text.search(new RegExp(`^[ \\t]*${name}[ \\t]*\\(`, 'm'));
	if (start < 0)
		return null;
	const rest = text.slice(text.indexOf('(', start) + 1);
	const words = [];
	const token = /#[^\n]*|"((?:[^"\\]|\\.)*)"|(\))|([^\s()"#]+)/g;
	for (let match = token.exec(rest); match; match = token.exec(rest)) {
		if (match[2])
			return words;
		if (match[1] !== undefined)
			words.push(match[1]);
		else if (match[3])
			words.push(match[3]);
	}
	return null;
}

function wordAfter(words, key) {
	const at = words.indexOf(key);
	return at < 0 || at + 1 >= words.length ? '' : words[at + 1];
}

/** KEY=value or KEY="value" on a line of its own in a shell file. */
function shellValue(text, key) {
	const match = new RegExp(
		`^${key}=(?:"([^"]*)"|'([^']*)'|(\\S*))`, 'm').exec(text);
	if (!match)
		return '';
	return (match[1] ?? match[2] ?? match[3] ?? '').trim();
}

function describePort(app, recipes) {
	// kpac-port.sh builds the last recipe in name order.
	const recipe = recipes.sort().at(-1);
	const build = readText(path.join(app.dir, 'kanso.build'));
	const version = recipe.slice(0, -'.recipe'.length).split('-').slice(1).join('-');
	return {
		...app, kind: 'port', version, packageName: app.name,
		wave: shellValue(build, 'wave') || 'wave1',
		window: shellValue(build, 'section') !== '',
		program: shellValue(build, 'menu'),
	};
}

function describeNative(app, words) {
	const target = words[0];
	return {
		...app, kind: 'native', target,
		version: wordAfter(words, 'PACKAGE_VERSION') || '1.0.0',
		packageName: wordAfter(words, 'PACKAGE_NAME') || target.toLowerCase(),
		window: wordAfter(words, 'PACKAGE_SECTION') !== 'none',
		program: wordAfter(words, 'OUTPUT_NAME') || target,
	};
}

/** What is known about an application folder, or null if it is not one. */
function describe(dir) {
	const name = path.basename(dir);
	const category = path.basename(path.dirname(dir));
	const app = {
		dir, name, category, spec: `${category}/${name}`,
		tree: path.dirname(path.dirname(dir)),
	};
	if (!SPEC.test(app.spec) || !isFolder(dir) || NOT_CATEGORIES.has(category))
		return null;
	const files = fs.readdirSync(dir);
	const recipes = files.filter(file => file.endsWith('.recipe'));
	if (files.includes('kanso.build') && recipes.length > 0)
		return describePort(app, recipes);
	const words = cmakeCall(
		readText(path.join(dir, 'CMakeLists.txt')), 'kanso_port_program');
	if (words && words.length > 0)
		return describeNative(app, words);
	const script = ['pack-kpac.sh', 'build.sh'].find(file => files.includes(file));
	if (script) {
		return {
			...app, kind: 'script', version: '', packageName: name, script,
			window: true, program: '',
		};
	}
	return null;
}

/** The application folder that holds `start`, or null. */
function find(start) {
	let folder = isFolder(start) ? start : path.dirname(start);
	while (path.dirname(folder) !== folder) {
		const app = describe(folder);
		if (app)
			return app;
		folder = path.dirname(folder);
	}
	return null;
}

/** Every application folder of a tree. */
function list(tree) {
	const found = [];
	for (const category of fs.readdirSync(tree).sort()) {
		const parent = path.join(tree, category);
		if (category.startsWith('.') || NOT_CATEGORIES.has(category)
				|| !isFolder(parent))
			continue;
		for (const name of fs.readdirSync(parent).sort()) {
			const app = describe(path.join(parent, name));
			if (app)
				found.push(app);
		}
	}
	return found;
}

function fromSpec(tree, spec) {
	if (!SPEC.test(spec) || spec.includes('..'))
		return null;
	return describe(path.join(tree, spec));
}

/** A package of this exact name already in the package directory, or ''. */
function namedPackage(folder, fileName) {
	if (!isFolder(folder))
		return '';
	const found = [];
	const consider = full => {
		if (path.basename(full) === fileName && isFile(full))
			found.push(full);
	};
	for (const entry of fs.readdirSync(folder)) {
		const full = path.join(folder, entry);
		if (isFolder(full) && entry !== 'work' && entry !== 'cache') {
			for (const inner of fs.readdirSync(full))
				consider(path.join(full, inner));
		} else {
			consider(full);
		}
	}
	const age = file => fs.statSync(file).mtimeMs;
	return found.sort((a, b) => age(b) - age(a))[0] || '';
}

/**
 * Where the build puts the package. A copy already in the package directory
 * counts: a native build writes under native-build/kpac, and a finished
 * package is often moved into a wave folder beside it. Empty when only the
 * script knows.
 */
function packageFile(app, settings) {
	const file = `${app.packageName}-${app.version}-x86_64.kpac`;
	if (app.kind === 'port') {
		const waved = path.join(settings.packageDir, app.wave, file);
		return isFile(waved) ? waved : (namedPackage(settings.packageDir, file) || waved);
	}
	if (app.kind === 'native') {
		const built = path.join(settings.nativeBuildDir, 'kpac', file);
		return isFile(built) ? built : (namedPackage(settings.packageDir, file) || built);
	}
	return newestPackage(settings.packageDir, app.packageName);
}

/** `name-<version>-x86_64.kpac`, where the version starts with a digit. */
function packageFiles(folder, name) {
	if (!isFolder(folder))
		return [];
	const found = [];
	for (const entry of fs.readdirSync(folder)) {
		const full = path.join(folder, entry);
		if (isFolder(full) && entry !== 'work' && entry !== 'cache') {
			const inner = fs.readdirSync(full).map(file => path.join(full, file));
			found.push(...inner);
		} else {
			found.push(full);
		}
	}
	return found.filter(file => {
		const base = path.basename(file);
		return base.startsWith(name + '-') && base.endsWith('-x86_64.kpac')
			&& /^\d/.test(base.slice(name.length + 1)) && isFile(file);
	});
}

function newestPackage(folder, name) {
	const files = packageFiles(folder, name);
	const age = file => fs.statSync(file).mtimeMs;
	return files.sort((a, b) => age(b) - age(a))[0] || '';
}

module.exports = {
	describe, find, list, fromSpec, packageFile, newestPackage, cmakeCall,
	shellValue, readText, SPEC, NOT_CATEGORIES,
};
