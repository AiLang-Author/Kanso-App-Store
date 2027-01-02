'use strict';
// Completion and hover in C++ files, from lib/beapi.js.

const path = require('path');
const fs = require('fs');
const vscode = require('vscode');
const beapi = require('../lib/beapi');
const apps = require('../lib/app');
const docs = require('./docs');
const library = require('../lib/docs');

const OTHERS = ['llvm-vs-code-extensions.vscode-clangd', 'ms-vscode.cpptools'];
const REFERENCE = 'https://www.haiku-os.org/docs/api/class';
const LANGUAGES = [{ language: 'cpp' }, { language: 'c' }];
const MAX_NEIGHBOUR = 512 * 1024;
const KIND = vscode.CompletionItemKind;

let index = null;

function theIndex() {
	index = index || beapi.load();
	return index;
}

/** True when clangd or Microsoft C/C++ is providing completion. */
function othersActive() {
	return OTHERS.some(id => vscode.extensions.getExtension(id)?.isActive);
}

/** A Kanso application, or a file that includes a Kanso header. */
function inScope(document) {
	return apps.find(document.uri.fsPath) !== null
		|| usesKit(document.getText());
}

/** kanso.beapi decides. auto steps aside while clangd or C/C++ is active. */
function completionWanted(document) {
	const mode = vscode.workspace.getConfiguration('kanso').get('beapi');
	if (mode === 'off')
		return false;
	if (mode === 'on')
		return true;
	if (othersActive())
		return false;
	return inScope(document);
}

/** Hover stays while clangd is active, so the text added in code() still shows. */
function hoverWanted(document) {
	const mode = vscode.workspace.getConfiguration('kanso').get('beapi');
	if (mode === 'off')
		return false;
	if (mode === 'on')
		return true;
	return inScope(document);
}

function usesKit(text) {
	const headers = new Set(theIndex().headers);
	return [...text.matchAll(/^\s*#\s*include\s*<([\w.]+)>/gm)]
		.some(match => headers.has(match[1]));
}

/** The headers this file includes from its own folder. */
function neighbours(document) {
	const folder = path.dirname(document.uri.fsPath);
	const texts = [];
	for (const match of document.getText().matchAll(/^\s*#\s*include\s*"([\w./-]+)"/gm)) {
		const file = path.join(folder, match[1]);
		const open = vscode.workspace.textDocuments.find(one => one.uri.fsPath === file);
		try {
			if (open)
				texts.push(open.getText());
			else if (fs.statSync(file).size <= MAX_NEIGHBOUR)
				texts.push(fs.readFileSync(file, 'utf8'));
		} catch { /* a header that is somewhere else */ }
	}
	return texts;
}

/** The edit that adds an #include in order, or nothing if it is there. */
function includeEdit(document, header) {
	const text = document.getText();
	if (new RegExp(`^\\s*#\\s*include\\s*[<"]${header.replace(/\./g, '\\.')}[>"]`, 'm').test(text))
		return [];
	const line = `#include <${header}>\n`;
	let place = 0;
	let any = false;
	for (let number = 0; number < document.lineCount; number++) {
		const found = /^\s*#\s*include\s*([<"])([^>"]+)/.exec(document.lineAt(number).text);
		if (!found)
			continue;
		const before = found[1] === '<' && found[2].localeCompare(header) < 0;
		if (before || (found[1] === '"' && !any))
			place = number + 1;
		else if (!any && found[1] === '<')
			place = number;
		any = true;
	}
	return [vscode.TextEdit.insert(new vscode.Position(place, 0), line)];
}

/** Hover and completion text. The API text from D0 is added in this function. */
function code(signatures, header, owner) {
	const [signature] = signatures;
	const text = new vscode.MarkdownString();
	text.appendCodeblock(signatures.join('\n'), 'cpp');
	text.appendMarkdown(owner ? `${owner} · ` : '');
	text.appendCodeblock(`#include <${header}>`, 'cpp');
	const name = owner || /^class (\w+)/.exec(signature)?.[1];
	if (name && /^B[A-Z]/.test(name))
		text.appendMarkdown(`[Haiku API reference](${REFERENCE}${name}.html)`);
	// The overloads of a method mostly share one text. The first that has one
	// is shown.
	docs.contribute(text, owner,
		signatures.find(one => library.lookup(owner, one)) || signature);
	return text;
}

function memberItem(member) {
	const item = new vscode.CompletionItem(member.name,
		member.kind === 'f' ? KIND.Field : KIND.Method);
	item.detail = member.signatures[0]
		+ (member.signatures.length > 1 ? ` (+${member.signatures.length - 1})` : '');
	const known = theIndex().classes[member.owner];
	item.describe = () => code(member.signatures, known.header, member.owner);
	return item;
}

function wordItems(document, result) {
	const found = [];
	const { classes, constants, functions } = theIndex();
	const add = (name, kind, header, detail) => {
		if (!name.toLowerCase().startsWith(result.prefix.toLowerCase()))
			return;
		const item = new vscode.CompletionItem(
			{ label: name, description: header }, kind);
		item.detail = detail;
		item.additionalTextEdits = includeEdit(document, header);
		item.describe = () => code([detail], header, '');
		found.push(item);
	};
	for (const [name, one] of Object.entries(classes))
		add(name, KIND.Class, one.header, `class ${name}`);
	for (const [name, header] of Object.entries(constants))
		add(name, KIND.Constant, header, name);
	for (const [name, [header, signature]] of Object.entries(functions))
		add(name, KIND.Function, header, signature);
	return [...result.members.map(memberItem), ...found];
}

const completion = {
	/** The text is made for the one item that is looked at, not for thousands. */
	resolveCompletionItem(item) {
		if (item.describe)
			item.documentation = item.describe();
		return item;
	},
	provideCompletionItems(document, position) {
		if (!completionWanted(document))
			return undefined;
		const before = document.getText(
			new vscode.Range(new vscode.Position(0, 0), position));
		const result = beapi.complete(theIndex(), before, neighbours(document));
		if (result.kind === 'headers')
			return result.headers.map(name => new vscode.CompletionItem(name, KIND.File));
		if (result.kind === 'members')
			return result.members.map(memberItem);
		// The list is made for the letters typed so far.
		return result.kind === 'words'
			? new vscode.CompletionList(wordItems(document, result), true) : undefined;
	},
};

const hover = {
	provideHover(document, position) {
		const range = document.getWordRangeAtPosition(position);
		if (!range || !hoverWanted(document))
			return undefined;
		const name = document.getText(range);
		const before = document.getText(
			new vscode.Range(new vscode.Position(0, 0), range.start));
		let found = beapi.lookUp(theIndex(), name);
		if (found.length === 0)
			found = members(document, name, before);
		return found.length === 0 ? undefined : new vscode.Hover(
			found.slice(0, 6).map(one => code([one.signature], one.header, one.owner)), range);
	},
};

function members(document, name, before) {
	const others = neighbours(document);
	const local = beapi.localClasses([before, ...others]);
	const receiver = /(\w+)\s*(\.|->|::)\s*$/.exec(before);
	let type = beapi.enclosingClass(before);
	if (receiver) {
		type = receiver[2] === '::' ? receiver[1]
			: beapi.receiverType(receiver[1], [before, ...others], before);
	}
	return type ? beapi.lookUpMember(theIndex(), name, type, local) : [];
}

function register() {
	return [
		vscode.languages.registerCompletionItemProvider(
			LANGUAGES, completion, '.', '>', ':', '<'),
		vscode.languages.registerHoverProvider(LANGUAGES, hover),
	];
}

module.exports = { register };
