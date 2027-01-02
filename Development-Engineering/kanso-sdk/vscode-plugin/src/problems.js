'use strict';
// Findings of the folder check as VS Code problems, with the fixes that a
// button can do.

const fs = require('fs');
const path = require('path');
const vscode = require('vscode');
const { TEST_RECORD_RULE } = require('./state');

/** The file a finding is shown on. One that does not exist cannot be opened,
 * so its finding goes to the README, or else to the folder's build file. */
function shownOn(app, finding) {
	const named = path.join(app.dir, finding.file);
	if (fs.existsSync(named) && fs.statSync(named).isFile())
		return { file: named, line: finding.line, message: finding.message };
	const stand = ['README.md', 'kanso.build', 'CMakeLists.txt', 'build.sh']
		.map(name => path.join(app.dir, name)).find(file => fs.existsSync(file));
	const place = finding.file === '.' ? '' : `${finding.file}: `;
	return { file: stand || named, line: 1, message: place + finding.message };
}

function toDiagnostic(shown, finding) {
	const line = Math.max(0, (shown.line || 1) - 1);
	const made = new vscode.Diagnostic(new vscode.Range(line, 0, line, 1000),
		shown.message, vscode.DiagnosticSeverity.Warning);
	made.source = 'App policy';
	made.code = `rule ${finding.rule}: ${finding.rule_name}`;
	return made;
}

function register(state) {
	const collection = vscode.languages.createDiagnosticCollection('kanso');
	const show = () => {
		collection.clear();
		if (!state.app || !state.folder)
			return;
		const byFile = new Map();
		for (const finding of state.folder.findings) {
			const shown = shownOn(state.app, finding);
			byFile.set(shown.file, [...(byFile.get(shown.file) || []),
				toDiagnostic(shown, finding)]);
		}
		for (const [file, problems] of byFile)
			collection.set(vscode.Uri.file(file), problems);
	};
	return [collection, state.onDidChange(show),
		vscode.languages.registerCodeActionsProvider({ scheme: 'file' },
			{ provideCodeActions },
			{ providedCodeActionKinds: [vscode.CodeActionKind.QuickFix] })];
}

function provideCodeActions(_document, _range, context) {
	return context.diagnostics
		.filter(one => one.source === 'App policy')
		.flatMap(one => fixes(one));
}

function fixes(diagnostic) {
	const rule = Number(/^rule (\d+)/.exec(diagnostic.code)[1]);
	const actions = [['Open the App policy', 'kanso.openPolicy']];
	if (rule === TEST_RECORD_RULE) {
		actions.unshift(['Test on Kanso and record the result', 'kanso.recordTest'],
			['Write the test record by hand', 'kanso.writeRecord']);
	}
	return actions.map(([title, command]) => {
		const action = new vscode.CodeAction(title, vscode.CodeActionKind.QuickFix);
		action.command = { title, command };
		action.diagnostics = [diagnostic];
		return action;
	});
}

module.exports = { register, shownOn };
