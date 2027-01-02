'use strict';
// The two pages: package validation and setup. The page gets plain data and
// builds its own elements from it as text, so nothing a tool prints can become
// markup. It can ask only for the commands in ALLOWED.

const crypto = require('crypto');
const vscode = require('vscode');

const ALLOWED = new Set(['kanso.validate', 'kanso.recordTest', 'kanso.sign',
	'kanso.setup', 'kanso.package', 'kanso.cancel', 'kanso.openFinding',
	'kanso.chooseSetting', 'kanso.openPolicy']);

class Page {
	constructor(extensionUri, id, title) {
		Object.assign(this, { extensionUri, id, title, panel: null, data: null });
	}

	show(data) {
		this.data = data;
		if (!this.panel)
			this.open();
		else
			this.panel.webview.postMessage(data);
	}

	reveal() {
		if (this.panel)
			this.panel.reveal(undefined, true);
	}

	open() {
		const media = vscode.Uri.joinPath(this.extensionUri, 'media');
		this.panel = vscode.window.createWebviewPanel(this.id, this.title,
			{ viewColumn: vscode.ViewColumn.Active, preserveFocus: true },
			{ enableScripts: true, localResourceRoots: [media] });
		this.panel.iconPath = vscode.Uri.joinPath(media, 'icon.png');
		const { webview } = this.panel;
		webview.onDidReceiveMessage(message => {
			if (message.ready)
				webview.postMessage(this.data);
			else if (ALLOWED.has(message.command))
				vscode.commands.executeCommand(message.command, message.argument);
		});
		this.panel.onDidDispose(() => {
			this.panel = null;
		});
		const nonce = crypto.randomBytes(16).toString('hex');
		const file = name => webview.asWebviewUri(vscode.Uri.joinPath(media, name));
		webview.html = `<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src ${webview.cspSource}; script-src 'nonce-${nonce}'">
<meta name="viewport" content="width=device-width, initial-scale=1">
<link rel="stylesheet" href="${file('page.css')}"><title>${this.title}</title></head>
<body><main id="page" aria-live="polite"></main>
<script nonce="${nonce}" src="${file('page.js')}"></script></body></html>`;
	}

	dispose() {
		if (this.panel)
			this.panel.dispose();
	}
}

module.exports = { Page };
