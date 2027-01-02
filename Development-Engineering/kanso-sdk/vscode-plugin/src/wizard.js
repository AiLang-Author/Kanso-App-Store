'use strict';
// The questions behind New application and Choose application.

const vscode = require('vscode');
const apps = require('../lib/app');
const create = require('../lib/create');
const { withFolder } = require('../lib/temporary');
const { run } = require('../lib/run');

class Cancelled extends Error {}

async function pick(title, items) {
	const chosen = await vscode.window.showQuickPick(items,
		{ title, ignoreFocusOut: true, matchOnDescription: true });
	if (!chosen)
		throw new Cancelled();
	return chosen;
}

async function ask(title, prompt, wrong, value = '') {
	const text = await vscode.window.showInputBox({ title, prompt, value,
		ignoreFocusOut: true, validateInput: given => wrong(given.trim()) });
	if (text === undefined)
		throw new Cancelled();
	return text.trim();
}

const plain = text => (!text || /["\\$`<>]/.test(text)
	? 'One line, without quotes, <, >, $ or \\' : '');
const address = text => (/^https:\/\/\S+$/.test(text)
	? '' : 'An address that starts with https://');

async function newApplication(settings) {
	const title = 'New application';
	const { kind } = await pick(title, [
		{ label: '$(window) Native application', kind: 'native',
			description: 'C++ with the Kanso kits, and a window' },
		{ label: '$(git-pull-request) Port', kind: 'port',
			description: 'an existing program, from its source archive' }]);
	const categories = Object.keys(create.SECTIONS).filter(name =>
		kind === 'port' || name !== 'Command-Line-Tools');
	const category = (await pick(title, categories.map(label => ({ label })))).label;
	const pattern = kind === 'native' ? create.NATIVE_NAME : create.PORT_NAME;
	const name = await ask(title, 'Its name', text => (pattern.test(text) ? ''
		: kind === 'native' ? 'Letters and digits, starting with a capital: NoteCounter'
			: 'Lower-case letters, digits, _, + and . : ncdu'));
	const summary = await ask(title, 'One sentence: what does it do?', plain);
	const request = { kind, category, name, summary, tree: settings.storeDir };
	const more = kind === 'native' ? await nativeQuestions(title, settings)
		: await portQuestions(title);
	return create.create({ ...request, ...more });
}

async function nativeQuestions(title, settings) {
	const known = await run('git', ['-C', settings.storeDir, 'config', 'user.name']);
	return { author: await ask(title, 'Who holds the copyright? The licence is MIT.',
		plain, known.stdout.trim()) };
}

async function portQuestions(title) {
	const home = await ask(title, 'The project\'s address', address);
	const version = await ask(title, 'The version', text =>
		(create.VERSION.test(text) ? '' : 'It starts with a digit: 1.2.0'));
	const source = await ask(title, 'Address of the source archive', address);
	const licence = await ask(title, 'Its licence, as in: GNU GPL v2', plain);
	const { system } = await pick(title, [
		{ label: 'CMake', system: 'cmake' },
		{ label: 'configure and make', system: 'configure' },
		{ label: 'make', system: 'make' }]);
	const sha256 = await vscode.window.withProgress(
		{ location: vscode.ProgressLocation.Notification,
			title: 'Downloading the source for its SHA-256' },
		() => withFolder('kanso-source-', folder => create.sourceChecksum(source, folder)));
	return { home, version, source, licence, system, sha256 };
}

async function chooseApplication(settings) {
	const list = apps.list(settings.storeDir);
	const chosen = await pick('Choose an application', list.map(app => ({
		label: app.name, description: app.category, detail: app.version, app })));
	return chosen.app;
}

module.exports = { newApplication, chooseApplication, Cancelled };
