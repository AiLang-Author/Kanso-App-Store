'use strict';
// BeAPI warnings on the open C++ file. The checks live in lib/hints.js.

const fs = require('fs');
const vscode = require('vscode');
const apps = require('../lib/app');
const hints = require('../lib/hints');

const LANGUAGES = [{ language: 'cpp' }, { language: 'c' }];
const WAIT = 400;
const MAX_CACHED = 600 * 1024;

/** Text of a source file, reused until the file on disk changes. */
function cachedText(cache, file) {
	let stat = null;
	try {
		stat = fs.statSync(file);
	} catch {
		return '';
	}
	if (!stat.isFile() || stat.size > MAX_CACHED)
		return '';
	const known = cache.get(file);
	if (known && known.mtime === stat.mtimeMs && known.size === stat.size)
		return known.text;
	let text = '';
	try {
		text = fs.readFileSync(file, 'utf8');
	} catch {
		return '';
	}
	cache.set(file, { text, mtime: stat.mtimeMs, size: stat.size });
	return text;
}

/** The open copy when the editor has one, otherwise the file on disk. */
function textOf(cache, file, current) {
	if (current && current.uri.fsPath === file)
		return current.getText();
	const dirty = vscode.workspace.textDocuments.find(one =>
		one.uri.fsPath === file && one.isDirty);
	if (dirty)
		return dirty.getText();
	return cachedText(cache, file);
}

/** One warning as a VS Code diagnostic. */
function toDiagnostic(hint) {
	const start = new vscode.Position(hint.line - 1, Math.max(0, hint.column - 1));
	const end = new vscode.Position((hint.endLine || hint.line) - 1,
		Math.max(0, (hint.endColumn || hint.column + 1) - 1));
	const made = new vscode.Diagnostic(new vscode.Range(start, end), hint.message,
		vscode.DiagnosticSeverity.Warning);
	made.source = 'Kanso hints';
	made.code = hint.code;
	return made;
}

function register() {
	const collection = vscode.languages.createDiagnosticCollection('kanso-hints');
	const cache = new Map();
	const timers = new Map();
	let latest = null;

	const enabled = () => vscode.workspace.getConfiguration('kanso').get('hints') !== false;

	const analyze = document => {
		if (!document || document.uri.scheme !== 'file'
				|| !LANGUAGES.some(one => one.language === document.languageId))
			return null;
		const file = document.uri.fsPath;
		// Outside an application nobody knows what the other files handle.
		const app = apps.find(file);
		if (!app)
			return null;
		const scope = 'application';
		const files = hints.collectSources(app.dir, one => textOf(cache, one, document));
		if (!files.some(one => one.file === file))
			files.push({ file, text: document.getText() });
		return { file, scope, hints: hints.inspect(files, { scope }) };
	};

	const show = document => {
		if (!document || document.uri.scheme !== 'file')
			return;
		if (!enabled()) {
			collection.delete(document.uri);
			latest = null;
			return;
		}
		const result = analyze(document);
		if (!result)
			return;
		latest = { document, ...result };
		collection.set(document.uri, result.hints
			.filter(one => one.file === result.file)
			.map(toDiagnostic));
	};

	const schedule = document => {
		// One timer for each file: another file that opens must not cancel this one.
		const key = document.uri.toString();
		clearTimeout(timers.get(key));
		timers.set(key, setTimeout(() => {
			timers.delete(key);
			show(document);
		}, WAIT));
	};

	const showOpen = () => {
		if (!enabled()) {
			collection.clear();
			return;
		}
		for (const editor of vscode.window.visibleTextEditors)
			show(editor.document);
	};

	return [
		collection,
		vscode.workspace.onDidOpenTextDocument(schedule),
		vscode.workspace.onDidChangeTextDocument(event => schedule(event.document)),
		vscode.workspace.onDidSaveTextDocument(() => showOpen()),
		vscode.workspace.onDidCloseTextDocument(document => {
			collection.delete(document.uri);
		}),
		vscode.workspace.onDidChangeConfiguration(event => {
			if (event.affectsConfiguration('kanso.hints'))
				showOpen();
		}),
		vscode.window.onDidChangeActiveTextEditor(editor => {
			if (editor)
				schedule(editor.document);
		}),
		vscode.languages.registerCodeActionsProvider(LANGUAGES, {
			provideCodeActions(document, _range, context) {
				if (!enabled())
					return [];
				const result = latest && latest.document === document
					? latest : analyze(document);
				if (!result)
					return [];
				const actions = [];
				for (const diagnostic of context.diagnostics) {
					if (diagnostic.source !== 'Kanso hints')
						continue;
					const hint = result.hints.find(one => one.file === result.file
						&& one.code === diagnostic.code
						&& one.line === diagnostic.range.start.line + 1
						&& one.fix);
					if (!hint)
						continue;
					const action = new vscode.CodeAction(hint.fix.title,
						vscode.CodeActionKind.QuickFix);
					action.diagnostics = [diagnostic];
					const edit = new vscode.WorkspaceEdit();
					edit.replace(document.uri, diagnostic.range, hint.fix.text);
					action.edit = edit;
					actions.push(action);
				}
				return actions;
			},
		}, { providedCodeActionKinds: [vscode.CodeActionKind.QuickFix] }),
	];
}

module.exports = { register };
