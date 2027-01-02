'use strict';
// The three views of the side bar.

const vscode = require('vscode');
const path = require('path');

const DEVELOPMENT = [
	['New application', 'kanso.newApplication', 'new-file'],
	['Configure SDK', 'kanso.setup', 'gear'],
	['Build application', 'kanso.build', 'tools'],
	['Run in Kanso', 'kanso.run', 'play-circle'],
	['Debug application', 'kanso.debug', 'debug-alt'],
	['Inspect application', 'kanso.inspect', 'eye'],
	['Smoke test', 'kanso.smokeTest', 'beaker'],
];
const PACKAGING = [
	['Build KPAC', 'kanso.package', 'package'],
	['Validate package', 'kanso.validate', 'pass'],
	['Record test results', 'kanso.recordTest', 'note'],
	['Sign package', 'kanso.sign', 'shield'],
	['Publish application', 'kanso.publish', 'cloud-upload'],
];

function item(label, command, icon, more = {}) {
	const made = new vscode.TreeItem(label);
	if (command)
		made.command = { command, title: label, arguments: more.arguments };
	made.iconPath = new vscode.ThemeIcon(icon, more.color);
	made.description = more.description;
	made.tooltip = more.tooltip || label;
	return made;
}

class Actions {
	constructor(rows) {
		this.items = rows.map(([label, command, icon]) => item(label, command, icon));
	}

	getTreeItem(element) {
		return element;
	}

	getChildren(element) {
		return element ? [] : this.items;
	}
}

class Application {
	constructor(state) {
		this.state = state;
		this.onDidChangeTreeData = state.onDidChange;
	}

	getTreeItem(element) {
		return element;
	}

	getChildren(element) {
		const { app } = this.state;
		if (element || !app)
			return [];
		const next = this.state.next();
		return [
			item(`${app.category} / ${app.name}`, 'kanso.selectApplication', 'folder',
				{ tooltip: app.dir }),
			item(`${app.version || 'version not known'} · x86_64`, '', 'tag',
				{ tooltip: `A ${app.kind === 'port' ? 'port' : 'native application'}` }),
			this.folderItem(),
			this.packageItem(),
			item(next.text, next.command, 'arrow-right',
				{ description: 'next', tooltip: next.why }),
		];
	}

	folderItem() {
		const { folder } = this.state;
		if (!folder || folder.status === 'notrun') {
			return item('Folder not checked', 'kanso.setup', 'circle-slash',
				{ tooltip: folder ? folder.note : 'The App Store checkout is not set.' });
		}
		if (folder.status === 'pass')
			return item('Folder meets the policy', 'kanso.checkFolder', 'pass',
				{ color: new vscode.ThemeColor('testing.iconPassed') });
		const count = folder.findings.length;
		return item(count === 1 ? '1 policy warning' : `${count || 'Policy'} warnings`,
			'workbench.actions.view.problems', 'warning',
			{ color: new vscode.ThemeColor('list.warningForeground'),
				tooltip: folder.findings.map(one => one.message).join('\n') });
	}

	packageItem() {
		const { package: found } = this.state;
		if (!found)
			return item('No package yet', 'kanso.package', 'package');
		let description = 'unsigned';
		if (found.problem)
			description = 'cannot be read';
		else if (found.info.signed)
			description = 'signed';
		else if (this.state.packageIsOld())
			description = 'unsigned, folder changed since';
		return item(path.basename(found.file), 'kanso.validate', 'package',
			{ description, tooltip: found.problem || found.file });
	}
}

function register(state) {
	return [
		vscode.window.registerTreeDataProvider('kanso.application', new Application(state)),
		vscode.window.registerTreeDataProvider('kanso.development', new Actions(DEVELOPMENT)),
		vscode.window.registerTreeDataProvider('kanso.packaging', new Actions(PACKAGING)),
	];
}

module.exports = { register };
