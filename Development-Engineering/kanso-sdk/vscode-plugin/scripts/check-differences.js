#!/usr/bin/env node
'use strict';
// Checks docs/api/differences.json against data/beapi.json.
//
// usage: check-differences.js [--os <Kanso OS checkout>] [file]
//
// A name must be a class, Class::method, function, or constant in the index.
// Each note needs kind, text, source, code, and commit. With --os, source and
// code must be file:line pairs that exist in that checkout.
// Exit code: 0 good, 1 a problem was found, 2 it could not run.

const fs = require('fs');
const path = require('path');

const ROOT = path.join(__dirname, '..');
const CATALOG = path.join(ROOT, 'docs/api/differences.json');
const INDEX = path.join(ROOT, 'data/beapi.json');
const KINDS = new Set(['different', 'missing', 'added']);
const FIELDS = ['kind', 'text', 'source', 'code', 'commit'];

function readJson(file) {
	return JSON.parse(fs.readFileSync(file, 'utf8'));
}

/** Names a note may be attached to. */
function knownNames(index) {
	const names = new Set(Object.keys(index.functions));
	for (const name of Object.keys(index.constants))
		names.add(name);
	for (const [cls, info] of Object.entries(index.classes)) {
		names.add(cls);
		for (const member of info.members) {
			if (member[1] !== 'f')
				names.add(`${cls}::${member[0]}`);
		}
	}
	return names;
}

/** How many lines the file has. A trailing newline does not add one. */
function lineCount(text) {
	if (text.length === 0)
		return 0;
	const parts = text.split('\n');
	return text.endsWith('\n') ? parts.length - 1 : parts.length;
}

/** '' when file:line is inside the checkout, otherwise the reason. */
function lineProblem(root, place) {
	const match = /^([^:\s]+):(\d+)$/.exec(place);
	if (!match)
		return 'is not a file:line';
	const file = match[1];
	const number = Number(match[2]);
	if (file.startsWith('/') || file.split('/').includes('..'))
		return 'leaves the checkout';
	const full = path.join(root, file);
	const relative = path.relative(root, full);
	if (relative.startsWith('..') || path.isAbsolute(relative))
		return 'leaves the checkout';
	let text;
	try {
		text = fs.readFileSync(full, 'utf8');
	} catch (error) {
		return error.code === 'ENOENT' ? 'file is missing' : error.message;
	}
	if (number < 1 || number > lineCount(text))
		return `line ${number} does not exist`;
	return '';
}

/** Problems in one catalog. osDir empty skips the line check. */
function checkCatalog(catalog, index, osDir) {
	const problems = [];
	if (catalog === null || typeof catalog !== 'object' || Array.isArray(catalog)) {
		problems.push('the catalog is not an object');
		return problems;
	}
	const known = knownNames(index);
	for (const [name, notes] of Object.entries(catalog)) {
		if (!known.has(name))
			problems.push(`${name}: not in data/beapi.json`);
		if (!Array.isArray(notes)) {
			problems.push(`${name}: notes are not a list`);
			continue;
		}
		notes.forEach((note, at) => {
			const where = `${name}[${at}]`;
			if (note === null || typeof note !== 'object' || Array.isArray(note)) {
				problems.push(`${where}: not an object`);
				return;
			}
			for (const field of FIELDS) {
				if (typeof note[field] !== 'string' || note[field] === '')
					problems.push(`${where}: missing field ${field}`);
			}
			if (typeof note.kind === 'string' && note.kind !== '' && !KINDS.has(note.kind))
				problems.push(`${where}: kind is not different, missing, or added`);
			if (typeof note.commit === 'string' && note.commit !== ''
					&& !/^[0-9a-f]{40}$/.test(note.commit))
				problems.push(`${where}: commit is not 40 hex digits`);
			if (!osDir)
				return;
			for (const field of ['source', 'code']) {
				if (typeof note[field] !== 'string' || note[field] === '')
					continue;
				const why = lineProblem(osDir, note[field]);
				if (why)
					problems.push(`${where}: ${field} ${why}`);
			}
		});
	}
	return problems;
}

function main(argv) {
	const args = argv.slice();
	const at = args.indexOf('--os');
	let osDir = '';
	if (at >= 0) {
		osDir = args.splice(at, 2)[1];
		if (!osDir) {
			console.error('usage: check-differences.js [--os <Kanso OS checkout>] [file]');
			return 2;
		}
		if (!fs.existsSync(osDir)) {
			console.error(`no checkout at ${osDir}`);
			return 2;
		}
	}
	const file = args[0] || CATALOG;
	let catalog;
	let index;
	try {
		catalog = readJson(file);
		index = readJson(INDEX);
	} catch (error) {
		console.error(error.message);
		return 2;
	}
	const problems = checkCatalog(catalog, index, osDir);
	for (const problem of problems)
		console.log(`FAIL ${problem}`);
	console.log(`${Object.keys(catalog || {}).length} names, ${problems.length} problems`);
	return problems.length === 0 ? 0 : 1;
}

if (require.main === module)
	process.exitCode = main(process.argv.slice(2));

module.exports = { checkCatalog, knownNames, lineCount };
