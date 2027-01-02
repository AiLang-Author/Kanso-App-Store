'use strict';
const vscodeApi = acquireVsCodeApi();
const page = document.getElementById('page');

function element(name, className, text) {
	const made = document.createElement(name);
	if (className)
		made.className = className;
	if (text !== undefined)
		made.textContent = text;
	return made;
}

function button(text, message) {
	const made = element('button', '', text);
	made.addEventListener('click', () => vscodeApi.postMessage(message));
	return made;
}

function show(data) {
	page.replaceChildren();
	page.append(element('h1', '', data.title || 'Inspect'));
	if (data.error)
		page.append(element('p', 'fail', data.error));
	if (data.note)
		page.append(element('p', 'reply', data.note));
	for (const window of data.windows || []) {
		const row = element('section', '');
		row.append(element('h2', '', window.title || `Window ${window.index}`));
		row.append(element('p', '', window.frame || ''));
		row.append(button('Views', { command: 'views', index: window.index }));
		if (window.views) {
			const list = element('ul', '');
			for (const view of window.views) {
				const label = [view.title, view.frame].filter(Boolean).join(' ');
				list.append(element('li', '', label || `View ${view.index}`));
			}
			row.append(list);
		}
		page.append(row);
	}
	const send = element('section', '');
	send.append(element('h2', '', 'Message'));
	const input = element('input', '');
	input.value = data.draft || '';
	const pending = element('p', '', data.pending || '');
	const go = element('button', '', data.pending ? 'Send it' : 'Send');
	// Read the field when the button is clicked. The value at draw time is stale.
	go.addEventListener('click', () => vscodeApi.postMessage(
		{ command: 'draft', text: input.value }));
	send.append(input, pending, go);
	page.append(send);
}

window.addEventListener('message', event => show(event.data));
vscodeApi.postMessage({ command: 'ready' });
