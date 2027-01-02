'use strict';
// A page of one running application's windows, views and messages.

const crypto = require('crypto');
const vscode = require('vscode');
const inspect = require('../lib/inspect');
const { currentSettings } = require('./state');

class InspectPage {
	constructor(extensionUri) {
		this.extensionUri = extensionUri;
		this.panel = null;
		this.data = { title: 'Inspect', windows: [] };
		this.target = '';
	}

	/** Open the page for the application that is selected. */
	async open(state) {
		const app = state.app;
		this.target = app.program || app.name;
		this.data = { title: this.target, windows: [], note: 'Reading windows.' };
		if (!this.panel)
			this.create();
		else
			this.panel.reveal();
		await this.load();
	}

	create() {
		const media = vscode.Uri.joinPath(this.extensionUri, 'media');
		this.panel = vscode.window.createWebviewPanel('kanso.inspect', 'Inspect',
			vscode.ViewColumn.Active, { enableScripts: true, localResourceRoots: [media] });
		const { webview } = this.panel;
		webview.onDidReceiveMessage(message => this.onMessage(message));
		this.panel.onDidDispose(() => {
			this.panel = null;
		});
		const nonce = crypto.randomBytes(16).toString('hex');
		const file = name => webview.asWebviewUri(vscode.Uri.joinPath(media, name));
		webview.html = `<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src ${webview.cspSource}; script-src 'nonce-${nonce}'">
<link rel="stylesheet" href="${file('page.css')}"></head>
<body><main id="page"></main>
<script nonce="${nonce}" src="${file('inspect.js')}"></script></body></html>`;
	}

	post() {
		if (this.panel)
			this.panel.webview.postMessage(this.data);
	}

	async load() {
		try {
			this.data.windows = await inspect.windows(currentSettings(), this.target);
			this.data.note = '';
			this.data.error = '';
		} catch (error) {
			this.data.windows = [];
			this.data.note = '';
			this.data.error = error.message;
		}
		this.post();
	}

	async onMessage(message) {
		if (message.command === 'ready')
			this.post();
		else if (message.command === 'views')
			await this.loadViews(message.index);
		else if (message.command === 'draft')
			await this.draft(message.text || '');
	}

	async loadViews(index) {
		const window = (this.data.windows || []).find(item => item.index === index);
		if (!window)
			return;
		try {
			window.views = await inspect.views(currentSettings(), this.target, index);
			this.data.error = '';
		} catch (error) {
			this.data.error = error.message;
		}
		this.post();
	}

	/** Show a changing message before it is sent. Reading is sent at once. */
	async draft(text) {
		const words = inspect.splitWords(text);
		if (words.length === 0)
			return;
		const line = inspect.heyLine([this.target, ...words]);
		const verb = words[0];
		if (inspect.changesApplication(verb)) {
			if (this.data.pending !== line) {
				this.data.pending = line;
				this.data.draft = text;
				this.data.note = 'This changes the application. Send it only if this line is right.';
				this.post();
				return;
			}
		}
		this.data.pending = '';
		try {
			const reply = await inspect.ask(currentSettings(), [this.target, ...words]);
			this.data.draft = text;
			this.data.note = inspect.describe(reply);
			this.data.error = '';
		} catch (error) {
			this.data.error = error.message;
		}
		this.post();
	}
}

function register(context, state) {
	const page = new InspectPage(context.extensionUri);
	return [vscode.commands.registerCommand('kanso.inspect', async () => {
		if (!state.app)
			await vscode.commands.executeCommand('kanso.selectApplication');
		if (state.app)
			await page.open(state);
	})];
}

module.exports = { register, InspectPage };
