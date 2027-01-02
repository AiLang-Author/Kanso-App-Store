'use strict';
const vscodeApi = acquireVsCodeApi();
const page = document.getElementById('page');

const WORDS = { pass: 'PASS', fail: 'FAIL', warning: 'WARNING', notrun: 'NOT RUN',
	unsigned: 'NOT SIGNED', running: 'CHECKING', ok: 'OK', missing: 'MISSING',
	optional: 'OPTIONAL' };
const SHAPES = {
	pass: 'M4 8.5 7 11.5 12.5 5', ok: 'M4 8.5 7 11.5 12.5 5',
	fail: 'M5 5 11 11M11 5 5 11', missing: 'M5 5 11 11M11 5 5 11',
	warning: 'M8 4.5v4.5M8 11.4v.2', optional: 'M5 8h6', notrun: 'M5 8h6',
	unsigned: 'M5 8h6', running: 'M8 4.5V8l2.5 1.5',
};

function element(name, className, text) {
	const made = document.createElement(name);
	if (className)
		made.className = className;
	if (text)
		made.textContent = text;
	return made;
}

function icon(status) {
	const space = 'http://www.w3.org/2000/svg';
	const svg = document.createElementNS(space, 'svg');
	svg.setAttribute('viewBox', '0 0 16 16');
	svg.setAttribute('aria-hidden', 'true');
	svg.setAttribute('class', `icon ${status}`);
	const circle = document.createElementNS(space, 'circle');
	circle.setAttribute('cx', '8');
	circle.setAttribute('cy', '8');
	circle.setAttribute('r', '7');
	const line = document.createElementNS(space, 'path');
	line.setAttribute('d', SHAPES[status]);
	svg.append(circle, line);
	return svg;
}

function button(text, command, argument, className) {
	const made = element('button', className || '', text);
	made.addEventListener('click', () =>
		vscodeApi.postMessage({ command, argument }));
	return made;
}

function findingRow(finding) {
	const row = element('li');
	if (finding.open) {
		const place = finding.line ? `${finding.file}:${finding.line}` : finding.file;
		row.append(button(place, 'kanso.openFinding', finding, 'link'), ' ');
	} else if (finding.file) {
		row.append(element('span', 'place', finding.file), ' ');
	}
	row.append(finding.message);
	return row;
}

function row(one) {
	const status = one.status || one.state;
	const made = element('section', `row ${status}`);
	const head = element('div', 'head');
	head.append(icon(status), element('span', 'title', one.title),
		element('span', 'word', WORDS[status]));
	made.append(head);
	const body = element('div', 'body');
	const findings = one.findings || [];
	if (findings.length > 0) {
		const list = element('ul');
		list.append(...findings.slice(0, 50).map(findingRow));
		if (findings.length > 50)
			list.append(element('li', 'quiet', `and ${findings.length - 50} more, in the output`));
		body.append(list);
	}
	for (const text of [one.note, one.detail])
		if (text)
			body.append(element('p', 'quiet', text));
	if (one.fix)
		body.append(element('p', '', one.fix));
	if (one.setting && status !== 'ok')
		body.append(button('Change…', 'kanso.chooseSetting', one.setting, 'link'));
	if (body.childNodes.length > 0)
		made.append(body);
	return made;
}

function render(data) {
	page.replaceChildren();
	page.append(element('h1', '', data.title));
	if (data.subtitle)
		page.append(element('p', 'subtitle', data.subtitle));
	const rows = element('div', 'rows');
	rows.append(...data.rows.map(row));
	if (!data.verdictFirst)
		page.append(rows);
	if (data.verdict) {
		const box = element('div', `verdict ${data.verdict.status}`);
		box.append(element('strong', '', data.verdict.title));
		box.append(element('p', '', data.verdict.text));
		page.append(box);
	}
	if (data.verdictFirst)
		page.append(rows);
	const actions = element('div', 'actions');
	actions.append(...(data.actions || []).map((one, at) =>
		button(one.text, one.command, one.argument, at === 0 ? 'main' : '')));
	page.append(actions);
}

window.addEventListener('message', event => {
	if (event.data && event.data.rows)
		render(event.data);
});
vscodeApi.postMessage({ ready: true });
