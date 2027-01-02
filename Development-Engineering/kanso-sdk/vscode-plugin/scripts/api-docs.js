#!/usr/bin/env node
'use strict';
// Checks the API pages in docs/api against the Kanso headers and source.
//
// usage: api-docs.js status
//        api-docs.js left <lane>
//        api-docs.js check [--os <Kanso OS checkout>] [<Class>...]
//
// status counts, for each lane of docs/api/queue.json, the classes with a page.
// check fails on a page that leaves out a method, has one that does not exist,
// or has a wrong signature. With --os it also looks each Source: line up in
// that checkout, at the commit the page names. docs/api/README.md has the form.
// Exit code: 0 good, 1 a problem was found, 2 it could not run.

const fs = require('fs');
const path = require('path');
const { spawnSync } = require('child_process');

const ROOT = path.join(__dirname, '..');
const PAGES = path.join(ROOT, 'docs/api');
const NEAR = 3; // lines a name may be away from the line given
const MIN_WORDS = 5;
const GUESS = /\b(TODO|TBD|FIXME|presumably|probably|apparently|seems to|appears to|most likely)\b/i;
const SOURCE = /^Source: (.+)$/gm;
const PLACE = /`([\w./+-]+):(\d+)`/g;

function readJson(file) {
	return JSON.parse(fs.readFileSync(file, 'utf8'));
}

/** docs/api/<kit>/<Class>.md -> { name, file } */
function pages() {
	return fs.readdirSync(PAGES, { recursive: true })
		.filter(name => /^\w+[\\/]\w+\.md$/.test(name))
		.map(name => ({ name: path.basename(name, '.md'), file: path.join(PAGES, name) }));
}

/** One form for a signature of a page and one of the index. */
function plain(signature) {
	return signature.replace(/\s*=\s*(?:…|[^,()]*(?:\([^()]*\))?[^,()]*)(?=[,)])/g, '')
		.replace(/\b(virtual|static|explicit|inline|override|final)\b/g, '')
		.replace(/\s+/g, ' ').replace(/\s*([*&(),])\s*/g, '$1').replace(/;/g, '').trim();
}

/** `### Name` -> its text. */
function sections(text) {
	const found = new Map();
	const parts = text.split(/^### /m).slice(1);
	for (const part of parts) {
		const end = part.search(/^## /m);
		const body = end < 0 ? part : part.slice(0, end);
		const line = body.indexOf('\n');
		found.set(body.slice(0, line).trim(), body.slice(line + 1));
	}
	return found;
}

function signaturesOf(body) {
	return [...body.matchAll(/```cpp\n([\s\S]*?)```/g)].flatMap(block =>
		block[1].replace(/\/\/[^\n]*/g, '').split(';').map(plain).filter(Boolean));
}

function prose(body) {
	return body.replace(/```[\s\S]*?```/g, '').replace(SOURCE, '').trim();
}

class PageCheck {
	constructor(page, index, wanted, osCheckout) {
		this.page = page;
		this.text = fs.readFileSync(page.file, 'utf8');
		this.known = index.classes[page.name];
		this.wanted = wanted;
		this.os = osCheckout;
		this.problems = [];
	}

	say(message) {
		this.problems.push(message);
	}

	run() {
		if (!this.known) {
			this.say(`the headers have no class ${this.page.name}`);
			return this.problems;
		}
		this.head();
		this.members();
		this.words();
		if (this.os)
			this.sources();
		return this.problems;
	}

	head() {
		if (!this.text.startsWith(`# ${this.page.name}\n`))
			this.say(`the first line is not "# ${this.page.name}"`);
		if (!this.text.includes(`- Header: \`<${this.known.header}>\`\n`))
			this.say(`there is no line "- Header: \`<${this.known.header}>\`"`);
		const commit = /^- Commit: ([0-9a-f]{40})$/m.exec(this.text);
		this.commit = commit ? commit[1] : '';
		if (!commit)
			this.say('there is no line "- Commit:" with the 40 digits of the Kanso OS commit');
	}

	/** Every method once, as the header has it, and nothing else. */
	members() {
		const found = sections(this.text);
		const overrides = new Set([...(found.get('Overrides') || '')
			.matchAll(/^- `(\w+)`: \S/gm)].map(match => match[1]));
		const bySection = new Map();
		for (const [name, kind, text] of this.known.members) {
			if (kind === 'f')
				continue;
			const title = kind === 'c' ? 'Constructor' : name;
			bySection.set(title, [...(bySection.get(title) || []), plain(text)]);
		}
		for (const [title, expected] of bySection) {
			if (this.wanted !== 'all' && !this.wanted.includes(title))
				continue;
			if (found.has(title))
				this.compare(title, expected, signaturesOf(found.get(title)));
			else if (!overrides.has(title))
				this.say(`${title} is missing`);
		}
		for (const title of [...found.keys(), ...overrides]) {
			if (!bySection.has(title) && !['Overrides', 'Destructor'].includes(title))
				this.say(`${title} is not a public or protected method of ${this.page.name}`);
		}
	}

	compare(title, expected, given) {
		for (const one of expected.filter(text => !given.includes(text)))
			this.say(`${title}: the signature "${one}" is not there`);
		for (const one of given.filter(text => !expected.includes(text)))
			this.say(`${title}: the headers do not have "${one}"`);
	}

	words() {
		for (const [title, body] of sections(this.text)) {
			const text = prose(body);
			if (text.split(/\s+/).length < MIN_WORDS)
				this.say(`${title}: it does not say what it does`);
			if (!body.match(SOURCE))
				this.say(`${title}: there is no Source: line`);
		}
		const guess = GUESS.exec(prose(this.text));
		if (guess)
			this.say(`"${guess[0]}": read the source, or write an "Unknown:" line`);
	}

	sources() {
		for (const [title, body] of sections(this.text)) {
			for (const line of body.matchAll(SOURCE)) {
				const places = [...line[1].matchAll(PLACE)];
				if (places.length === 0)
					this.say(`${title}: Source: names no \`file:line\``);
				for (const [, file, number] of places)
					this.place(title, file, Number(number));
			}
		}
	}

	place(title, file, number) {
		const done = spawnSync('git', ['-C', this.os, 'show', `${this.commit}:${file}`],
			{ encoding: 'utf8', maxBuffer: 1 << 26 });
		if (done.status !== 0) {
			this.say(`${title}: ${file} is not in commit ${this.commit.slice(0, 10)}`);
			return;
		}
		const near = done.stdout.split('\n')
			.slice(Math.max(0, number - 1 - NEAR), number + NEAR).join('\n');
		const names = title === 'Overrides' ? [] : [title === 'Constructor'
			|| title === 'Destructor' ? this.page.name : title];
		if (names.some(name => !new RegExp(`\\b${name}\\b`).test(near)))
			this.say(`${title}: ${file}:${number} is not where it is defined`);
	}
}

/** What the queue asks of a class: 'all', or the names of some methods. */
function wantedOf(queue, name) {
	for (const lane of Object.values(queue)) {
		if (Object.hasOwn(lane, name))
			return lane[name];
	}
	return 'all';
}

function check(names, osCheckout) {
	const index = readJson(path.join(ROOT, 'data/beapi.json'));
	const queue = readJson(path.join(PAGES, 'queue.json'));
	const all = pages();
	const chosen = names.length > 0 ? all.filter(one => names.includes(one.name)) : all;
	const missing = names.filter(name => !all.some(one => one.name === name));
	let count = missing.length;
	for (const name of missing)
		console.log(`FAIL ${name}: there is no page`);
	for (const page of chosen) {
		const problems = new PageCheck(
			page, index, wantedOf(queue, page.name), osCheckout).run();
		count += problems.length;
		for (const problem of problems)
			console.log(`FAIL ${page.name}: ${problem}`);
		if (problems.length === 0)
			console.log(`PASS ${page.name}`);
	}
	console.log(`${chosen.length} pages, ${count} problems`);
	return count === 0 ? 0 : 1;
}

function status() {
	const queue = readJson(path.join(PAGES, 'queue.json'));
	const done = new Set(pages().map(page => page.name));
	for (const [lane, classes] of Object.entries(queue)) {
		const names = Object.keys(classes);
		const left = names.filter(name => !done.has(name));
		console.log(`${lane}: ${names.length - left.length} of ${names.length}`
			+ (left.length > 0 ? `. Left: ${left.join(' ')}` : ''));
	}
	return 0;
}

/** Methods of a lane of docs/api/queue2.json that no page has yet. */
function left(lane) {
	const queue = readJson(path.join(PAGES, 'queue2.json'));
	if (!Object.hasOwn(queue, lane)) {
		console.error(`no lane ${lane}. There is ${Object.keys(queue).join(', ')}`);
		return 2;
	}
	const files = new Map(pages().map(page => [page.name, page.file]));
	let count = 0;
	for (const [name, methods] of Object.entries(queue[lane])) {
		const have = files.has(name)
			? sections(fs.readFileSync(files.get(name), 'utf8')) : new Map();
		const missing = methods.filter(method => !have.has(method));
		count += missing.length;
		if (missing.length > 0)
			console.log(`${name}: ${missing.join(' ')}`);
	}
	console.log(`${lane}: ${count} methods left`);
	return count === 0 ? 0 : 1;
}

function main(argv) {
	const [command, ...rest] = argv;
	const at = rest.indexOf('--os');
	const osCheckout = at < 0 ? '' : rest.splice(at, 2)[1];
	if (command === 'status')
		return status();
	if (command === 'left' && rest.length === 1)
		return left(rest[0]);
	if (command === 'check' && (at < 0 || osCheckout))
		return check(rest, osCheckout);
	console.error('usage: api-docs.js status | left <lane> | check [--os <Kanso OS checkout>] [<Class>...]');
	return 2;
}

if (require.main === module)
	process.exitCode = main(process.argv.slice(2));

module.exports = { plain, PageCheck };
