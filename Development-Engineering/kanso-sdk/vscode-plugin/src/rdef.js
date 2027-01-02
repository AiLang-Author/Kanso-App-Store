'use strict';
// .rdef in the editor: completion, an icon hover, and kanso-rc in Problems.

const fs = require('fs');
const path = require('path');
const vscode = require('vscode');
const rdef = require('../lib/rdef');
const { currentSettings } = require('./state');

const LANGUAGE = { language: 'rdef' };
const KIND = vscode.CompletionItemKind;

/** Completion for the attributes and values lib/rdef.js names. */
function provideCompletionItems(document, position) {
	const offset = document.offsetAt(position);
	const result = rdef.complete(document.getText(), offset);
	if (result.items.length === 0)
		return undefined;
	const range = new vscode.Range(document.positionAt(result.from), position);
	return result.items.map(item => {
		const field = item.detail === 'uint32' || item.detail === 'string'
			|| item.detail === 'message';
		const made = new vscode.CompletionItem(item.label, field ? KIND.Field : KIND.Constant);
		made.detail = item.detail;
		made.range = range;
		return made;
	});
}

/** A PNG of the vector icon under the cursor. */
function provideHover(document, position) {
	const offset = document.offsetAt(position);
	const icon = rdef.iconsIn(document.getText()).find(one => offset >= one.from && offset < one.to);
	if (!icon)
		return undefined;
	const range = new vscode.Range(document.positionAt(icon.from), document.positionAt(icon.to));
	const picture = rdef.drawIcon(icon.bytes, 64);
	if (!picture.drawn)
		return new vscode.Hover(picture.error || 'nothing was drawn', range);
	const text = new vscode.MarkdownString(
		`![HVIF icon](data:image/png;base64,${picture.png.toString('base64')})`);
	return new vscode.Hover(text, range);
}

/** One diagnostic. Lines from kanso-rc are 1-based. */
function diagnostic(document, line, message, severity) {
	const row = Math.max(0, (line || 1) - 1);
	const where = new vscode.Range(row, 0, row, 1000);
	const level = severity === 'warning' ? vscode.DiagnosticSeverity.Warning
		: severity === 'info' ? vscode.DiagnosticSeverity.Information
			: vscode.DiagnosticSeverity.Error;
	const made = new vscode.Diagnostic(where, message, level);
	made.source = 'kanso-rc';
	return made;
}

/** Problems for this script. A missing kanso-rc is the information "Not run". */
function problemsFor(document, result) {
	if (result.status === 'not run')
		return [diagnostic(document, 1, 'Not run', 'info')];
	return result.problems.map(problem => {
		const same = problem.file && path.resolve(problem.file) === path.resolve(document.uri.fsPath);
		const line = same ? problem.line : 1;
		const message = same || !problem.file ? problem.message : `${problem.file}: ${problem.message}`;
		return diagnostic(document, line, message, problem.severity);
	});
}

function register() {
	const collection = vscode.languages.createDiagnosticCollection('kanso-rc');
	const generation = new Map();

	// kanso-rc reads the file on disk, so it runs on open and save only.
	const refresh = document => {
		if (!document || document.languageId !== 'rdef' || document.uri.scheme !== 'file')
			return;
		const key = document.uri.toString();
		const mine = (generation.get(key) || 0) + 1;
		generation.set(key, mine);
		const settings = currentSettings();
		rdef.check(document.uri.fsPath, settings).then(result => {
			if (generation.get(key) !== mine)
				return;
			collection.set(document.uri, problemsFor(document, result));
		}).catch(error => {
			if (generation.get(key) !== mine)
				return;
			collection.set(document.uri, [diagnostic(document, 1, error.message, 'error')]);
		});
	};

	for (const document of vscode.workspace.textDocuments)
		refresh(document);

	return [
		collection,
		vscode.languages.registerCompletionItemProvider(
			LANGUAGE, { provideCompletionItems }, ' ', '{', ',', '=', '|', '"'),
		vscode.languages.registerHoverProvider(LANGUAGE, { provideHover }),
		vscode.workspace.onDidOpenTextDocument(refresh),
		vscode.workspace.onDidSaveTextDocument(refresh),
		vscode.workspace.onDidCloseTextDocument(document => {
			generation.delete(document.uri.toString());
			collection.delete(document.uri);
		}),
		vscode.workspace.onDidChangeConfiguration(event => {
			if (!event.affectsConfiguration('kanso'))
				return;
			for (const document of vscode.workspace.textDocuments)
				refresh(document);
		}),
	];
}

module.exports = { register, provideCompletionItems, provideHover, problemsFor };
