#!/usr/bin/env node
'use strict';
// Reads Haiku's docs/user/**/*.dox and docs/api/**/*.md, and writes data/api
// for hover and the API reference. A method Kanso does not have is dropped.
// A text whose signature is not the same is kept and marked, not rewritten
// to look like ours.
//
// usage: make-api-docs.js <haiku checkout> [--os <Kanso OS checkout>]
//
// The Haiku checkout is commit 2733eb2f35bdb6d79519b8ee0dae18ffe456ce7c.
// Only a .dox file that carries the MIT notice is read.

const fs = require('fs');
const path = require('path');
const { spawnSync } = require('child_process');
const docs = require('../lib/docs');

const COMMIT = '2733eb2f35bdb6d79519b8ee0dae18ffe456ce7c';
const ROOT = path.join(__dirname, '..');
const OUT = path.join(ROOT, 'data/api/docs.json');
const PAGES = path.join(ROOT, 'docs/api');
const THIRD = path.join(ROOT, 'THIRD_PARTY.md');
const MIT = /Distributed under the terms of the MIT Licen[cs]e|\bMIT Licen[cs]e\b/i;
const INLINE = new Set(['c', 'a', 'b', 'p', 'e', 'em', 'n', 'tt', 'key', 'ref',
	'link', 'endlink', 'li']);
const PARAGRAPH = new Set(['brief', 'param', 'tparam', 'return', 'returns',
	'retval', 'note', 'warning', 'since', 'see', 'sa', 'remark', 'remarks',
	'attention', 'exception', 'deprecated', 'fn', 'class', 'struct',
	'copydetails', 'copydoc', 'copybrief']);
const PAIRS = { code: 'endcode', verbatim: 'endverbatim', htmlonly: 'endhtmlonly',
	cond: 'endcond' };
const META = new Set(['file', 'ingroup', 'class', 'struct', 'fn']);
// file and ingroup are kept as the header and the kit, and are not shown.
const SHOWN = new Set([...PARAGRAPH, ...INLINE, ...META]);
const KITS = new Set(['app', 'interface', 'storage', 'support', 'media', 'midi',
	'midi2', 'kernel', 'device', 'locale', 'game', 'net', 'translation', 'mail',
	'opengl', 'shared']);
const NOTICE = `# Third parties

## Haiku API documentation

The texts in \`data/api/docs.json\` that are marked Haiku are from Haiku's
\`docs/user\` files at commit \`${COMMIT}\`.

A file is included only when it carries this notice, which is the notice in
those files:

\`\`\`
Copyright <years> <holder>. All rights reserved.
Distributed under the terms of the MIT License.
\`\`\`

Each class keeps the copyright line of the file it came from. The files name
the MIT License and do not quote the rest of it. These are the terms:

\`\`\`
Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
\`\`\`
`;

function readText(file) {
	const buf = fs.readFileSync(file);
	if (buf.length >= 2 && buf[0] === 0xff && buf[1] === 0xfe)
		return buf.toString('utf16le');
	if (buf.includes(0))
		return '';
	return buf.toString('utf8');
}

function walk(dir, suffix, found = []) {
	if (!fs.existsSync(dir))
		return found;
	for (const name of fs.readdirSync(dir)) {
		const full = path.join(dir, name);
		if (fs.statSync(full).isDirectory())
			walk(full, suffix, found);
		else if (name.endsWith(suffix))
			found.push(full);
	}
	return found;
}

function clean(text) {
	return text.replace(/[ \t]+\n/g, '\n').replace(/[ \t]{2,}/g, ' ')
		.replace(/\n{3,}/g, '\n\n').trim();
}

function stripHtml(text) {
	return text.replace(/<br\s*\/?>/gi, '\n')
		.replace(/<\/(p|div|li|tr|h\d)>/gi, '\n')
		.replace(/<li[^>]*>/gi, '\n- ')
		.replace(/<[^>]+>/g, '')
		.replace(/&nbsp;/gi, ' ')
		.replace(/&lt;/gi, '<')
		.replace(/&gt;/gi, '>')
		.replace(/&amp;/gi, '&')
		.replace(/&quot;/gi, '"')
		.replace(/&apos;/gi, "'")
		.replace(/&#(\d+);/g, (_, number) => String.fromCharCode(Number(number)));
}

/** Inline commands become words. Anything else they meant is left out. */
function render(text) {
	const mark = '\u0000';
	let out = text.replace(/\r/g, '').replace(/\\\\/g, mark);
	out = out.replace(/\\link\s+\S+\s+([\s\S]*?)\\endlink/g, '$1');
	out = out.replace(/\\ref\s+\S+\s+"([^"]*)"/g, '$1');
	out = out.replace(/\\ref\s+(\S+)/g, '$1');
	out = out.replace(/\\(?:c|a|b|p|e|em|tt|key)\s*\{([^}]*)\}/g, '$1');
	out = out.replace(/\\(?:c|a|b|p|e|em|tt|key)\s+(\S+)/g, '$1');
	out = out.replace(/\\n\b/g, '\n');
	out = out.replace(/\\li\b\s*/g, '\n- ');
	out = stripHtml(out);
	out = out.replace(/\\[a-zA-Z]+\s*/g, '');
	out = out.replace(new RegExp(mark, 'g'), '\\');
	return clean(out);
}

function commandAt(line) {
	const match = /^\s*\\([a-zA-Z]+)(?:\[[^\]]*\])?\s*(.*)$/.exec(line);
	if (!match || INLINE.has(match[1]))
		return null;
	return { command: match[1], rest: match[2] };
}

/** One comment block, as commands and the loose paragraphs between them. */
function splitBlock(body) {
	const lines = body.split('\n').map(line => line.replace(/^\s*\*(?:\s|$)/, ''));
	const parts = [];
	let current = null;
	const push = () => {
		if (!current)
			return;
		parts.push({ command: current.command,
			text: current.lines.join('\n').trim(), omit: current.omit });
		current = null;
	};
	for (let i = 0; i < lines.length; i++) {
		const found = commandAt(lines[i]);
		if (found && PAIRS[found.command]) {
			push();
			const end = PAIRS[found.command];
			const taken = [];
			for (i += 1; i < lines.length; i++) {
				const next = commandAt(lines[i]);
				if (next && next.command === end)
					break;
				taken.push(lines[i]);
			}
			parts.push({ command: found.command, text: taken.join('\n').trim(), omit: true });
			parts.push({ command: end, text: '', omit: true });
			continue;
		}
		if (found && !PARAGRAPH.has(found.command)) {
			push();
			parts.push({ command: found.command, text: found.rest.trim(), omit: true });
			continue;
		}
		if (found) {
			push();
			current = { command: found.command, lines: [found.rest.trim()], omit: false };
			continue;
		}
		if (lines[i].trim() === '') {
			if (current && current.command !== 'body')
				push();
			continue;
		}
		if (!current || current.omit)
			current = { command: 'body', lines: [], omit: false };
		current.lines.push(lines[i].trim());
	}
	push();
	return parts;
}

function blocksOf(text) {
	const found = [];
	const pattern = /\/\*!([\s\S]*?)\*\//g;
	for (const match of text.matchAll(pattern))
		found.push(splitBlock(match[1]));
	return found;
}

function emptyItem() {
	return { brief: '', body: '', params: [], returns: [], notes: [],
		warnings: [], since: '', see: [], copy: null, fn: '', classLine: '',
		header: '', kit: '' };
}

function take(item, part) {
	const text = render(part.text);
	if (part.command === 'brief')
		item.brief = text;
	else if (part.command === 'body')
		item.body = item.body ? `${item.body}\n\n${text}` : text;
	else if (part.command === 'param' || part.command === 'tparam') {
		const bits = /^(\S+)\s*([\s\S]*)$/.exec(text);
		if (bits)
			item.params.push({ name: bits[1], text: bits[2] });
	} else if (part.command === 'return' || part.command === 'returns')
		item.returns.push(text);
	else if (part.command === 'retval') {
		const bits = /^(\S+)\s*([\s\S]*)$/.exec(text);
		if (bits)
			item.returns.push(bits[2] ? `${bits[1]}: ${bits[2]}` : bits[1]);
	} else if (part.command === 'note' || part.command === 'remark'
			|| part.command === 'remarks' || part.command === 'attention')
		item.notes.push(text);
	else if (part.command === 'deprecated')
		item.notes.push(text ? `Deprecated: ${text}` : 'Deprecated.');
	else if (part.command === 'exception')
		item.notes.push(text ? `Throws: ${text}` : '');
	else if (part.command === 'warning')
		item.warnings.push(text);
	else if (part.command === 'since')
		item.since = text;
	else if (part.command === 'see' || part.command === 'sa')
		item.see.push(text);
	else if (part.command === 'li')
		item.body = item.body ? `${item.body}\n- ${text}` : `- ${text}`;
	else if (part.command === 'fn')
		item.fn = part.text.replace(/\s+/g, ' ').trim();
	else if (part.command === 'class' || part.command === 'struct')
		item.classLine = part.text.replace(/\s+/g, ' ').trim();
	else if (part.command === 'file')
		item.header = (part.text.match(/[\w./+-]+\.h/) || [])[0] || '';
	else if (part.command === 'ingroup' && part.text.trim() !== 'libbe' && !item.kit)
		item.kit = part.text.trim().split(/\s+/)[0];
	else if (part.command === 'copydetails' || part.command === 'copydoc'
			|| part.command === 'copybrief')
		item.copy = { kind: part.command, target: part.text.replace(/\s+/g, ' ').trim() };
}

/** The commands this file uses, and the class and method texts in it. */
function readDoxygen(text) {
	const copyright = (text.match(/Copyright[^\n]*/) || [''])[0].trim();
	const used = new Set();
	for (const match of text.matchAll(/\\([a-zA-Z]+)/g))
		used.add(match[1]);
	const items = [];
	for (const parts of blocksOf(text)) {
		for (const part of parts)
			used.add(part.command);
		const item = emptyItem();
		for (const part of parts)
			take(item, part);
		if (item.fn || item.classLine || item.brief || item.body)
			items.push(item);
	}
	return { copyright, used, items };
}

function parseFn(raw) {
	const flat = raw.replace(/\s+/g, ' ').trim();
	const open = flat.indexOf('(');
	if (open < 0)
		return null;
	let depth = 0;
	let close = -1;
	for (let i = open; i < flat.length; i++) {
		if (flat[i] === '(')
			depth++;
		else if (flat[i] === ')' && --depth === 0) {
			close = i;
			break;
		}
	}
	if (close < 0)
		return null;
	const head = flat.slice(0, open).trim();
	const named = /(?:^|\s)((?:[A-Za-z_]\w*::)*~?[A-Za-z_]\w*)$/.exec(head);
	if (!named || named[1].startsWith('operator'))
		return null;
	const bits = named[1].split('::');
	let name = bits.pop();
	const destructor = name.startsWith('~');
	if (destructor)
		name = name.slice(1);
	const returned = head.slice(0, named.index).trim();
	const tail = flat.slice(close + 1).trim();
	const signature = `${returned ? `${returned} ` : ''}${destructor ? '~' : ''}${name}${
		flat.slice(open, close + 1)}${tail ? ` ${tail}` : ''}`;
	return { owner: bits.at(-1) || '', name, signature, destructor,
		emptyParams: flat.slice(open, close + 1) === '()' };
}

function summaryOf(item) {
	return clean([item.brief, item.body].filter(Boolean).join('\n\n'));
}

function fillFrom(item, source, briefOnly) {
	if (!item.brief && source.brief)
		item.brief = source.brief;
	if (briefOnly)
		return;
	if (!item.body && source.body)
		item.body = source.body;
	if (item.params.length === 0)
		item.params = source.params;
	if (item.returns.length === 0)
		item.returns = source.returns;
	if (item.notes.length === 0)
		item.notes = source.notes;
	if (item.warnings.length === 0)
		item.warnings = source.warnings;
	if (!item.since)
		item.since = source.since;
	if (item.see.length === 0)
		item.see = source.see;
}

/** \copydoc and the others name a method. An empty () is only the name. */
function resolveCopies(items) {
	const byName = new Map();
	for (const item of items) {
		if (!item.fn)
			continue;
		const key = `${item.owner}::${item.name}`;
		const list = byName.get(key) || [];
		list.push(item);
		byName.set(key, list);
	}
	const resolving = new Set();
	const visit = item => {
		if (!item.copy || item.done)
			return;
		if (resolving.has(item))
			return;
		resolving.add(item);
		const parsed = parseFn(item.copy.target.includes('(')
			? item.copy.target : `${item.copy.target}()`);
		const list = parsed ? byName.get(`${parsed.owner}::${parsed.name}`) || [] : [];
		let source = null;
		if (parsed && !parsed.emptyParams)
			source = list.find(one => docs.shape(one.signature) === docs.shape(parsed.signature));
		if (!source)
			source = list.find(one => one !== item && summaryOf(one)) || null;
		if (source) {
			visit(source);
			fillFrom(item, source, item.copy.kind === 'copybrief');
		}
		item.done = true;
		resolving.delete(item);
	};
	for (const item of items)
		visit(item);
}

// What Haiku writes where a text is still to come. It says nothing.
const PLACEHOLDER = /^\s*(undocumented|to be documented|todo)\b[^\n]*\s*$/i;

function toText(item, source, extra = {}) {
	const summary = said(summaryOf(item));
	const returns = item.returns.filter(Boolean).join('\n');
	const notes = item.notes.filter(Boolean).join('\n');
	const warnings = item.warnings.filter(Boolean).join('\n');
	if (!summary && !item.params.some(one => said(one.text)) && !returns && !notes && !warnings)
		return null;
	return {
		source, differs: false, summary,
		parameters: item.params.filter(one => one.name && said(one.text)),
		returns, notes, warnings, since: item.since,
		see: item.see.filter(Boolean).join('\n'), place: '', ...extra,
	};
}

function said(text) {
	return PLACEHOLDER.test(text || '') ? '' : text;
}

function same(left, right) {
	return docs.comparable(left) === docs.comparable(right);
}

function choose(item, members) {
	const pools = [
		members.filter(one => same(one[2], item.signature)),
		members.filter(one => docs.shape(one[2]) === docs.shape(item.signature)),
		members.filter(one => docs.paramsOnly(one[2]) === docs.paramsOnly(item.signature)),
		members.length === 1 ? members : [],
	];
	for (const pool of pools) {
		if (pool.length === 1)
			return pool[0];
	}
	return null;
}

/** Keep an exact signature when a later, different one would overwrite it. */
function put(map, key, text) {
	const previous = map[key];
	if (previous && !previous.differs && text.differs)
		return false;
	map[key] = text;
	return true;
}

/**
 * Attach texts to members of data/beapi.json. `dropped` did not match a
 * method we have. `differs` matched the name and not the signature.
 */
function matchIndex(items, index) {
	const classes = {};
	const functions = {};
	let dropped = 0;
	let differs = 0;
	let attached = 0;
	const ensure = name => {
		classes[name] = classes[name] || { summary: '', source: '', copyright: '',
			members: {} };
		return classes[name];
	};
	for (const item of items) {
		if (item.fn)
			continue;
		const parsed = item.classLine ? /^([A-Za-z_]\w*)/.exec(item.classLine) : null;
		if (!parsed || !index.classes[parsed[1]])
			continue;
		const known = ensure(parsed[1]);
		const text = said(summaryOf(item));
		if (text && !known.summary) {
			known.summary = text;
			known.source = 'Haiku';
		}
		if (item.copyright && !known.copyright)
			known.copyright = item.copyright;
	}
	for (const item of items) {
		if (!item.fn || item.destructor) {
			if (item.destructor)
				dropped++;
			continue;
		}
		if (!item.owner) {
			const known = index.functions[item.name];
			if (!known) {
				dropped++;
				continue;
			}
			const member = ['', 'm', known[1]];
			const chosen = choose(item, [member]);
			const text = chosen ? toText(item, 'Haiku', {
				differs: !same(item.signature, known[1]) }) : null;
			if (!text) {
				dropped++;
				continue;
			}
			if (!put(functions, docs.plain(known[1]), text))
				continue;
			if (text.differs)
				differs++;
			attached++;
			continue;
		}
		const known = index.classes[item.owner];
		const members = known ? known.members.filter(one => one[0] === item.name && one[1] !== 'f') : [];
		if (members.length === 0) {
			dropped++;
			continue;
		}
		const chosen = choose(item, members);
		if (!chosen) {
			dropped++;
			continue;
		}
		const exact = same(item.signature, chosen[2]);
		const text = toText(item, 'Haiku', { differs: !exact });
		if (!text) {
			dropped++;
			continue;
		}
		const bucket = ensure(item.owner);
		if (!put(bucket.members, docs.plain(chosen[2]), text))
			continue;
		if (!exact)
			differs++;
		if (item.copyright && !bucket.copyright)
			bucket.copyright = item.copyright;
		attached++;
	}
	return { classes, functions, dropped, differs, attached };
}

function signaturesOf(body) {
	return [...body.matchAll(/```cpp\n([\s\S]*?)```/g)].flatMap(block =>
		block[1].replace(/\/\/[^\n]*/g, '').split(';').map(one => one.trim()).filter(Boolean));
}

/** A page we wrote. Its text wins over Haiku for the same method. */
function readPage(text) {
	const name = /^#\s+(\S+)/.exec(text);
	const kit = /^- Kit:\s*(\S+)/m.exec(text);
	const methodsAt = text.search(/^## Methods/m);
	const intro = methodsAt < 0 ? '' : text.slice(0, methodsAt)
		.replace(/^#[^\n]*\n+/, '')
		.replace(/^- (?:Header|Kit|Commit):[^\n]*\n/gm, '')
		.trim();
	const sections = new Map();
	const parts = text.split(/^### /m).slice(1);
	for (const part of parts) {
		const line = part.indexOf('\n');
		const title = part.slice(0, line).trim();
		const body = part.slice(line + 1).split(/^## /m)[0];
		const place = [...body.matchAll(/^Source: .+$/gm)].map(one =>
			one[0].replace(/`/g, '')).join(' ');
		const prose = clean(body.replace(/```[\s\S]*?```/g, '').replace(/^Source: .+$/gm, ''));
		sections.set(title, { title, signatures: signaturesOf(body), prose, place });
	}
	return { name: name ? name[1] : '', kit: kit ? kit[1] : '',
		summary: clean(intro), sections };
}

function applyPages(matched, index, pages, options) {
	for (const page of pages) {
		const known = index.classes[page.name];
		if (!known)
			continue;
		const bucket = matched.classes[page.name] || { summary: '', source: '',
			copyright: '', members: {} };
		matched.classes[page.name] = bucket;
		// A page that only adds a method to Haiku's says so in its first lines.
		// That is no description of the class.
		if (page.summary && !(bucket.summary && /^This page adds/.test(page.summary))) {
			bucket.summary = page.summary;
			bucket.source = 'Kanso';
		}
		bucket.reviewed = options.reviewed.includes(page.name);
		const covered = new Set();
		for (const section of page.sections.values()) {
			if (section.title === 'Overrides')
				continue;
			for (const signature of section.signatures) {
				const member = known.members.find(one =>
					one[1] !== 'f' && docs.plain(one[2]) === docs.plain(signature));
				if (!member)
					continue;
				covered.add(docs.plain(member[2]));
				bucket.members[docs.plain(member[2])] = {
					source: 'Kanso', differs: false, summary: section.prose,
					parameters: [], returns: '', notes: '', warnings: '', since: '',
					see: '', place: section.place,
				};
			}
		}
		const overrides = page.sections.get('Overrides');
		if (!overrides)
			continue;
		for (const match of overrides.prose.matchAll(/^- `(\w+)`:\s*(.+)$/gm)) {
			for (const member of known.members) {
				const key = docs.plain(member[2]);
				if (member[0] !== match[1] || member[1] === 'f' || covered.has(key))
					continue;
				bucket.members[key] = {
					source: 'Kanso', differs: false, summary: match[2].trim(),
					parameters: [], returns: '', notes: '', warnings: '', since: '',
					see: '', place: overrides.place,
				};
			}
		}
	}
}

function headerKits(osDir) {
	const flat = path.join(osDir, 'src/kanso/libs/include/flat');
	const kits = {};
	if (!fs.existsSync(flat))
		return kits;
	for (const name of fs.readdirSync(flat)) {
		if (!name.endsWith('.h'))
			continue;
		const parts = fs.realpathSync(path.join(flat, name)).split(path.sep);
		let kit = 'other';
		for (let i = parts.length - 2; i >= 0; i--) {
			if (KITS.has(parts[i])) {
				kit = parts[i];
				break;
			}
		}
		kits[name] = kit;
	}
	return kits;
}

function doxFiles(checkout) {
	const root = path.join(checkout, 'docs/user');
	if (!fs.existsSync(root))
		throw new Error(`no docs/user in ${checkout}`);
	const files = walk(root, '.dox');
	const kept = [];
	for (const file of files) {
		const text = readText(file);
		if (MIT.test(text))
			kept.push({ file, text, kit: path.basename(path.dirname(file)) });
	}
	return { files: files.length, kept };
}

/** What one Haiku checkout and our pages become. */
function build(options) {
	const index = typeof options.index === 'string'
		? JSON.parse(fs.readFileSync(options.index, 'utf8')) : options.index;
	const { files, kept } = doxFiles(options.checkout);
	const omitted = new Set();
	const items = [];
	for (const one of kept) {
		const read = readDoxygen(one.text);
		for (const command of read.used) {
			if (!SHOWN.has(command) && command !== 'body')
				omitted.add(command);
		}
		let current = '';
		for (const item of read.items) {
			item.copyright = read.copyright;
			if (!item.kit)
				item.kit = one.kit;
			if (item.classLine) {
				const parsed = /^([A-Za-z_]\w*)/.exec(item.classLine);
				current = parsed ? parsed[1] : current;
				if (!item.header) {
					const header = item.classLine.match(/[\w./+-]+\.h/);
					item.header = header ? header[0] : '';
				}
			}
			if (item.fn) {
				const parsed = parseFn(item.fn);
				if (!parsed) {
					item.fn = '';
					continue;
				}
				item.owner = parsed.owner || current;
				item.name = parsed.name;
				item.signature = parsed.signature;
				item.destructor = parsed.destructor;
			}
			items.push(item);
		}
	}
	resolveCopies(items);
	const matched = matchIndex(items, index);
	const pages = walk(options.pages || PAGES, '.md')
		.filter(file => path.basename(file) !== 'README.md')
		.map(file => readPage(readText(file)));
	applyPages(matched, index, pages, { reviewed: options.reviewed || [] });
	const kits = options.os ? headerKits(options.os) : {};
	for (const item of items) {
		const header = item.header ? path.basename(item.header) : '';
		if (!header || !KITS.has(item.kit))
			continue;
		if (!kits[header] || kits[header] === 'other')
			kits[header] = item.kit;
	}
	const byName = { 'MediaKit.h': 'media', 'KernelKit.h': 'kernel',
		'OpenGLKit.h': 'opengl', 'SupportKit.h': 'support',
		'InterfaceKit.h': 'interface', 'ApplicationKit.h': 'app',
		'StorageKit.h': 'storage', 'GameKit.h': 'game', 'MailKit.h': 'mail',
		'TranslationKit.h': 'translation', 'NetworkKit.h': 'net',
		'DeviceKit.h': 'device', 'LocaleKit.h': 'locale', 'MidiKit.h': 'midi' };
	for (const [header, kit] of Object.entries(byName)) {
		if (kits[header] === 'other')
			kits[header] = kit;
	}
	for (const [name, known] of Object.entries(index.classes)) {
		if (!kits[known.header])
			kits[known.header] = 'other';
		if (matched.classes[name] && !matched.classes[name].summary
				&& Object.keys(matched.classes[name].members).length === 0)
			delete matched.classes[name];
	}
	return {
		commit: COMMIT,
		files, mit: kept.length,
		omitted: [...omitted].sort(),
		attached: matched.attached,
		dropped: matched.dropped,
		differs: matched.differs,
		kits, classes: matched.classes, functions: matched.functions,
		differences: callerDifferences(options.differences || {}),
	};
}

function readJson(file) {
	return JSON.parse(fs.readFileSync(file, 'utf8'));
}

/** What the caller reads of each note. Where it was found stays in docs/api. */
function callerDifferences(catalog) {
	return Object.fromEntries(Object.entries(catalog).map(([name, notes]) =>
		[name, notes.map(({ kind, text }) => ({ kind, text }))]));
}

function checkCommit(checkout) {
	const dot = path.join(checkout, '.git');
	if (!fs.existsSync(dot))
		return '';
	const done = spawnSync('git', ['-C', checkout, 'rev-parse', 'HEAD'],
		{ encoding: 'utf8' });
	if (done.status !== 0)
		return '';
	return done.stdout.trim();
}

function run(argv) {
	const args = [...argv];
	const osAt = args.indexOf('--os');
	const osDir = osAt < 0 ? '' : args.splice(osAt, 2)[1];
	const outAt = args.indexOf('--out');
	const out = outAt < 0 ? OUT : args.splice(outAt, 2)[1];
	const [checkout] = args;
	if (!checkout || args.length !== 1 || (osAt >= 0 && !osDir)) {
		console.error('usage: make-api-docs.js <haiku checkout> [--os <Kanso OS checkout>] [--out file]');
		return 2;
	}
	if (!fs.existsSync(checkout)) {
		console.error(`not found: ${checkout}`);
		return 2;
	}
	const commit = checkCommit(checkout);
	if (commit && commit !== COMMIT) {
		console.error(`wanted ${COMMIT}, this checkout is ${commit}`);
		return 2;
	}
	let data;
	try {
		data = build({ checkout, os: osDir,
			reviewed: walk(path.join(PAGES, 'reviewed'), '.json').flatMap(readJson),
			differences: readJson(path.join(PAGES, 'differences.json')),
			index: path.join(ROOT, 'data/beapi.json') });
	} catch (error) {
		console.error(error.message);
		return 2;
	}
	fs.mkdirSync(path.dirname(out), { recursive: true });
	fs.writeFileSync(out, `${JSON.stringify(data)}\n`);
	docs.forget(out);
	if (out === OUT)
		fs.writeFileSync(THIRD, NOTICE);
	console.log(`${data.files} dox files, ${data.mit} with the MIT notice`);
	console.log(`${data.attached} texts attached, ${data.dropped} dropped, ${
		data.differs} whose signature differs`);
	console.log(`left out: ${data.omitted.map(name => `\\${name}`).join(' ') || '(none)'}`);
	console.log(`wrote ${out} (${fs.statSync(out).size} bytes)`);
	return 0;
}

if (require.main === module)
	process.exitCode = run(process.argv.slice(2));

module.exports = { run, build, readDoxygen, parseFn, NOTICE };
