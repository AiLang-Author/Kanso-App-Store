'use strict';
// The Kanso SDK in VS Code. The work is in lib/, which knows nothing of VS
// Code. This file connects it to commands, views and messages.

const fs = require('fs');
const os = require('os');
const path = require('path');
const vscode = require('vscode');
const { describe } = require('../lib/app');
const checks = require('../lib/checks');
const commands = require('../lib/commands');
const record = require('../lib/record');
const remote = require('../lib/remote');
const settingsOf = require('../lib/settings');
const { examine } = require('../lib/doctor');
const { programOf } = require('../lib/package');
const { State, currentSettings, setContext } = require('./state');
const { Page } = require('./panel');
const { runTask, provider, MATCHERS } = require('./tasks');
const { newApplication, chooseApplication, Cancelled } = require('./wizard');
const beapi = require('./beapi');
const rdef = require('./rdef');
const clangd = require('./clangd');
const reference = require('./docs');
const debug = require('./debug');
const inspect = require('./inspect');
const problems = require('./problems');
const views = require('./views');
const hints = require('./hints');

const SAVE_DELAY = 600; // milliseconds: Save All is one check, not many
const KEY = 'kanso-keys/kanso-packages-2026.key';
const VERDICTS = {
	signed: ['pass', 'Signed', 'The owner can publish it.'],
	accepted: ['pass', 'Ready to sign',
		'kpac-sign.sh would sign this package.'],
	refused: ['fail', 'kpac-sign.sh would refuse this package',
		'Fix the failures and build it again.'],
	unknown: ['warning', 'Not known yet',
		'Some checks that signing needs did not run here. The reason is with each one.'],
};

/** A message for the person, not a fault in the extension. */
class Stop extends Error {}

class Extension {
	constructor(context) {
		this.context = context;
		this.output = vscode.window.createOutputChannel('Kanso SDK');
		this.state = new State(context.workspaceState);
		this.packagePage = new Page(context.extensionUri, 'kanso.package',
			'Package validation');
		this.setupPage = new Page(context.extensionUri, 'kanso.setup', 'Kanso SDK setup');
		this.checking = null;
		this.deployed = '';
	}

	// Each command.

	async newApplication() {
		await this.needTools();
		const dir = await newApplication(currentSettings());
		await this.state.choose(describe(dir));
		const readme = await vscode.workspace.openTextDocument(path.join(dir, 'README.md'));
		await vscode.window.showTextDocument(readme);
		vscode.window.showInformationMessage(
			`Made ${this.state.app.spec}, with its line in THIRD_PARTY.md.`);
	}

	async selectApplication() {
		await this.needTools();
		await this.state.choose(await chooseApplication(currentSettings()));
	}

	async build() {
		const app = await this.needApp();
		const settings = await this.needTools();
		const code = await runTask(commands.build(app, settings), 'build', MATCHERS);
		await this.state.refresh();
		if (code !== 0)
			throw new Stop('The build failed. The errors are in the Problems view and the terminal.');
		setContext('built', true);
	}

	async package() {
		const app = await this.needApp();
		const settings = await this.needTools();
		const command = commands.packageCommand(app, settings);
		// The rule about the test record cannot be met before the first test.
		if (this.state.needsRecord())
			command.env.KANSO_BEFORE_TEST = '1';
		const code = await runTask(command, 'package', MATCHERS);
		await this.state.refresh();
		if (code !== 0)
			throw new Stop('The package was not made. See the terminal.');
		await this.validate();
	}

	async validate() {
		const file = await this.needPackage();
		const { app } = this.state;
		const settings = await this.needTools();
		const page = { title: 'Package validation', subtitle: path.basename(file), rows: [] };
		this.checking?.abort();
		const stop = new AbortController();
		this.checking = stop;
		setContext('checking', true);
		const show = running => this.packagePage.show({ ...page,
			rows: [...page.rows, ...(running ? [{ title: 'Checking', status: 'running' }] : [])],
			actions: running ? [{ text: 'Stop', command: 'kanso.cancel' }] : page.actions });
		show(true);
		this.packagePage.reveal();
		try {
			const report = await checks.checkPackage(app, file, settings, {
				signal: stop.signal,
				onResult: result => {
					this.log(result);
					page.rows.push(withLinks(app, result));
					if (!stop.signal.aborted)
						show(true);
				} });
			if (stop.signal.aborted)
				return null;
			const [status, title, text] = VERDICTS[
				report.signed && report.signing === 'accepted' ? 'signed' : report.signing];
			page.verdict = { status, title, text: `${text}${counted(report)}` };
			page.actions = this.packageActions(report);
			setContext('validated', report.signing === 'accepted');
			return report;
		} finally {
			if (this.checking === stop) {
				this.checking = null;
				setContext('checking', false);
				show(false);
			}
		}
	}

	packageActions(report) {
		const again = { text: 'Check again', command: 'kanso.validate' };
		if (report.signing === 'refused')
			return [{ text: 'Build KPAC', command: 'kanso.package' }, again];
		if (this.state.needsRecord())
			return [{ text: 'Test and record', command: 'kanso.recordTest' }, again];
		if (report.signing === 'accepted' && !report.signed)
			return [{ text: 'Sign package…', command: 'kanso.sign' }, again];
		return [again];
	}

	cancel() {
		this.checking?.abort();
	}

	async checkFolder() {
		await this.needApp();
		await this.needTools();
		await this.state.refresh();
		this.log(this.state.folder);
		if (this.state.folder.status === 'pass')
			vscode.window.showInformationMessage(`${this.state.app.spec} meets the App policy.`);
		else
			vscode.commands.executeCommand('workbench.actions.view.problems');
	}

	async run() {
		const app = await this.needApp();
		const settings = currentSettings();
		if (settings.native && app.kind === 'native') {
			await this.build();
			this.start({ title: `Run ${app.name}`,
				command: commands.sdkProgram(app, settings), args: [], env: process.env });
			return;
		}
		const { file, program } = await this.copyToMachine(settings);
		const [command, ...args] = remote.launchCommand(program, settings);
		this.start({ title: `Run ${path.basename(file, '.kpac')}`, command, args,
			env: process.env });
	}

	/** It runs until the application ends, so nobody waits for it. */
	start(command) {
		runTask(command, 'run').then(code => {
			// Ctrl+C and a closed terminal end ssh with 130 or 255.
			if (code > 0 && code !== 130 && code !== 255)
				vscode.window.showWarningMessage(`${command.title}: it ended with ${code}.`);
		});
	}

	async copyToMachine(settings) {
		const file = await this.needPackage();
		const { info } = this.state.package;
		if (!info)
			throw new Stop(this.state.package.problem);
		const program = programOf(this.state.app, info);
		if (!program)
			throw new Stop('The package has no program in /usr/bin.');
		const place = `${settings.host}:${settings.port}`;
		const copy = `${place} ${file} ${fs.statSync(file).mtimeMs}`;
		await progress(`Copying ${info.name} ${info.version} to ${place}`, async () => {
			// An image that was made again has lost the copy.
			const there = await remote.hasProgram(program, settings);
			if (this.deployed !== copy || !there)
				await record.deployPackage(file, settings);
		});
		this.deployed = copy;
		return { file, program };
	}

	async debug() {
		const app = await this.needApp();
		const settings = currentSettings();
		if (settings.native && app.kind === 'native')
			await this.build();
		else
			await this.copyToMachine(settings);
		if (!debug.builtProgram(app, settings)) {
			vscode.window.showWarningMessage(`There is no build of ${app.name} with `
				+ 'symbols on this computer, so breakpoints in its source may not work.');
		}
		await vscode.debug.startDebugging(undefined,
			{ type: 'kanso', request: 'launch', name: `Debug ${app.name}` });
	}

	async smokeTest() {
		const done = await this.test(false);
		vscode.window.showInformationMessage(`The smoke test is good. ${lastLine(done.output)}`);
	}

	async recordTest() {
		const done = await this.test(true);
		await this.state.refresh();
		await vscode.window.showTextDocument(
			await vscode.workspace.openTextDocument(done.file));
		vscode.window.showInformationMessage('Recorded. Read it, add what else you '
			+ 'tested, commit it, and build the package again.');
	}

	async test(writeRecord) {
		const file = await this.needPackage();
		const settings = currentSettings();
		this.output.appendLine(`\nTesting ${path.basename(file)}`);
		const done = await progress(`Testing ${path.basename(file)} on Kanso`,
			() => record.testPackage(this.state.app, file, settings, { writeRecord,
				onOutput: text => this.output.append(text) }));
		if (!done.ok) {
			this.output.appendLine(done.output);
			this.output.show(true);
			throw new Stop('The test was not good, so nothing was recorded. '
				+ 'See the Kanso SDK output.');
		}
		return done;
	}

	async writeRecord() {
		const app = await this.needApp();
		const file = path.join(app.dir, record.RECORD);
		if (!fs.existsSync(file)) {
			const origin = this.state.package && this.state.package.origin;
			fs.mkdirSync(path.dirname(file), { recursive: true });
			fs.writeFileSync(file, record.blankRecord(app, origin ? origin.commit : ''));
		}
		await vscode.window.showTextDocument(
			await vscode.workspace.openTextDocument(file));
		await this.state.refresh();
	}

	async sign() {
		const file = await this.needPackage();
		const settings = await this.needTools();
		if (this.state.package.info?.signed)
			throw new Stop('This package is signed already.');
		const key = signingKey();
		if (!settingsOf.isFile(key))
			throw new Stop(`There is no signing key at ${key}. Only the owner of the key signs.`);
		const report = await this.validate();
		if (!report)
			return;
		if (report.signing === 'refused')
			throw new Stop('kpac-sign.sh would refuse this package. The page shows why.');
		const warnings = report.results.filter(one =>
			one.status !== 'pass' && one.status !== 'unsigned')
			.map(one => `${one.title}: ${one.findings.map(finding => finding.message).join('; ')
				|| one.note}`);
		const detail = [path.basename(file), `Key: ${key}`, '',
			...(warnings.length > 0 ? ['Not good, and signing goes on all the same:', ...warnings, ''] : []),
			'kpac asks for the passphrase in the terminal.'].join('\n');
		if (await vscode.window.showWarningMessage('Sign this package?',
			{ modal: true, detail }, 'Sign') !== 'Sign')
			return;
		const code = await runTask(commands.sign(file, this.state.app, settings, key), 'sign');
		await this.state.refresh();
		if (code !== 0)
			throw new Stop('It was not signed. See the terminal.');
		await this.validate();
	}

	async publish() {
		const app = await this.needApp();
		const file = await this.needPackage();
		const settings = await this.needTools();
		if (!this.state.package.info?.signed)
			throw new Stop('Sign the package first.');
		const known = vscode.workspace.getConfiguration('kanso').get('publishHost');
		const host = known || await vscode.window.showInputBox({ title: 'Publish',
			prompt: 'SSH target of the App Store server', ignoreFocusOut: true });
		if (!host)
			return;
		const { info } = this.state.package;
		const detail = [`${info.name} ${info.version}, category ${app.category}`,
			`To: ${host}`, '', 'Everyone who uses the App Store gets it.'].join('\n');
		if (await vscode.window.showWarningMessage('Publish this package?',
			{ modal: true, detail }, 'Publish') !== 'Publish')
			return;
		const code = await runTask(
			commands.publish(file, app, settings, signingKey(), host), 'publish');
		if (code !== 0)
			throw new Stop('Publishing did not finish. See the terminal.');
		vscode.window.showInformationMessage(`Published ${info.name} ${info.version}.`);
	}

	async setup() {
		const page = { title: 'Kanso SDK setup', subtitle: '', rows: [], actions: [] };
		this.setupPage.show({ ...page, rows: [
			{ title: 'Looking at this computer', status: 'running' }] });
		this.setupPage.reveal();
		const settings = currentSettings();
		const report = await examine(settings);
		setContext('setupReady', report.ready);
		// What has to be done first comes first.
		const order = ['missing', 'optional', 'ok'];
		const rows = [...report.lines].sort((a, b) =>
			order.indexOf(a.state) - order.indexOf(b.state));
		this.setupPage.show({ ...page, rows, verdictFirst: true,
			subtitle: settings.native ? 'This is a Kanso machine.'
				: 'This computer builds for Kanso, and a Kanso machine runs the result.',
			verdict: report.ready
				? { status: 'pass', title: 'Ready', text: 'Everything that is needed is here.' }
				: { status: 'fail', title: 'Not ready', text: 'The lines marked missing are needed.' },
			actions: [{ text: 'Check again', command: 'kanso.setup' }] });
	}

	/** From the setup page. */
	async chooseSetting(name) {
		const configuration = vscode.workspace.getConfiguration('kanso');
		if (name === 'host') {
			await vscode.commands.executeCommand('workbench.action.openSettings', 'kanso.host');
			return;
		}
		const file = name === 'kpac';
		const chosen = await vscode.window.showOpenDialog({
			canSelectFiles: file, canSelectFolders: !file, openLabel: 'Use this' });
		if (!chosen)
			return;
		await configuration.update(name, chosen[0].fsPath, vscode.ConfigurationTarget.Global);
		await this.setup();
	}

	/** From the validation page: a finding with a file. */
	async openFinding(finding) {
		const { app } = this.state;
		if (!app)
			return;
		const file = path.join(app.dir, finding.file);
		if (!settingsOf.isFile(file) && finding.file === record.RECORD) {
			const test = 'Test on Kanso';
			const write = 'Write by hand';
			const answer = await vscode.window.showInformationMessage(
				'There is no test record yet.', { modal: true, detail:
					'Test on Kanso runs the application and records the result. '
					+ 'Write by hand is for a test you do yourself.' }, test, write);
			if (answer === test)
				await this.recordTest();
			else if (answer === write)
				await this.writeRecord();
			return;
		}
		const shown = problems.shownOn(app, finding);
		const line = Math.max(0, (shown.line || 1) - 1);
		await vscode.window.showTextDocument(vscode.Uri.file(shown.file),
			{ selection: new vscode.Range(line, 0, line, 0) });
	}

	async openPolicy() {
		const settings = await this.needTools();
		await vscode.commands.executeCommand('markdown.showPreview',
			vscode.Uri.file(path.join(settings.storeDir, 'APP_POLICY.md')));
	}

	async copyAgentConfig() {
		const server = this.agentServer();
		await vscode.env.clipboard.writeText(JSON.stringify({ mcpServers: {
			'kanso-sdk': { command: server.command, args: server.args, env: server.env } } }, null, 2));
		vscode.window.showInformationMessage('Copied. Paste it into your agent\'s MCP '
			+ 'configuration. It can build, check and test, and cannot sign or publish.');
	}

	agentServer() {
		return {
			command: process.execPath,
			args: [this.context.asAbsolutePath('bin/kanso.js'), 'mcp'],
			// VS Code on the desktop is an Electron program. This makes it Node.
			env: { ELECTRON_RUN_AS_NODE: '1', ...settingsOf.toVariables(currentSettings()) },
		};
	}

	refresh() {
		return this.state.refresh();
	}

	// What commands need first.

	async needTools() {
		const settings = currentSettings();
		const missing = checks.missingTools(settings);
		if (missing) {
			await this.setup();
			throw new Stop(`${missing} The setup page says how to get it.`);
		}
		return settings;
	}

	async needApp() {
		if (!this.state.app)
			await this.selectApplication();
		if (!this.state.app)
			throw new Cancelled();
		return this.state.app;
	}

	async needPackage() {
		const app = await this.needApp();
		await this.state.refresh();
		if (this.state.package)
			return this.state.package.file;
		const answer = await vscode.window.showInformationMessage(
			`${app.name} has no package yet.`, 'Build KPAC');
		if (answer)
			vscode.commands.executeCommand('kanso.package');
		throw new Cancelled();
	}

	log(result) {
		this.output.appendLine(`\n${result.title}: ${result.status}`);
		for (const text of [result.note, result.output])
			if (text)
				this.output.appendLine(text);
	}
}

function signingKey() {
	const given = vscode.workspace.getConfiguration('kanso').get('signingKey');
	return given ? settingsOf.expandHome(given) : path.join(os.homedir(), KEY);
}

/** Findings of the folder check name files a person can open. The other checks
 * name files inside the package. */
function withLinks(app, result) {
	const open = Boolean(app) && result.id === 'folder';
	return { ...result, output: undefined, findings: result.findings.map(finding =>
		({ ...finding, open: open && finding.file !== '.',
			file: finding.file === '.' ? '' : finding.file })) };
}

function counted(report) {
	const parts = [];
	if (report.warnings > 0)
		parts.push(report.warnings === 1 ? '1 warning' : `${report.warnings} warnings`);
	if (report.notRun > 0)
		parts.push(`${report.notRun} not run`);
	const other = report.results.filter(one =>
		one.status === 'fail' && !one.blocksSigning).length;
	if (other > 0)
		parts.push(`${other} failed that kpac-sign.sh does not look at`);
	return parts.length > 0 ? ` ${parts.join(', ')}.` : '';
}

function lastLine(text) {
	return text.trim().split('\n').filter(line => !line.startsWith('screenshots')).at(-1) || '';
}

function progress(title, work) {
	return vscode.window.withProgress(
		{ location: vscode.ProgressLocation.Notification, title }, work);
}

const COMMANDS = ['newApplication', 'selectApplication', 'setup', 'build', 'run',
	'debug', 'smokeTest', 'checkFolder', 'package', 'validate', 'recordTest', 'sign',
	'publish', 'writeRecord', 'copyAgentConfig', 'openPolicy', 'refresh', 'cancel',
	'openFinding', 'chooseSetting'];

function registerCommand(extension, name) {
	return vscode.commands.registerCommand(`kanso.${name}`, async (...given) => {
		try {
			await extension[name](...given);
		} catch (error) {
			if (error instanceof Cancelled)
				return;
			extension.output.appendLine(`\n${name}: ${error.stack}`);
			vscode.window.showErrorMessage(error.message);
		}
	});
}

function checkOnSave(extension) {
	let timer = null;
	return vscode.workspace.onDidSaveTextDocument(document => {
		const { app } = extension.state;
		if (!app || !document.uri.fsPath.startsWith(app.dir + path.sep)
				|| !vscode.workspace.getConfiguration('kanso').get('checkOnSave'))
			return;
		clearTimeout(timer);
		timer = setTimeout(() => extension.state.refresh(), SAVE_DELAY);
	});
}

function registerAgentServer(extension) {
	if (!vscode.lm || !vscode.lm.registerMcpServerDefinitionProvider)
		return [];
	const changed = new vscode.EventEmitter();
	return [changed,
		vscode.workspace.onDidChangeConfiguration(event => {
			if (event.affectsConfiguration('kanso'))
				changed.fire();
		}),
		vscode.lm.registerMcpServerDefinitionProvider('kanso-sdk', {
			onDidChangeMcpServerDefinitions: changed.event,
			provideMcpServerDefinitions() {
				const { command, args, env } = extension.agentServer();
				return [new vscode.McpStdioServerDefinition('Kanso SDK', command, args,
					env, extension.context.extension.packageJSON.version)];
			},
		})];
}

function statusBar(state) {
	const item = vscode.window.createStatusBarItem('kanso', vscode.StatusBarAlignment.Left);
	item.name = 'Kanso SDK';
	item.command = 'kanso.application.focus';
	const show = () => {
		const count = state.folder ? state.folder.findings.length : 0;
		item.text = `$(package) ${state.app ? state.app.name : ''}`
			+ (count > 0 ? ` $(warning) ${count}` : '');
		item.tooltip = state.app ? `Kanso SDK: ${state.app.spec} ${state.app.version}` : '';
		if (state.app)
			item.show();
		else
			item.hide();
	};
	return [item, state.onDidChange(show)];
}

function activate(context) {
	const extension = new Extension(context);
	const { state } = extension;
	context.subscriptions.push(extension.output, extension.packagePage,
		extension.setupPage, ...COMMANDS.map(name => registerCommand(extension, name)),
		...views.register(state), ...problems.register(state), ...debug.register(state),
		...beapi.register(),
		...rdef.register(),
		...clangd.register(context),
		...reference.register(context.extensionUri),
		...hints.register(),
		...inspect.register(context, state),
		...statusBar(state),
		...registerAgentServer(extension),
		vscode.tasks.registerTaskProvider('kanso', provider(state)),
		checkOnSave(extension),
		vscode.workspace.onDidChangeConfiguration(event => {
			if (event.affectsConfiguration('kanso'))
				state.refresh();
		}));
	return state.start();
}

function deactivate() {}

module.exports = { activate, deactivate };
