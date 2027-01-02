'use strict';
// Completion and hover for the BeAPI, from data/beapi.json. It knows the
// headers exactly and the program roughly: a variable's type is found by
// looking for its declaration in the text above. clangd does more, where
// there is one. Open VSX and Kanso may have neither it nor Microsoft's C++.

const fs = require('fs');
const path = require('path');

const WORD = '[A-Za-z_][A-Za-z0-9_]*';
// Words that stand before a name without being its type.
const NOT_TYPES = new Set(['return', 'new', 'delete', 'else', 'case', 'goto',
	'const', 'static', 'using', 'typename', 'public', 'private', 'protected']);

function load(file = path.join(__dirname, '../data/beapi.json')) {
	return JSON.parse(fs.readFileSync(file, 'utf8'));
}

/** `BLayoutBuilder::Group<>` and `BMessage*` are both looked up by a name. */
function plainName(type) {
	return type.replace(/<.*$/, '').replace(/^.*::/, '').trim();
}

/** The program's own classes: name -> names of its bases. */
function localClasses(texts) {
	const found = new Map();
	const pattern = new RegExp(
		`\\b(?:class|struct)\\s+(${WORD})\\s*(?:final\\s*)?:\\s*([^{;]+)\\{`, 'g');
	for (const text of texts) {
		for (const match of text.matchAll(pattern)) {
			const bases = match[2].split(',').map(part => plainName(
				part.replace(/\b(public|protected|private|virtual)\b/g, '')));
			found.set(match[1], bases);
		}
	}
	return found;
}

/** A class and everything it inherits from, nearest first, without repeats. */
function ancestry(index, name, local = new Map()) {
	const order = [];
	const queue = [name];
	while (queue.length > 0) {
		const next = queue.shift();
		if (order.includes(next))
			continue;
		order.push(next);
		const known = index.classes[next];
		const bases = known ? known.bases : (local.get(next) || []);
		queue.push(...bases.map(plainName));
	}
	return order.filter(one => index.classes[one]);
}

/**
 * Members a class has, its own first. A method a nearer class declares hides
 * the same one further up. `inside` adds the protected ones.
 */
function membersOf(index, name, local, inside) {
	const byName = new Map();
	for (const owner of ancestry(index, name, local)) {
		for (const [member, kind, text, access] of index.classes[owner].members) {
			if (kind === 'c' || (access === 'r' && !inside))
				continue;
			const known = byName.get(member);
			if (!known)
				byName.set(member, { name: member, kind, owner, signatures: [text] });
			else if (known.owner === owner)
				known.signatures.push(text);
		}
	}
	return [...byName.values()];
}

/** The type `name` was last declared with in `text`, or ''. */
function typeOf(name, text) {
	const made = new RegExp(`\\bauto\\s*\\*?\\s*${name}\\s*=\\s*new\\s+(${WORD})`, 'g');
	const declared = new RegExp(
		`\\b(${WORD}(?:::${WORD})*)(?:<[^;(){}]*>)?\\s*[*&]*\\s+[*&]*${name}\\s*(?=[;=,()\\[{])`, 'g');
	let type = '';
	for (const match of text.matchAll(declared)) {
		const found = plainName(match[1]);
		if (!NOT_TYPES.has(found) && found !== 'auto')
			type = found;
	}
	for (const match of text.matchAll(made))
		type = match[1];
	return type;
}

/** The class whose method the end of `text` is in, or ''. */
function enclosingClass(text) {
	const defined = [...text.matchAll(
		new RegExp(`^[^\\s#/][^;{}=]*?\\b(${WORD})::~?${WORD}\\s*\\(|^(${WORD})::~?${WORD}\\s*\\(`, 'gm'))].at(-1);
	const inline = [...text.matchAll(
		new RegExp(`^(?:class|struct)\\s+(${WORD})[^;{]*\\{`, 'gm'))].at(-1);
	if (inline && (!defined || inline.index > defined.index)
			&& !/^\};/m.test(text.slice(inline.index)))
		return inline[1];
	return defined ? defined[1] || defined[2] : '';
}

/**
 * What can come at the end of `before`. `others` are the texts of the
 * program's other files, for classes and fields declared in a header.
 * Returns { kind: headers | members | words | none, ... }.
 */
function complete(index, before, others = []) {
	const line = before.slice(before.lastIndexOf('\n') + 1);
	if (/^\s*#\s*include\s*<[\w./]*$/.test(line))
		return { kind: 'headers', headers: index.headers };
	const texts = [before, ...others];
	const local = localClasses(texts);
	const access = new RegExp(`(${WORD})\\s*(\\.|->|::)\\s*(${WORD})?$`).exec(line);
	if (access) {
		const type = access[2] === '::' ? access[1]
			: receiverType(access[1], texts, before);
		const inside = access[1] === 'this' || access[2] === '::';
		return { kind: 'members', type,
			members: type ? membersOf(index, type, local, inside) : [] };
	}
	const typed = new RegExp(`(${WORD})$`).exec(line);
	if (!typed || typed[1].length < 2)
		return { kind: 'none' };
	const owner = enclosingClass(before);
	return { kind: 'words', prefix: typed[1],
		members: owner ? membersOf(index, owner, local, true) : [] };
}

function receiverType(name, texts, before) {
	if (name === 'this')
		return enclosingClass(before);
	if (name === 'be_app')
		return 'BApplication';
	for (const text of texts) {
		const type = typeOf(name, text);
		if (type)
			return type;
	}
	return '';
}

/** Where a name comes from: [{ header, owner, signature }]. */
function lookUp(index, name) {
	const found = [];
	const known = Object.hasOwn(index.classes, name) ? index.classes[name] : null;
	if (known) {
		const bases = known.bases.length > 0 ? ` : public ${known.bases.join(', public ')}` : '';
		found.push({ header: known.header, owner: '', signature: `class ${name}${bases}` });
		for (const [member, kind, text] of known.members) {
			if (kind === 'c' && member === name)
				found.push({ header: known.header, owner: name, signature: text });
		}
	}
	if (Object.hasOwn(index.functions, name)) {
		const [header, signature] = index.functions[name];
		found.push({ header, owner: '', signature });
	}
	if (Object.hasOwn(index.constants, name))
		found.push({ header: index.constants[name], owner: '', signature: name });
	return found;
}

/** Members of that name, of the class given or of every class. */
function lookUpMember(index, name, type, local = new Map()) {
	const classes = type ? ancestry(index, type, local) : Object.keys(index.classes);
	const found = [];
	for (const owner of classes) {
		const known = index.classes[owner];
		const same = known.members.filter(([member, kind]) =>
			member === name && kind !== 'c');
		for (const [, , signature] of same)
			found.push({ header: known.header, owner, signature });
		if (type && same.length > 0)
			break;
	}
	return found;
}

module.exports = {
	load, complete, lookUp, lookUpMember, membersOf, localClasses, typeOf,
	enclosingClass, receiverType, ancestry, plainName,
};
