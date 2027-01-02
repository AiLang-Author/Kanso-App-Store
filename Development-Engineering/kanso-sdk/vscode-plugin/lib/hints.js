'use strict';
// Warnings about BeAPI code. Finding less is better than a warning that is
// wrong: a rule that failed that test on the App Store is left out.

const fs = require('fs');
const path = require('path');

const SOURCE = /\.(?:cpp|cc|cxx|c|h|hpp|hh)$/;
const SKIP_DIR = new Set(['.git', 'build', 'builds', 'dist', 'out', 'node_modules',
	'work', 'cache', 'objects', '.cache', 'generated']);
const MAX_SOURCE = 600 * 1024;
const MAX_FILES = 4000;
// Not a function, even when it is followed by a brace.
const NOT_FUNCTION = new Set(['if', 'while', 'for', 'switch', 'catch', 'else', 'do',
	'try', 'return', 'new', 'delete', 'sizeof', 'case']);
// Direct base the quick fix should call, most specific first.
const HANDLER_BASES = ['BAlert', 'BDirectWindow', 'BWindow', 'BTextView',
	'BOutlineListView', 'BListView', 'BTextControl', 'BButton', 'BControl',
	'BMenuBar', 'BMenu', 'BBox', 'BScrollView', 'BView', 'BApplication', 'BLooper',
	'BHandler'];
const LAYOUT_CONTROLS = 'B(?:View|Button|TextControl|StringView|CheckBox|RadioButton'
	+ '|Box|MenuBar|MenuField|ListView|OutlineListView|ScrollView|Slider|Spinner'
	+ '|ColorControl|TextView|StatusBar|TabView|SeparatorView|GroupView|GridView'
	+ '|CardView)';
// Methods that belong to a window or a view, not to a string or a list item.
const THREAD_METHODS = ['Invalidate', 'AddChild', 'RemoveChild', 'MakeFocus',
	'SetViewColor', 'SetLowColor', 'SetHighColor', 'SetViewUIColor', 'SetLowUIColor',
	'SetHighUIColor', 'FillRect', 'StrokeRect', 'StrokeLine', 'DrawString',
	'Minimize'];
// A message handed to a control or posted. A bare BMessage is just data.
const DELIVER = new Set(['BMenuItem', 'BMenu', 'BButton', 'BCheckBox', 'BRadioButton',
	'BPictureButton', 'BColorControl', 'BTextControl', 'BSlider', 'BSpinner',
	'BStatusBar', 'SetMessage', 'PostMessage', 'SendMessage', 'BMessageRunner',
	'BInvoker']);
const TOKEN = `([A-Za-z_]\\w*|'(?:\\\\.|[^'\\\\]){1,8}')`;

/** Comments and strings become spaces, so a search can ignore them. */
function mask(text) {
	const chars = [];
	let i = 0;
	while (i < text.length) {
		const c = text[i];
		const next = text[i + 1];
		if (c === '/' && next === '/') {
			while (i < text.length && text[i] !== '\n') {
				chars.push(' ');
				i++;
			}
			continue;
		}
		if (c === '/' && next === '*') {
			chars.push(' ', ' ');
			i += 2;
			while (i < text.length && !(text[i] === '*' && text[i + 1] === '/')) {
				chars.push(text[i] === '\n' ? '\n' : ' ');
				i++;
			}
			if (i < text.length) {
				chars.push(' ', ' ');
				i += 2;
			}
			continue;
		}
		if (c === '"') {
			chars.push(' ');
			i++;
			while (i < text.length && text[i] !== '"' && text[i] !== '\n') {
				if (text[i] === '\\' && i + 1 < text.length && text[i + 1] !== '\n') {
					chars.push(' ', ' ');
					i += 2;
					continue;
				}
				chars.push(' ');
				i++;
			}
			if (i < text.length && text[i] === '"') {
				chars.push(' ');
				i++;
			}
			continue;
		}
		if (c === "'") {
			chars.push("'");
			i++;
			while (i < text.length && text[i] !== "'" && text[i] !== '\n') {
				if (text[i] === '\\' && i + 1 < text.length && text[i + 1] !== '\n') {
					chars.push('\\', text[i + 1]);
					i += 2;
					continue;
				}
				chars.push(text[i]);
				i++;
			}
			if (i < text.length && text[i] === "'") {
				chars.push("'");
				i++;
			}
			continue;
		}
		chars.push(c);
		i++;
	}
	return chars.join('');
}

/** The index of a real `//` comment on this line, or -1. Strings do not count. */
function commentAt(line) {
	for (let i = 0; i < line.length; i++) {
		const c = line[i];
		if (c === '"') {
			i++;
			while (i < line.length && line[i] !== '"')
				i += line[i] === '\\' ? 2 : 1;
			continue;
		}
		if (c === "'") {
			i++;
			while (i < line.length && line[i] !== "'")
				i += line[i] === '\\' ? 2 : 1;
			continue;
		}
		if (c === '/' && line[i + 1] === '/')
			return i;
	}
	return -1;
}

/** Lines a `// kanso-hint: off` covers. A line of its own covers the next one. */
function suppressedLines(text) {
	const lines = text.split('\n');
	const off = new Set();
	for (let i = 0; i < lines.length; i++) {
		const slash = commentAt(lines[i]);
		if (slash < 0 || !/\/\/\s*kanso-hint:\s*off\b/.test(lines[i].slice(slash)))
			continue;
		if (lines[i].slice(0, slash).trim() === '') {
			if (i + 1 < lines.length)
				off.add(i + 1);
		} else {
			off.add(i);
		}
	}
	return off;
}

/** Where each line starts, so an offset can become a line and a column. */
function lineStarts(text) {
	const starts = [0];
	for (let i = 0; i < text.length; i++) {
		if (text[i] === '\n')
			starts.push(i + 1);
	}
	return starts;
}

/** 1-based line and column. `end` is the offset just after the span. */
function position(starts, offset) {
	let lo = 0;
	let hi = starts.length - 1;
	while (lo < hi) {
		const mid = (lo + hi + 1) >> 1;
		if (starts[mid] <= offset)
			lo = mid;
		else
			hi = mid - 1;
	}
	return { line: lo + 1, column: offset - starts[lo] + 1 };
}

/** The span from `offset` to `end` as 1-based lines and columns. */
function place(starts, offset, end) {
	const at = position(starts, offset);
	const to = position(starts, Math.max(offset, end));
	return { line: at.line, column: at.column, endLine: to.line, endColumn: to.column };
}

/** The `)` that matches an `(`, or -1 when the file is unfinished. */
function matchParen(code, open) {
	let depth = 0;
	for (let i = open; i < code.length; i++) {
		if (code[i] === '(')
			depth++;
		else if (code[i] === ')') {
			depth--;
			if (depth === 0)
				return i;
		}
	}
	return -1;
}

/** The `}` that matches a `{`. An unclosed brace runs to the end of the file. */
function matchBrace(code, open) {
	let depth = 0;
	for (let i = open; i < code.length; i++) {
		if (code[i] === '{')
			depth++;
		else if (code[i] === '}') {
			depth--;
			if (depth === 0)
				return i;
		}
	}
	return -1;
}

/** The word that ends just before `index`. */
function wordBefore(code, index) {
	let j = index - 1;
	while (j >= 0 && /\s/.test(code[j]))
		j--;
	if (j < 0 || !/\w/.test(code[j]))
		return '';
	let k = j;
	while (k >= 0 && /\w/.test(code[k]))
		k--;
	return code.slice(k + 1, j + 1);
}

/** The character before the word that ends at `paren`. */
function charBeforeWord(code, paren, name) {
	let k = paren - 1;
	while (k >= 0 && /\s/.test(code[k]))
		k--;
	k -= name.length;
	while (k >= 0 && /\s/.test(code[k]))
		k--;
	return k >= 0 ? code[k] : '';
}

/** True when only a specifier list and a ctor initializer sit between them. */
function signatureTail(code, start, brace) {
	let i = start;
	let sawColon = false;
	while (i < brace) {
		const c = code[i];
		if (/\s/.test(c)) {
			i++;
			continue;
		}
		if (!sawColon && /[A-Za-z]/.test(c)) {
			const word = /^[A-Za-z]\w*/.exec(code.slice(i))[0];
			if (!/^(const|override|final|noexcept|volatile|mutable)$/.test(word))
				return false;
			i += word.length;
			continue;
		}
		if (!sawColon && c === '&') {
			i++;
			continue;
		}
		if (!sawColon && c === ':' && code[i + 1] !== ':') {
			sawColon = true;
			i++;
			continue;
		}
		if (!sawColon)
			return false;
		let depth = 0;
		for (; i < brace; i++) {
			const d = code[i];
			if (d === '(' || d === '[' || d === '{')
				depth++;
			else if (d === ')' || d === ']' || d === '}') {
				if (depth === 0)
					return false;
				depth--;
			} else if (d === ';' && depth === 0)
				return false;
		}
		return depth === 0;
	}
	return true;
}

/** The function whose body opens at this brace, or '' for a class or an if. */
function functionNameBefore(code, brace) {
	const from = Math.max(0, brace - 3000);
	let best = '';
	for (let i = from; i < brace; i++) {
		if (code[i] !== '(')
			continue;
		const name = wordBefore(code, i);
		if (!name || NOT_FUNCTION.has(name))
			continue;
		const pre = charBeforeWord(code, i, name);
		if (pre === ',' || pre === '.' || pre === '>' || pre === '(')
			continue;
		// `: Name(` is a base or a member. `public:` before a method is not.
		if (pre === ':') {
			const colon = charIndexBefore(code, i, name);
			if (code[colon - 1] !== ':') {
				let previous = colon - 1;
				while (previous >= 0 && /\s/.test(code[previous]))
					previous--;
				if (!/\w/.test(code[previous] || ''))
					continue;
			}
		}
		const close = matchParen(code, i);
		if (close < 0 || close > brace)
			continue;
		if (signatureTail(code, close + 1, brace))
			best = name;
	}
	return best;
}

/** Index of the character before the word that ends at `paren`. */
function charIndexBefore(code, paren, name) {
	let k = paren - 1;
	while (k >= 0 && /\s/.test(code[k]))
		k--;
	k -= name.length;
	while (k >= 0 && /\s/.test(code[k]))
		k--;
	return k;
}

/** The function that contains `offset`: its name and its body braces. */
function enclosingFunction(code, offset) {
	let depth = 0;
	for (let i = offset; i >= 0; i--) {
		const c = code[i];
		if (c === '}')
			depth++;
		else if (c === '{') {
			if (depth > 0) {
				depth--;
				continue;
			}
			const name = functionNameBefore(code, i);
			if (name)
				return { name, open: i, close: matchBrace(code, i) };
		}
	}
	return null;
}

/** The `{` that starts the body after this parameter list, or -1. */
function bodyOpen(code, paren) {
	const close = matchParen(code, paren);
	if (close < 0)
		return -1;
	let depth = 0;
	for (let i = close + 1; i < code.length; i++) {
		const c = code[i];
		if (c === '(' || c === '[')
			depth++;
		else if (c === ')' || c === ']') {
			if (depth === 0)
				return -1;
			depth--;
		} else if (c === ';' && depth === 0)
			return -1;
		else if (c === '{' && depth === 0)
			return i;
	}
	return -1;
}

/** True when `index` points at a call (`foo->name` or `foo.name`). */
function isCall(code, index) {
	let j = index - 1;
	while (j >= 0 && /\s/.test(code[j]))
		j--;
	if (code[j] === '.')
		return true;
	return code[j] === '>' && code[j - 1] === '-';
}

/** Four-character message codes are the BeAPI's way to name a message. */
function isFourcc(token) {
	if (!token || token[0] !== "'")
		return false;
	const inner = token.slice(1, -1).replace(/\\./g, 'X');
	return inner.length === 4;
}

/** Names that are message constants, not ordinary variables. */
function isMessageToken(token, constants) {
	if (!token)
		return false;
	if (token[0] === "'")
		return isFourcc(token);
	if (token.startsWith('B_') || constants.has(token))
		return true;
	return /^(?:k[A-Z]|MSG_)/.test(token) || /^[A-Z][A-Z0-9_]{2,}$/.test(token);
}

/** Follow `const uint32` and `#define` until a literal or a dead end. */
function resolve(constants, token, seen = new Set()) {
	if (!token || token[0] === "'" || seen.has(token))
		return token;
	seen.add(token);
	const next = constants.get(token);
	return next ? resolve(constants, next, seen) : token;
}

/** A kit message: the base class handles it, so silence is not a bug. */
function isSystem(constants, token) {
	const value = resolve(constants, token);
	return token.startsWith('B_') || (value && value.startsWith('B_'));
}

/** Every message constant defined in these files. */
function collectConstants(files) {
	const constants = new Map();
	const add = (name, value) => {
		if (name && value && name !== value)
			constants.set(name, value);
	};
	const define = new RegExp(`(?:^|\\n)\\s*#\\s*define\\s+(\\w+)\\s+\\(?\\s*${TOKEN}\\s*\\)?`, 'g');
	const named = new RegExp(`\\bconst\\s+uint32(?:_t)?\\s+(\\w+)\\s*=\\s*\\(?\\s*${TOKEN}\\s*\\)?\\s*;`, 'g');
	const enums = /\benum(?:\s+class)?(?:\s+\w+)?(?:\s*:\s*\w+)?\s*\{([^{}]*)\}/g;
	const enumerated = new RegExp(`(\\w+)\\s*=\\s*${TOKEN}`, 'g');
	for (const file of files) {
		for (const match of file.code.matchAll(define))
			add(match[1], match[2]);
		for (const match of file.code.matchAll(named))
			add(match[1], match[2]);
		for (const match of file.code.matchAll(enums)) {
			for (const one of match[1].matchAll(enumerated))
				add(one[1], one[2]);
		}
	}
	return constants;
}

/** Names and four-character codes that a `case` or a comparison handles. */
function collectHandled(files, constants) {
	const groups = new Map();
	for (const name of constants.keys()) {
		const value = resolve(constants, name);
		if (!groups.has(value))
			groups.set(value, new Set());
		groups.get(value).add(name);
		groups.get(value).add(value);
	}
	const handled = new Set();
	const mark = token => {
		handled.add(token);
		const value = resolve(constants, token);
		handled.add(value);
		for (const group of [groups.get(value), groups.get(token)]) {
			if (group) {
				for (const name of group)
					handled.add(name);
			}
		}
	};
	const cast = '(?:\\(\\s*(?:uint32(?:_t)?|int32(?:_t)?|unsigned|long|int)\\s*\\)\\s*)?';
	const patterns = [
		new RegExp(`\\bcase\\s+${cast}${TOKEN}\\s*:`, 'g'),
		new RegExp(`\\bwhat\\s*==\\s*${cast}${TOKEN}`, 'g'),
		new RegExp(`\\bwhat\\s*!=\\s*${cast}${TOKEN}`, 'g'),
	];
	for (const file of files) {
		for (const pattern of patterns) {
			for (const match of file.code.matchAll(pattern))
				mark(match[1]);
		}
	}
	return handled;
}

/** One warning. The column range is 1-based and the end is exclusive. */
function hintAt(file, start, end, code, message, fix) {
	const spot = place(file.starts, start, end);
	return { file: file.file, ...spot, code, message, fix: fix || null };
}

/** The call that contains `index` as an argument, or ''. */
function enclosingCall(code, index) {
	let depth = 0;
	for (let i = index - 1; i >= 0; i--) {
		const c = code[i];
		if (c === ')')
			depth++;
		else if (c === '(') {
			if (depth === 0)
				return wordBefore(code, i);
			depth--;
		} else if ((c === ';' || c === '{' || c === '}') && depth === 0)
			return '';
	}
	return '';
}

/** True when `name` is passed to PostMessage, SendMessage or SetMessage. */
function isDelivered(code, name) {
	if (!name)
		return false;
	const re = new RegExp(`\\b(?:PostMessage|SendMessage|SetMessage)\\s*\\(\\s*&?\\s*${name}\\b`);
	return re.test(code);
}

/** Messages that are sent and never handled in this set of files. */
function messageHints(file, constants, handled, scope, hints) {
	const seen = new Set();
	const warn = (token, start, end) => {
		// Palette prototypes and disabled items use these as an empty what.
		if (token === "'none'" || token === "'dmmy'" || token === "'null'")
			return;
		if (seen.has(start) || !isMessageToken(token, constants) || isSystem(constants, token))
			return;
		seen.add(start);
		const value = resolve(constants, token);
		if (handled.has(token) || handled.has(value))
			return;
		const where = scope === 'file' ? 'this file' : 'this application';
		const extra = scope === 'file'
			? ' It may be handled in another file, or sent to another application.'
			: ' It may be sent to another application.';
		hints.push(hintAt(file, start, end, 'message-unhandled',
			`Nothing in ${where} handles ${token}.${extra}`));
	};
	const direct = new RegExp(`\\b(?:PostMessage|SendMessage)\\s*\\(\\s*${TOKEN}\\s*[,)]`, 'dg');
	for (const match of file.code.matchAll(direct)) {
		const [start, end] = match.indices[1];
		warn(match[1], start, end);
	}
	const constructed = new RegExp(`\\bnew\\s+BMessage\\s*\\(\\s*${TOKEN}\\s*\\)`, 'dg');
	for (const match of file.code.matchAll(constructed)) {
		const callee = enclosingCall(file.code, match.index);
		if (!DELIVER.has(callee))
			continue;
		const [start, end] = match.indices[1];
		// A menu item that the next line disables never sends its message.
		if (callee === 'BMenuItem'
			&& /SetEnabled\s*\(\s*false\s*\)/.test(file.text.slice(end, end + 220)))
			continue;
		warn(match[1], start, end);
	}
	const delivered = (name, token, start, end, at) => {
		const owner = enclosingFunction(file.code, at);
		const body = owner ? file.code.slice(owner.open, owner.close) : '';
		if (!isDelivered(body, name))
			return;
		warn(token, start, end);
	};
	const named = new RegExp(`\\bBMessage\\s+([A-Za-z_]\\w*)\\s*\\(\\s*${TOKEN}\\s*\\)`, 'dg');
	for (const match of file.code.matchAll(named)) {
		const [start, end] = match.indices[2];
		delivered(match[1], match[2], start, end, start);
	}
	const assigned = new RegExp('\\b([A-Za-z_]\\w*)\\s*=\\s*new\\s+BMessage\\s*\\(\\s*'
		+ `${TOKEN}\\s*\\)`, 'dg');
	for (const match of file.code.matchAll(assigned)) {
		const [start, end] = match.indices[2];
		delivered(match[1], match[2], start, end, start);
	}
	const stamped = new RegExp(`([A-Za-z_]\\w*)\\s*(?:->|\\.)\\s*what\\s*=\\s*${TOKEN}`, 'dg');
	for (const match of file.code.matchAll(stamped)) {
		const [start, end] = match.indices[2];
		delivered(match[1], match[2], start, end, start);
	}
}

/** Bases written on `class Name : ... {`, in the order they are written. */
function directBases(header) {
	const found = [];
	const re = /(?::|,)\s*(?:virtual\s+)?(?:public\s+|protected\s+|private\s+)?(\w+)/g;
	for (const match of header.matchAll(re)) {
		if (!/^(class|struct|final)$/.test(match[1]))
			found.push(match[1]);
	}
	return found;
}

/** The class a method sits inside, for a body that is written in the class. */
function enclosingClass(code, index) {
	let found = '';
	for (const match of code.slice(0, index).matchAll(/\bclass\s+(\w+)\b/g)) {
		const brace = code.indexOf('{', match.index);
		if (brace < 0 || brace > index)
			continue;
		const close = matchBrace(code, brace);
		if (close >= index)
			found = match[1];
	}
	return found;
}

/** The base class a fix should name, or ''. */
function baseClass(className, files) {
	if (!className)
		return '';
	let bases = [];
	const re = new RegExp(`\\bclass\\s+${className}\\b([^{;]*)\\{`);
	for (const file of files) {
		const match = re.exec(file.code);
		if (match) {
			bases = directBases(match[1]);
			break;
		}
	}
	for (const known of HANDLER_BASES) {
		if (bases.includes(known))
			return known;
	}
	return bases[0] || '';
}

/** A simple `default: break;` can gain the base call. Anything else is words only. */
function defaultFix(file, open, close, base, param) {
	if (!base)
		return null;
	const slice = file.text.slice(open, close);
	const lines = [...slice.matchAll(/^[ \t]*default\s*:[ \t]*(?:break\s*;)?[ \t]*$/gm)];
	if (lines.length !== 1)
		return null;
	const start = open + lines[0].index;
	const end = start + lines[0][0].length;
	const indent = /^[ \t]*/.exec(lines[0][0])[0];
	const text = `${indent}default:\n${indent}\t${base}::MessageReceived(${param});\n${indent}\tbreak;`;
	return {
		title: `Call ${base}::MessageReceived`,
		text, start, end,
	};
}

/** True when the declaration just before `index` returns void. */
function returnsVoid(code, index) {
	const before = code.slice(Math.max(0, index - 48), index);
	return /(?:^|[^.\w])void\s*$/.test(before);
}

/** True when `className` directly extends a window, a view or a looper. */
function isHandlerClass(className, files) {
	if (!className)
		return false;
	const re = new RegExp(`\\bclass\\s+${className}\\b([^{;]*)\\{`);
	for (const file of files) {
		const match = re.exec(file.code);
		if (!match)
			continue;
		return directBases(match[1]).some(base => HANDLER_BASES.includes(base));
	}
	return false;
}

/** `MessageReceived` that never calls the base class. */
function baseHints(file, files, hints) {
	const re = /\b(?:(\w+)\s*::\s*)?MessageReceived\s*\(\s*BMessage\s*\*+\s*(\w+)\s*\)/g;
	for (const match of file.code.matchAll(re)) {
		if (isCall(file.code, match.index) || !returnsVoid(file.code, match.index))
			continue;
		const className = match[1] || enclosingClass(file.code, match.index);
		if (!isHandlerClass(className, files))
			continue;
		const paren = file.code.indexOf('(', match.index);
		const open = bodyOpen(file.code, paren);
		if (open < 0)
			continue;
		const close = matchBrace(file.code, open);
		if (close < 0)
			continue;
		const body = file.code.slice(open, close + 1);
		if (/::\s*MessageReceived\s*\(/.test(body))
			continue;
		const param = match[2];
		const base = baseClass(className, files);
		const fix = defaultFix(file, open, close, base, param);
		const message = base
			? `MessageReceived does not call ${base}::MessageReceived. Unknown messages, including default, are lost.`
			: 'MessageReceived does not call the base class. Unknown messages, including default, are lost.';
		if (fix) {
			hints.push(hintAt(file, fix.start, fix.end, 'message-base', message,
				{ title: fix.title, text: fix.text }));
		} else {
			const start = match.index + match[0].lastIndexOf('MessageReceived');
			hints.push(hintAt(file, start, start + 'MessageReceived'.length,
				'message-base', message));
		}
	}
}

/** Grey written as numbers is a theme colour. A picture or a game is not. */
function ownColors(file) {
	const parts = file.split(/[/\\]/);
	if (parts.some(part => /^(games|graphics-design)$/i.test(part)))
		return true;
	return /icon|bitmap|picture|canvas|sprite|palette/i.test(parts.at(-1) || '');
}

/** 3 or 4 colour components, or null when the call is not a literal. */
function colorNumbers(args) {
	let inner = args.trim();
	const made = /^make_color\s*\(([\s\S]*)\)\s*$/.exec(inner);
	if (made)
		inner = made[1];
	else if (/^rgb_color\s*\{/.test(inner) || inner.startsWith('{'))
		inner = inner.replace(/^(?:rgb_color\s*)?\{\s*/, '').replace(/\s*\}$/, '');
	if (/[(){}]/.test(inner))
		return null;
	const parts = inner.split(',');
	if (parts.length < 3 || parts.length > 4)
		return null;
	const nums = [];
	for (const part of parts) {
		const token = part.trim();
		if (!/^(?:0x[0-9a-fA-F]+|\d+)$/.test(token))
			return null;
		nums.push(token.startsWith('0x') ? parseInt(token, 16) : Number(token));
	}
	return nums;
}

/** True when `index` is inside `BeginPicture` and before `EndPicture`. */
function insidePicture(code, index) {
	const owner = enclosingFunction(code, index);
	const slice = code.slice(owner ? owner.open : 0, index);
	const begins = slice.match(/\bBeginPicture\s*\(/g);
	const ends = slice.match(/\bEndPicture\s*\(/g);
	return (begins ? begins.length : 0) > (ends ? ends.length : 0);
}

/** `SetViewColor` with a fixed grey panel, outside pictures and games. */
function colorHints(file, hints) {
	if (ownColors(file.file))
		return;
	const re = /\bSetViewColor\s*\(/g;
	for (const match of file.code.matchAll(re)) {
		const open = match.index + match[0].length - 1;
		const close = matchParen(file.code, open);
		if (close < 0)
			continue;
		const nums = colorNumbers(file.code.slice(open + 1, close));
		if (!nums)
			continue;
		const [red, green, blue] = nums;
		// 216 and 222 are the old panel greys. Other numbers in the store
		// were paper, a picture, or a control with its own colour.
		if (red !== green || green !== blue || (red !== 216 && red !== 222))
			continue;
		if (insidePicture(file.code, match.index))
			continue;
		const owner = enclosingFunction(file.code, match.index);
		if (owner && /draw|paint|render|bitmap|icon|sprite|plot/i.test(owner.name))
			continue;
		hints.push(hintAt(file, match.index, close + 1, 'color-number',
			'This grey is a fixed number, so it ignores the system colours. '
			+ 'Use ui_color() for a panel, a document or a control.',
			{ title: 'Use the panel colour', text: 'SetViewUIColor(B_PANEL_BACKGROUND_COLOR)' }));
	}
}

/** A `BRect` of only 0 and -1 is a placeholder, not a place on screen. */
function placeholderRect(nums) {
	return nums.every(n => n === 0 || n === -1);
}

/** Four literal coordinates, or null. */
function rectNumbers(code, open) {
	const close = matchParen(code, open);
	if (close < 0)
		return null;
	const parts = code.slice(open + 1, close).split(',');
	if (parts.length !== 4)
		return null;
	const nums = [];
	for (const part of parts) {
		const token = part.trim();
		if (!/^-?\d+(?:\.\d+)?f?$/.test(token))
			return null;
		nums.push(parseFloat(token));
	}
	return { nums, end: close + 1 };
}

/** A control built with a pixel rect in a function that also builds a layout. */
function layoutHints(file, hints) {
	const re = new RegExp(`\\bnew\\s+${LAYOUT_CONTROLS}\\s*\\(\\s*BRect\\s*\\(`, 'g');
	for (const match of file.code.matchAll(re)) {
		const open = match.index + match[0].length - 1;
		const rect = rectNumbers(file.code, open);
		if (!rect || placeholderRect(rect.nums))
			continue;
		const owner = enclosingFunction(file.code, match.index);
		if (!owner || owner.close < 0)
			continue;
		const body = file.code.slice(owner.open, owner.close);
		if (!/\bBLayoutBuilder\b|\bSetLayout\s*\(|\bBGroupLayout\b|\bBGridLayout\b|\bBCardLayout\b/.test(body))
			continue;
		const start = match.index + match[0].lastIndexOf('BRect');
		hints.push(hintAt(file, start, rect.end, 'layout-pixels',
			'This control is given a place and size in pixels inside a layout. '
			+ 'Let the layout place it. A window\'s own BRect is the one place a fixed frame belongs.'));
	}
}

/** A lock in the function is enough: the plain case is no lock at all. */
function hasLock(body) {
	return /LockLooper|BAutolock|\bAutoLock\b|\bAutoLocker\b|(?:->|\.)\s*Lock\s*\(/.test(body);
}

/** View and window calls in a body that belongs to another thread. */
function dangerCalls(code, open, close) {
	const body = code.slice(open, close);
	if (hasLock(body))
		return [];
	const re = new RegExp(`(?:->|\\.)\\s*(${THREAD_METHODS.join('|')})\\s*\\(`, 'g');
	const found = [];
	for (const match of body.matchAll(re)) {
		// `this->` is the looper's own thread. Another object is the plain case.
		if (wordBefore(body, match.index) === 'this')
			continue;
		found.push({
			start: open + match.index + match[0].lastIndexOf(match[1]),
			end: open + match.index + match[0].length - 1,
			name: match[1],
		});
	}
	return found;
}

/** The one method a thread entry calls straight through to, if there is just one. */
function forwardedCall(code, open, close) {
	const body = code.slice(open, close);
	const names = [...body.matchAll(/->\s*(\w+)\s*\(/g)].map(match => match[1]);
	const unique = [...new Set(names)];
	return unique.length === 1 ? unique[0] : '';
}

/** Definitions of `Class::name` and of `name` written inside the class. */
function findBodies(files, className, name) {
	const found = [];
	const consider = (file, index) => {
		if (isCall(file.code, index))
			return;
		const paren = file.code.indexOf('(', index);
		const open = bodyOpen(file.code, paren);
		if (open < 0)
			return;
		const close = matchBrace(file.code, open);
		if (close < 0)
			return;
		const qualified = /(\w+)\s*::\s*$/.exec(file.code.slice(Math.max(0, index - 80), index));
		found.push({
			file, open, close,
			className: (qualified && qualified[1]) || className,
		});
	};
	for (const file of files) {
		if (className) {
			const qualified = new RegExp(`\\b${className}\\s*::\\s*${name}\\s*\\(`, 'g');
			for (const match of file.code.matchAll(qualified))
				consider(file, match.index + match[0].lastIndexOf(name));
			const header = new RegExp(`\\bclass\\s+${className}\\b`).exec(file.code);
			if (!header)
				continue;
			const brace = file.code.indexOf('{', header.index);
			if (brace < 0)
				continue;
			const end = matchBrace(file.code, brace);
			if (end < 0)
				continue;
			const inner = new RegExp(`\\b${name}\\s*\\(`, 'g');
			for (const match of file.code.slice(brace, end).matchAll(inner))
				consider(file, brace + match.index);
		} else {
			const free = new RegExp(`\\b${name}\\s*\\(`, 'g');
			for (const match of file.code.matchAll(free))
				consider(file, match.index);
		}
	}
	return found;
}

/** Follow a thread into the function it runs, one forward call deep. */
function checkThread(files, className, name, visited, hints, depth) {
	const key = `${className}::${name}`;
	if (visited.has(key) || depth > 1)
		return;
	visited.add(key);
	for (const body of findBodies(files, className, name)) {
		const dangers = dangerCalls(body.file.code, body.open, body.close);
		if (dangers.length > 0) {
			for (const danger of dangers) {
				hints.push(hintAt(body.file, danger.start, danger.end, 'thread-lock',
					`This calls ${danger.name} from another thread without locking the window. `
					+ 'LockLooper() first, or send a message to the window.'));
			}
			continue;
		}
		if (depth === 0 && !hasLock(body.file.code.slice(body.open, body.close))) {
			const next = forwardedCall(body.file.code, body.open, body.close);
			if (next)
				checkThread(files, body.className, next, visited, hints, depth + 1);
		}
	}
}

/** A spawned function, or a `BLooper` that is not itself the window. */
function threadHints(files, hints) {
	const visited = new Set();
	const spawn = /\bspawn_thread\s*\(\s*&?\s*(?:(\w+)\s*::\s*)?(\w+)\s*,/g;
	for (const file of files) {
		for (const match of file.code.matchAll(spawn))
			checkThread(files, match[1] || '', match[2], visited, hints, 0);
	}
	for (const file of files) {
		for (const match of file.code.matchAll(/\bclass\s+(\w+)([^;{}]*)\{/g)) {
			const bases = directBases(match[2]);
			if (!bases.includes('BLooper'))
				continue;
			if (bases.some(base => /^(?:BWindow|BApplication|BView|BDirectWindow|BAlert)$/.test(base)))
				continue;
			// Depth 1: only the method itself, not a helper it calls.
			checkThread(files, match[1], 'MessageReceived', visited, hints, 1);
		}
	}
}

/** Prepare one file. A broken buffer still produces a code string of equal length. */
function prepare(file, text) {
	const code = mask(text);
	return {
		file, text, code,
		off: suppressedLines(text),
		starts: lineStarts(text),
	};
}

/**
 * Hints for every file. `files` is `{ file, text }`. `scope` is `application`
 * (the whole set) or `file` (this buffer only). The message says which.
 */
function inspect(files, options = {}) {
	if (!Array.isArray(files))
		return [];
	const scope = options.scope === 'file' ? 'file' : 'application';
	const prepared = [];
	for (const one of files) {
		if (!one || typeof one.file !== 'string' || typeof one.text !== 'string')
			continue;
		if (one.text.includes('\0') || one.text.length > MAX_SOURCE)
			continue;
		prepared.push(prepare(one.file, one.text));
	}
	const constants = collectConstants(prepared);
	const handled = collectHandled(prepared, constants);
	const hints = [];
	for (const file of prepared) {
		messageHints(file, constants, handled, scope, hints);
		baseHints(file, prepared, hints);
		colorHints(file, hints);
		layoutHints(file, hints);
	}
	threadHints(prepared, hints);
	const kept = [];
	const seen = new Set();
	for (const one of hints) {
		const key = `${one.file}:${one.line}:${one.column}:${one.code}`;
		if (seen.has(key))
			continue;
		const source = prepared.find(file => file.file === one.file);
		if (source && source.off.has(one.line - 1))
			continue;
		seen.add(key);
		kept.push(one);
	}
	kept.sort((a, b) => a.file.localeCompare(b.file) || a.line - b.line
		|| a.column - b.column || a.code.localeCompare(b.code));
	return kept;
}

/** Every C++ source under a directory. `read`, when set, supplies the text. */
function collectSources(root, read) {
	const files = [];
	const walk = dir => {
		if (files.length >= MAX_FILES)
			return;
		let entries = [];
		try {
			entries = fs.readdirSync(dir, { withFileTypes: true });
		} catch {
			return;
		}
		for (const entry of entries) {
			if (entry.name.startsWith('.') || SKIP_DIR.has(entry.name))
				continue;
			const full = path.join(dir, entry.name);
			if (entry.isDirectory()) {
				walk(full);
				continue;
			}
			if (!entry.isFile() || !SOURCE.test(entry.name))
				continue;
			try {
				if (fs.statSync(full).size > MAX_SOURCE)
					continue;
			} catch {
				continue;
			}
			let text = '';
			try {
				text = read ? read(full) : fs.readFileSync(full, 'utf8');
			} catch {
				continue;
			}
			if (typeof text === 'string')
				files.push({ file: full, text });
		}
	};
	if (typeof root === 'string' && root)
		walk(root);
	return files;
}

/** Hints for a whole application directory. */
function forTree(root) {
	return inspect(collectSources(root), { scope: 'application' });
}

/** The snippet file shipped with the extension. */
function snippetPath() {
	return path.join(__dirname, '..', 'snippets', 'beapi.code-snippets');
}

/** Snippets as `{ name, prefix, description, body }`. */
function snippets() {
	const data = JSON.parse(fs.readFileSync(snippetPath(), 'utf8'));
	return Object.entries(data).map(([name, item]) => ({
		name,
		prefix: item.prefix,
		description: item.description || '',
		body: Array.isArray(item.body) ? item.body.join('\n') : String(item.body || ''),
	}));
}

/** Snippet text with placeholders filled by their defaults, ready to compile. */
function snippetSource(body) {
	return String(body || '')
		.replace(/\$\{(\d+)\|([^{}|]+)(?:\|[^{}]*)?\}/g, '$2')
		.replace(/\$\{\d+:([^{}]*)\}/g, '$1')
		.replace(/\$\d+/g, '');
}

module.exports = {
	inspect, forTree, collectSources, snippets, snippetSource, snippetPath, mask,
};
