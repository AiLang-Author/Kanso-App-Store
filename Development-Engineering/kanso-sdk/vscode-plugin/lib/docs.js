'use strict';
// API texts for hover and the reference page. The file is read the first
// time something asks, not when the extension starts.

const fs = require('fs');
const path = require('path');
const beapi = require('./beapi');

const DATA = path.join(__dirname, '../data/api/docs.json');
const TYPE_WORD = new Set(['const', 'volatile', 'unsigned', 'signed', 'long',
	'short', 'int', 'char', 'void', 'bool', 'float', 'double', 'wchar_t',
	'char8_t', 'char16_t', 'char32_t']);
const KIT_ORDER = ['app', 'interface', 'storage', 'support', 'media', 'midi',
	'midi2', 'kernel', 'device', 'locale', 'game', 'net', 'translation', 'mail',
	'opengl', 'shared', 'other'];

const cache = new Map();

/** One form for a signature here and in the page checker. */
function plain(signature) {
	return signature.replace(/\s*=\s*(?:…|[^,()]*(?:\([^()]*\))?[^,()]*)(?=[,)])/g, '')
		.replace(/\b(virtual|static|explicit|inline|override|final)\b/g, '')
		.replace(/\s+/g, ' ').replace(/\s*([*&(),])\s*/g, '$1').replace(/;/g, '').trim();
}

/** plain(), with a class qualifier taken off a type or a name. */
function comparable(signature) {
	return plain(signature).replace(/(?:[A-Za-z_]\w*::)+/g, '');
}

function splitArgs(inner) {
	const parts = [];
	let depth = 0;
	let start = 0;
	for (let i = 0; i < inner.length; i++) {
		const ch = inner[i];
		if (ch === '(' || ch === '<')
			depth++;
		else if (ch === ')' || ch === '>')
			depth = Math.max(0, depth - 1);
		else if (ch === ',' && depth === 0) {
			parts.push(inner.slice(start, i));
			start = i + 1;
		}
	}
	if (inner.trim())
		parts.push(inner.slice(start));
	return parts.map(one => one.trim()).filter(Boolean);
}

/** The parameter name is the last word, when it is not part of the type. */
function stripParam(param) {
	if (param.includes('(*'))
		return param.replace(/\(\*\w*\)/, '(*)');
	const glued = /^(.*[*&])([A-Za-z_]\w*)$/.exec(param);
	if (glued && !TYPE_WORD.has(glued[2]))
		return glued[1];
	const spaced = /^(.*\s)([A-Za-z_]\w*)$/.exec(param);
	if (spaced && !TYPE_WORD.has(spaced[2]))
		return spaced[1].trim();
	return param;
}

/**
 * Return type, parameter types and const, without parameter names or a
 * class qualifier. Two overloads of one method compare equal here.
 */
function shape(signature) {
	const text = plain(signature).replace(/(?:[A-Za-z_]\w*::)+/g, '');
	const open = text.indexOf('(');
	if (open < 0)
		return text;
	const close = text.lastIndexOf(')');
	const params = splitArgs(text.slice(open + 1, close)).map(stripParam);
	const tail = text.slice(close + 1).trim();
	return `${text.slice(0, open)}(${params.join(',')})${tail ? ` ${tail}` : ''}`;
}

/** Parameter types only, so a renamed parameter still finds the method. */
function paramsOnly(signature) {
	const text = shape(signature);
	const open = text.indexOf('(');
	const close = text.lastIndexOf(')');
	return open < 0 ? text : text.slice(open, close + 1);
}

function emptyData() {
	return { commit: '', omitted: [], kits: {}, classes: {}, functions: {} };
}

function load(file = DATA) {
	if (!cache.has(file)) {
		try {
			cache.set(file, JSON.parse(fs.readFileSync(file, 'utf8')));
		} catch {
			cache.set(file, emptyData());
		}
	}
	return cache.get(file);
}

/** Drop a cached file, for tests that write a new one. */
function forget(file = DATA) {
	cache.delete(file);
}

function classText(data, name) {
	const doc = data.classes[name];
	if (!doc || !doc.summary)
		return null;
	return { source: doc.source || '', summary: doc.summary, parameters: [],
		returns: '', notes: '', warnings: '', since: '', see: '', place: '',
		differs: false };
}

/** The text for one signature the index already has, or null. */
function lookup(owner, signature, file = DATA) {
	const data = load(file);
	const named = /^class\s+([A-Za-z_]\w*)/.exec(signature || '');
	if (!owner && named)
		return classText(data, named[1]);
	const key = plain(signature || '');
	if (!owner)
		return data.functions[key] || null;
	const known = data.classes[owner];
	return known && known.members ? known.members[key] || null : null;
}

/** What Kanso does differently for one name: [{ kind, text }]. */
function differences(owner, name, file = DATA) {
	const known = load(file).differences || {};
	const key = owner ? `${owner}::${name}` : name;
	return Object.hasOwn(known, key) ? known[key] : [];
}

/** True for a page of ours that nobody has checked against the source. */
function unreviewed(owner, text, file = DATA) {
	return Boolean(text) && text.source === 'Kanso'
		&& load(file).classes[owner]?.reviewed !== true;
}

function kitRank(name) {
	const at = KIT_ORDER.indexOf(name);
	return at < 0 ? KIT_ORDER.length : at;
}

function baseName(type) {
	return type.replace(/^class\s+/, '').replace(/<.*$/, '')
		.split('::').pop().trim();
}

function methodNames(known) {
	const names = [];
	const seen = new Set();
	for (const [name, kind] of known.members) {
		if (kind === 'f' || seen.has(name))
			continue;
		seen.add(name);
		names.push(name);
	}
	return names;
}

/** Classes by kit, with enough text to search offline. */
function catalog(file = DATA) {
	const index = beapi.load();
	const data = load(file);
	const classes = Object.entries(index.classes).map(([name, known]) => {
		const doc = data.classes[name] || {};
		return {
			name,
			kit: data.kits[known.header] || 'other',
			header: known.header,
			bases: known.bases.map(baseName).filter(Boolean),
			methods: methodNames(known),
			text: doc.summary || '',
		};
	}).sort((a, b) => a.name.localeCompare(b.name));
	const kits = [...new Set(classes.map(one => one.kit))]
		.sort((a, b) => kitRank(a) - kitRank(b) || a.localeCompare(b));
	return { kind: 'index', kits, classes,
		notice: data.commit ? `Haiku ${data.commit.slice(0, 12)}` : '' };
}

/** One class: its own members, what it inherits, and the texts. */
function classPage(name, file = DATA) {
	const index = beapi.load();
	const known = index.classes[name];
	if (!known)
		return null;
	const data = load(file);
	const doc = data.classes[name] || {};
	const members = known.members.map(([member, kind, signature, access]) => {
		const text = kind === 'f' ? null : lookup(name, signature, file);
		return {
			name: member,
			kind: kind === 'c' ? 'constructor' : kind === 'f' ? 'field' : 'method',
			signature,
			access: access === 'r' ? 'protected' : 'public',
			source: text ? text.source : '',
			differs: Boolean(text && text.differs),
			unreviewed: unreviewed(name, text, file),
			differences: differences(name, member, file).map(one => one.text),
			summary: text ? text.summary : '',
			parameters: text && text.parameters ? text.parameters : [],
			returns: text ? text.returns : '',
			notes: text ? text.notes : '',
			warnings: text ? text.warnings : '',
			since: text ? text.since : '',
			see: text ? text.see : '',
			place: text ? text.place : '',
		};
	});
	return {
		kind: 'class',
		name,
		header: known.header,
		kit: data.kits[known.header] || 'other',
		bases: known.bases.map(baseName).filter(Boolean),
		source: doc.source || '',
		summary: doc.summary || '',
		copyright: doc.copyright || '',
		members,
	};
}

/** Names, method names and the class summary. Every word has to match. */
function search(query, file = DATA) {
	const words = query.toLowerCase().split(/\s+/).filter(Boolean);
	if (words.length === 0)
		return [];
	return catalog(file).classes.filter(one => {
		const hay = `${one.name} ${one.header} ${one.methods.join(' ')} ${one.text}`.toLowerCase();
		return words.every(word => hay.includes(word));
	}).slice(0, 80);
}

module.exports = {
	plain, comparable, shape, paramsOnly, load, forget, lookup, differences, unreviewed, catalog,
	classPage, search,
};
