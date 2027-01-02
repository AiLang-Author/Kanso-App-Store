'use strict';
const vscodeApi = acquireVsCodeApi();
const query = document.getElementById('query');
const status = document.getElementById('status');
const list = document.getElementById('list');
const detail = document.getElementById('detail');

let index = null;
let choices = [];
let selected = 0;
let showing = false;

function element(name, className, text) {
	const made = document.createElement(name);
	if (className)
		made.className = className;
	if (text)
		made.textContent = text;
	return made;
}

function wordsOf(text) {
	return text.toLowerCase().split(/\s+/).filter(Boolean);
}

function matches(one, words) {
	const hay = `${one.name} ${one.header} ${one.methods.join(' ')} ${one.text}`.toLowerCase();
	return words.every(word => hay.includes(word));
}

function knownClass(name) {
	return index.classes.some(one => one.name === name);
}

function classButton(name, member, label) {
	const made = element('button', 'link', label || name);
	made.addEventListener('click', () => openClass(name, member || ''));
	return made;
}

function openClass(name, member) {
	vscodeApi.postMessage({ command: 'show', name, member });
}

function choiceButton(one, words) {
	const method = one.methods.find(name =>
		words.some(word => name.toLowerCase().includes(word))
		&& !one.name.toLowerCase().includes(words[0] || ''));
	const label = method ? `${one.name}::${method}` : one.name;
	const made = element('button', 'choice', label);
	made.setAttribute('role', 'option');
	made.addEventListener('click', () => openClass(one.name, method || ''));
	return made;
}

function paintSelection() {
	choices.forEach((button, at) => {
		button.setAttribute('aria-selected', at === selected ? 'true' : 'false');
	});
}

function move(delta) {
	if (choices.length === 0)
		return;
	selected = (selected + delta + choices.length) % choices.length;
	paintSelection();
	choices[selected].focus();
}

function showList() {
	showing = false;
	detail.hidden = true;
	detail.replaceChildren();
	list.hidden = false;
	renderList();
	query.focus();
}

/** How far a class name is from what was typed: BSlider before BChannelSlider. */
function distance(one, words) {
	const name = one.name.toLowerCase();
	return name.includes(words[0]) ? name.length : 1000;
}

function renderList() {
	list.replaceChildren();
	choices = [];
	selected = 0;
	const words = wordsOf(query.value);
	if (!index) {
		status.textContent = '';
		return;
	}
	if (words.length === 0) {
		status.textContent = `${index.classes.length} classes`
			+ (index.notice ? `. ${index.notice}` : '');
		for (const kit of index.kits) {
			const group = index.classes.filter(one => one.kit === kit);
			if (group.length === 0)
				continue;
			const block = element('section');
			block.append(element('h2', '', kit));
			const items = element('div');
			for (const one of group) {
				const button = choiceButton(one, []);
				choices.push(button);
				items.append(button);
			}
			block.append(items);
			list.append(block);
		}
		paintSelection();
		return;
	}
	const found = index.classes.filter(one => matches(one, words))
		.sort((a, b) => distance(a, words) - distance(b, words)).slice(0, 80);
	status.textContent = found.length === 1 ? '1 class' : `${found.length} classes`;
	if (found.length === 0) {
		list.append(element('p', '', 'Nothing matches.'));
		return;
	}
	const items = element('div');
	items.setAttribute('role', 'listbox');
	items.setAttribute('aria-label', 'Search results');
	for (const one of found) {
		const button = choiceButton(one, words);
		choices.push(button);
		items.append(button);
	}
	list.append(items);
	paintSelection();
}

function addParagraph(parent, className, text) {
	if (text)
		parent.append(element('p', className, text));
}

function seeLine(text) {
	const line = element('p');
	const match = /([A-Za-z_]\w*)(?:::~?([A-Za-z_]\w*))?/.exec(text);
	line.append(element('span', '', 'See: '));
	if (match && knownClass(match[1]))
		line.append(classButton(match[1], match[2] || '', text));
	else
		line.append(element('span', '', text));
	return line;
}

function memberBlock(member) {
	const block = element('section', 'member');
	block.setAttribute('data-member', member.name);
	const title = element('h3', '', member.name);
	title.tabIndex = -1;
	block.append(title);
	addParagraph(block, 'sig', member.signature);
	if (member.access === 'protected')
		addParagraph(block, 'quiet', 'Protected');
	if (member.kind === 'field')
		addParagraph(block, 'quiet', 'Field');
	for (const text of member.differences || [])
		addParagraph(block, '', `On Kanso: ${text}`);
	if (member.unreviewed)
		addParagraph(block, 'quiet', 'Kanso. Nobody has checked this text against the source yet.');
	else if (member.source === 'Haiku' || member.source === 'Kanso')
		addParagraph(block, 'quiet', member.source);
	if (member.differs)
		addParagraph(block, '', "Haiku's signature differs");
	addParagraph(block, '', member.summary);
	if (member.parameters.length > 0) {
		const items = element('ul');
		for (const param of member.parameters) {
			const row = element('li');
			row.append(element('span', 'place', param.name),
				element('span', '', param.text ? `: ${param.text}` : ''));
			items.append(row);
		}
		block.append(items);
	}
	if (member.returns)
		addParagraph(block, '', `Returns: ${member.returns}`);
	addParagraph(block, '', member.notes);
	addParagraph(block, '', member.warnings);
	if (member.since)
		addParagraph(block, 'quiet', `Since: ${member.since}`);
	if (member.see)
		block.append(seeLine(member.see));
	addParagraph(block, 'quiet', member.place);
	return block;
}

function renderClass(data) {
	showing = true;
	list.hidden = true;
	detail.hidden = false;
	detail.replaceChildren();
	const back = element('button', '', 'All classes');
	back.addEventListener('click', showList);
	detail.append(back);
	const heading = element('h2', '', data.name);
	heading.tabIndex = -1;
	detail.append(heading);
	addParagraph(detail, 'quiet', `${data.kit} · #include <${data.header}>`);
	if (data.source === 'Haiku' || data.source === 'Kanso')
		addParagraph(detail, 'quiet', data.source);
	addParagraph(detail, '', data.summary);
	if (data.bases.length > 0) {
		const line = element('p');
		line.append(element('span', '', 'Inherits '));
		data.bases.forEach((name, at) => {
			if (at > 0)
				line.append(element('span', '', ', '));
			if (knownClass(name))
				line.append(classButton(name, '', name));
			else
				line.append(element('span', '', name));
		});
		detail.append(line);
	}
	if (data.copyright)
		addParagraph(detail, 'quiet', data.copyright);
	detail.append(element('h2', '', 'Members'));
	for (const member of data.members)
		detail.append(memberBlock(member));
	status.textContent = `${data.name}, ${data.members.length} members`;
	const focus = data.focus
		? [...detail.querySelectorAll('[data-member]')]
			.find(node => node.getAttribute('data-member') === data.focus)
		: null;
	if (focus) {
		focus.scrollIntoView();
		focus.querySelector('h3').focus();
	} else
		heading.focus();
}

query.addEventListener('input', () => {
	if (showing)
		showList();
	else
		renderList();
});

query.addEventListener('keydown', event => {
	if (event.key === 'ArrowDown') {
		event.preventDefault();
		if (choices.length > 0) {
			selected = 0;
			paintSelection();
			choices[0].focus();
		}
	} else if (event.key === 'Enter' && choices.length > 0) {
		event.preventDefault();
		choices[selected].click();
	} else if (event.key === 'Escape') {
		if (showing)
			showList();
		else if (query.value) {
			query.value = '';
			renderList();
		}
	}
});

document.addEventListener('keydown', event => {
	if (event.key === 'ArrowDown' && document.activeElement !== query
			&& choices.includes(document.activeElement)) {
		event.preventDefault();
		move(1);
	} else if (event.key === 'ArrowUp' && choices.includes(document.activeElement)) {
		event.preventDefault();
		if (selected === 0)
			query.focus();
		else
			move(-1);
	} else if (event.key === 'Escape' && showing) {
		showList();
	}
});

window.addEventListener('message', event => {
	const data = event.data;
	if (!data || typeof data !== 'object')
		return;
	if (data.kind === 'index') {
		index = data;
		query.focus();
		renderList();
	} else if (data.kind === 'class')
		renderClass(data);
});

vscodeApi.postMessage({ ready: true });
