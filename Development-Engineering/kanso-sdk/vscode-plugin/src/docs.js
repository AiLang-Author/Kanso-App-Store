'use strict';
// The API reference page, and the lines a hover adds under a signature.
// The page is plain data. The webview builds the elements itself.

const crypto = require('crypto');
const vscode = require('vscode');
const library = require('../lib/docs');

class Reference {
	constructor(extensionUri) {
		this.extensionUri = extensionUri;
		this.panel = null;
		this.index = null;
	}

	show() {
		this.index = this.index || library.catalog();
		if (!this.panel)
			this.open();
		else
			this.panel.reveal(vscode.ViewColumn.Active);
	}

	open() {
		const media = vscode.Uri.joinPath(this.extensionUri, 'media');
		this.panel = vscode.window.createWebviewPanel('kanso.api', 'API Reference',
			vscode.ViewColumn.Active,
			{ enableScripts: true, localResourceRoots: [media] });
		this.panel.iconPath = vscode.Uri.joinPath(media, 'icon.png');
		const { webview } = this.panel;
		webview.onDidReceiveMessage(message => {
			if (!message || typeof message !== 'object')
				return;
			if (message.ready)
				webview.postMessage(this.index);
			else if (message.command === 'show' && typeof message.name === 'string')
				this.showClass(webview, message.name, message.member);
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
<link rel="stylesheet" href="${file('docs.css')}"><title>API Reference</title></head>
<body><main>
<label for="query">Search classes and methods</label>
<input id="query" type="search" autocomplete="off" spellcheck="false">
<p id="hint" class="quiet">Up and down move through the list. Enter opens. Escape goes back.</p>
<p id="status" class="quiet" aria-live="polite"></p>
<div id="list"></div>
<div id="detail" hidden></div>
</main>
<script nonce="${nonce}" src="${file('docs.js')}"></script></body></html>`;
	}

	/** A class name from the page, and nothing else. */
	showClass(webview, name, member) {
		const body = library.classPage(name);
		if (!body)
			return;
		const focus = typeof member === 'string' && member.length < 80 ? member : '';
		webview.postMessage({ ...body, focus });
	}

	dispose() {
		if (this.panel)
			this.panel.dispose();
	}
}

/** Parameters, return value and where the text comes from. Data is escaped. */
function contribute(markdown, owner, signature) {
	const found = library.lookup(owner, signature);
	const name = /([A-Za-z_]\w*)\s*\(/.exec(signature)?.[1] || '';
	const blocks = library.differences(owner, name).map(one => `On Kanso: ${one.text}`);
	if (found)
		blocks.push(...lines(found, owner));
	for (const block of blocks) {
		markdown.appendMarkdown('\n\n');
		markdown.appendText(block);
	}
}

function lines(found, owner) {
	const blocks = [];
	if (found.summary)
		blocks.push(found.summary);
	for (const param of found.parameters || [])
		blocks.push(`${param.name}: ${param.text}`);
	if (found.returns)
		blocks.push(`Returns: ${found.returns}`);
	if (found.notes)
		blocks.push(found.notes);
	if (found.warnings)
		blocks.push(found.warnings);
	if (found.since)
		blocks.push(`Since: ${found.since}`);
	if (found.see)
		blocks.push(`See: ${found.see}`);
	if (found.place)
		blocks.push(found.place);
	if (found.differs)
		blocks.push("Haiku's signature differs");
	if (library.unreviewed(owner, found))
		blocks.push('Kanso. Nobody has checked this text against the source yet.');
	else if (found.source === 'Haiku' || found.source === 'Kanso')
		blocks.push(found.source);
	return blocks;
}

function register(extensionUri) {
	const page = new Reference(extensionUri);
	return [page,
		vscode.commands.registerCommand('kanso.apiReference', () => page.show())];
}

module.exports = { register, contribute };
