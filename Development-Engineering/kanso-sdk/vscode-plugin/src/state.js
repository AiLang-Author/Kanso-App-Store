'use strict';
// What the views show: the chosen application, what its folder check said and
// where its package stands. One object, one event when it changes.

const vscode = require('vscode');
const apps = require('../lib/app');
const checks = require('../lib/checks');
const settingsOf = require('../lib/settings');
const { readPackage } = require('../lib/package');
const { run } = require('../lib/run');

const NAMES = ['storeDir', 'osDir', 'buildrootDir', 'packageDir', 'kpac', 'host',
	'port', 'sessionUser', 'monitor'];
const CHOSEN = 'kanso.chosenApplication';
const TEST_RECORD_RULE = 18;

function currentSettings() {
	const configuration = vscode.workspace.getConfiguration('kanso');
	const given = {};
	for (const name of NAMES)
		given[name] = configuration.get(name);
	const settings = settingsOf.resolve(given);
	if (!settings.storeDir)
		settings.storeDir = openStore();
	return settings;
}

/** An App Store checkout that is open as a folder needs no setting. */
function openStore() {
	const folders = (vscode.workspace.workspaceFolders || [])
		.map(folder => folder.uri.fsPath);
	return folders.find(folder =>
		settingsOf.isFile(settingsOf.tool({ storeDir: folder }, 'kpac-sign.sh'))) || '';
}

function setContext(name, value) {
	vscode.commands.executeCommand('setContext', `kanso.${name}`, value);
}

class State {
	constructor(memory) {
		this.memory = memory;
		this.app = null;
		this.folder = null;
		this.package = null;
		this.emitter = new vscode.EventEmitter();
		this.onDidChange = this.emitter.event;
	}

	/** The application from last time, the open folder's, or none. */
	start() {
		const places = [this.memory.get(CHOSEN),
			vscode.window.activeTextEditor?.document.uri.fsPath,
			...(vscode.workspace.workspaceFolders || []).map(one => one.uri.fsPath)];
		for (const place of places) {
			const app = place ? apps.find(place) : null;
			if (app)
				return this.choose(app);
		}
		return this.refresh();
	}

	async choose(app) {
		this.app = app;
		this.folder = null;
		await this.memory.update(CHOSEN, app ? app.dir : undefined);
		await this.refresh();
	}

	/** Look at the folder and the package again. */
	async refresh() {
		const settings = currentSettings();
		if (this.app)
			this.app = apps.describe(this.app.dir);
		const app = this.app;
		const [folder, found] = app ? await Promise.all([
			checks.missingTools(settings) ? null : checks.checkFolder(app, settings),
			this.lookAtPackage(app, settings),
		]) : [null, null];
		// Another application may have been chosen while this ran.
		if (app !== this.app)
			return;
		[this.folder, this.package] = [folder, found];
		setContext('hasApplication', Boolean(app));
		setContext('hasPackage', Boolean(found));
		setContext('hasRecord', Boolean(folder) && !this.needsRecord());
		this.emitter.fire();
	}

	async lookAtPackage(app, settings) {
		const file = apps.packageFile(app, settings);
		if (!file || !settingsOf.isFile(file))
			return null;
		try {
			const info = await readPackage(settings.kpac, file);
			const origin = await checks.readOrigin(file, settings);
			const old = origin !== null && (origin.dirty
				|| await changedSince(app, origin.commit));
			return { file, info, origin, old };
		} catch (error) {
			return { file, info: null, origin: null, problem: error.message };
		}
	}

	needsRecord() {
		return Boolean(this.folder) && this.folder.findings.some(
			finding => finding.rule === TEST_RECORD_RULE);
	}

	/** True when the folder is not what the package was built from. */
	packageIsOld() {
		return Boolean(this.package && this.package.old);
	}

	/** The one thing to do now: { text, command, why }. */
	next() {
		if (!this.package) {
			return { text: 'Build the package', command: 'kanso.package',
				why: 'There is none of this version yet.' };
		}
		if (this.needsRecord()) {
			return { text: 'Test it and record the result', command: 'kanso.recordTest',
				why: 'The folder has no good test record for this version.' };
		}
		if (this.packageIsOld()) {
			return { text: 'Commit, then build the package again',
				command: 'kanso.package',
				why: 'The folder has changed since the package was built.' };
		}
		if (this.package.info && this.package.info.signed)
			return { text: 'Publish it', command: 'kanso.publish', why: 'It is signed.' };
		return { text: 'Validate the package', command: 'kanso.validate',
			why: 'Every check has to be good before the owner signs it.' };
	}
}

/** Does the folder differ from that commit, or hold files git does not have? */
async function changedSince(app, commit) {
	const git = (...words) => run('git', ['-C', app.tree, ...words, '--', app.spec]);
	const [committed, waiting] = await Promise.all([
		git('diff', '--quiet', commit), git('status', '--porcelain')]);
	return committed.code === 1 || waiting.stdout.trim() !== '';
}

module.exports = { State, currentSettings, setContext, TEST_RECORD_RULE };
