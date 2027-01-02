'use strict';
// Points the clangd extension at the Kanso compiler and compile commands.
// Asks once. Does not change a clangd setting the user set, and does not
// write into the application folder.

const path = require('path');
const vscode = require('vscode');
const apps = require('../lib/app');
const clangd = require('../lib/clangd');
const compileList = require('../lib/compile-list');
const { currentSettings } = require('./state');

const ASKED = 'kanso.clangdAsked';
const APPLIED = 'kanso.clangdApplied';
const OFFERED = 'kanso.clangdOffered';

let busy = false;

/** The application of the open file, or of an open folder. */
function currentApp() {
	const editor = vscode.window.activeTextEditor;
	const fromEditor = editor ? apps.find(editor.document.uri.fsPath) : null;
	if (fromEditor)
		return fromEditor;
	for (const folder of vscode.workspace.workspaceFolders || []) {
		const app = apps.find(folder.uri.fsPath);
		if (app)
			return app;
	}
	return null;
}

/** Where a clangd setting was written, and the value at that place. */
function slot(config, key) {
	const inspected = config.inspect(key) || {};
	let origin = 'default';
	if (inspected.workspaceFolderValue !== undefined)
		origin = 'folder';
	else if (inspected.workspaceValue !== undefined)
		origin = 'workspace';
	else if (inspected.globalValue !== undefined)
		origin = 'global';
	const raw = origin === 'folder' ? inspected.workspaceFolderValue
		: origin === 'workspace' ? inspected.workspaceValue
		: origin === 'global' ? inspected.globalValue
		: inspected.defaultValue;
	return { origin, value: Array.isArray(raw) ? raw : [] };
}

/** The question shown before the first change. */
function detail(plan, decision, installed) {
	const lines = [];
	if (plan.database.file)
		lines.push(`Compile commands: ${plan.database.file}`);
	else
		lines.push('No compile commands for this application yet. '
			+ 'Kanso makes a list from the source files until you build it.');
	if (plan.hidden)
		lines.push('The header folder is not added: string.h and String.h '
			+ 'are the same file there.');
	else if (plan.headers)
		lines.push(`Headers: ${plan.headers}`);
	else
		lines.push('The Kanso headers were not found.');
	const driver = plan.arguments.some(arg => arg.startsWith('--query-driver='));
	lines.push(driver
		? `Compiler: ${plan.compiler}`
		: 'The Kanso compiler was not found. clangd will use its own system headers.');
	if (decision.blocked.length > 0)
		lines.push(`Left as you set them: ${decision.blocked.join(', ')}.`);
	if (!installed)
		lines.push(clangd.INSTALL);
	lines.push('This does not write into the application folder.');
	return lines.join('\n');
}

/**
 * Offer the clangd extension, once by itself and always from the command.
 * True when it is there afterwards.
 */
async function offer(context, force) {
	if (!force && context.globalState.get(OFFERED))
		return false;
	await context.globalState.update(OFFERED, true);
	const install = 'Install';
	const answer = await vscode.window.showInformationMessage(
		'Turn on C++ IntelliSense for Kanso applications? It uses the clangd extension '
		+ 'and needs no account or API key.', install, 'Not now');
	if (answer !== install)
		return false;
	try {
		await vscode.commands.executeCommand('workbench.extensions.installExtension',
			clangd.EXTENSION_ID);
	} catch (error) {
		vscode.window.showErrorMessage(`The clangd extension was not installed: ${error.message}`);
		return false;
	}
	return Boolean(vscode.extensions.getExtension(clangd.EXTENSION_ID));
}

/** Write the clangd values we are allowed to write, after asking the first time. */
async function apply(context, force) {
	const installed = Boolean(vscode.extensions.getExtension(clangd.EXTENSION_ID));
	const settings = currentSettings();
	const app = currentApp();
	if (!installed && app && !(await offer(context, force)))
		return;
	if (!force && !installed && !app)
		return;
	if (!app) {
		// Without an application there is nothing to point clangd at, and what
		// it has now is still right for the application it was set for.
		if (force)
			vscode.window.showInformationMessage('Open a file of a Kanso application first.');
		return;
	}
	const listDir = path.join(context.globalStorageUri.fsPath, 'clangd');
	const plan = clangd.plan(app, settings, { listDir });
	if (plan.own)
		compileList.write(listDir, app, {
			compiler: plan.compiler, flags: plan.fallbackFlags, headers: plan.headers,
		});
	const config = vscode.workspace.getConfiguration('clangd');
	const slots = {
		arguments: slot(config, 'arguments'),
		fallbackFlags: slot(config, 'fallbackFlags'),
	};
	const applied = context.globalState.get(APPLIED) || null;
	const decision = clangd.decide(slots, applied, plan);
	if (!decision.updates) {
		if (force) {
			vscode.window.showInformationMessage(decision.blocked.length > 0
				? 'Clangd settings were left as you set them.'
				: 'Clangd is already set for Kanso.');
		}
		return;
	}
	const asked = context.globalState.get(ASKED);
	if (!force && decision.ask && asked === 'no')
		return;
	if (decision.ask || force) {
		const answer = await vscode.window.showInformationMessage(
			'Let Kanso set up clangd?',
			{ modal: true, detail: detail(plan, decision, installed) },
			'Use clangd');
		await context.globalState.update(ASKED, answer === 'Use clangd' ? 'yes' : 'no');
		if (answer !== 'Use clangd')
			return;
	}
	for (const [key, value] of Object.entries(decision.updates))
		await config.update(key, value, vscode.ConfigurationTarget.Global);
	await context.globalState.update(APPLIED, { ...(applied || {}), ...decision.updates });
	// clangd reads both settings only when it starts.
	if (installed)
		await vscode.commands.executeCommand('clangd.restart').then(undefined, () => {});
}

/** Ask when clangd is installed, and again from the command. */
function register(context) {
	// One at a time: the question may be open while the person changes files.
	const go = force => {
		if (busy)
			return;
		busy = true;
		apply(context, force)
			.catch(error => vscode.window.showErrorMessage(error.message))
			.finally(() => {
				busy = false;
			});
	};
	go(false);
	return [
		vscode.commands.registerCommand('kanso.configureClangd', () => go(true)),
		vscode.extensions.onDidChange(() => go(false)),
		vscode.window.onDidChangeActiveTextEditor(() => go(false)),
		vscode.workspace.onDidChangeConfiguration(event => {
			if (event.affectsConfiguration('kanso') || event.affectsConfiguration('clangd'))
				go(false);
		}),
	];
}

module.exports = { register };
