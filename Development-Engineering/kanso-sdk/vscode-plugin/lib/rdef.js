'use strict';
// .rdef for the editor. Colours live in syntaxes/. Errors come from kanso-rc.
// This file does not parse the script to decide what is wrong.

const fs = require('fs');
const os = require('os');
const path = require('path');
const zlib = require('zlib');
const { crc32 } = require('./png');
const { run } = require('./run');
const { isFile } = require('./settings');

const FIELDS = {
	app_version: [
		['major', 'uint32'], ['middle', 'uint32'], ['minor', 'uint32'],
		['variety', 'uint32'], ['internal', 'uint32'],
		['short_info', 'string'], ['long_info', 'string'],
	],
	app_flags: [['flags', 'uint32']],
	file_types: [['types', 'message']],
};

const FLAG_VALUES = [
	'B_SINGLE_LAUNCH', 'B_MULTIPLE_LAUNCH', 'B_EXCLUSIVE_LAUNCH',
	'B_BACKGROUND_APP', 'B_ARGV_ONLY',
];

const VARIETY_VALUES = [
	'B_APPV_DEVELOPMENT', 'B_APPV_ALPHA', 'B_APPV_BETA', 'B_APPV_GAMMA',
	'B_APPV_GOLDEN_MASTER', 'B_APPV_FINAL',
];

const MAGIC = [0x6e, 0x63, 0x69, 0x66]; // 'ficn' as kanso-rc writes it
const MAX_ICON = 256 * 1024;
const LIMIT = 20000; // milliseconds for kanso-rc, which takes far less

/** The host kanso-rc the settings point at, or '' when there is not one. */
function rcProgram(settings = {}) {
	const osDir = settings.osDir || '';
	const buildroot = settings.buildrootDir || '';
	const found = [
		path.join(buildroot, 'host/bin/kanso-rc'),
		path.join(osDir, 'build-host-tools/kanso-rc'),
		path.join(osDir, 'build/kanso-rc'),
		'/usr/bin/kanso-rc',
	].find(file => isFile(file));
	return found || '';
}

/** gcc, used the way cmake/kanso-rc-compile.sh preprocesses a script. */
function preprocessor() {
	return ['/usr/bin/gcc', '/usr/bin/cc'].find(file => isFile(file)) || '';
}

/**
 * Compile one script with kanso-rc. `status` is "pass", "fail" or "not run".
 * A missing compiler is "not run", never a pass.
 */
async function check(file, settings = {}, limit = LIMIT) {
	const rc = rcProgram(settings);
	if (!rc)
		return { status: 'not run', problems: [], rc: '', note: 'Not run' };
	const dir = path.dirname(file);
	const work = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-rdef-'));
	try {
		const prepared = await prepare(file, dir, work);
		const output = path.join(work, 'out.rsrc');
		const result = await run(rc, ['--auto-names', '-I', dir, '-o', output, prepared.file],
			{ signal: AbortSignal.timeout(limit) });
		if (result.code < 0)
			return { status: 'not run', problems: [], rc, note: result.stderr.trim() || 'Not run' };
		// Of a header name with a space, all but the last word goes to standard
		// output. Without it the message names the wrong file.
		const lost = /cannot open include/.test(result.stderr) ? result.stdout.trim() : '';
		const problems = problemsFrom(result.stderr, file, prepared.map);
		if (lost && problems.length > 0)
			problems[0].message += ` (${lost})`;
		if (result.code !== 0 && problems.length === 0) {
			const text = (result.stderr || result.stdout || 'kanso-rc failed').trim();
			problems.push({ file, line: 1, message: text.slice(0, 500), severity: 'error' });
		}
		return { status: result.code === 0 ? 'pass' : 'fail', problems, rc, note: '' };
	} finally {
		fs.rmSync(work, { recursive: true, force: true });
	}
}

/** Preprocess like the OS build, and remember which source line each line was. */
async function prepare(file, dir, work) {
	const cc = preprocessor();
	if (!cc)
		return { file, map: null };
	const result = await run(cc, ['-E', '-x', 'c', '-DKANSO_TARGET_PLATFORM_KANSO', '-I', dir, file],
		{ signal: AbortSignal.timeout(LIMIT) });
	if (result.code !== 0)
		return { file, map: null };
	const filtered = dropMarkers(result.stdout);
	const out = path.join(work, 'pre.rdef');
	fs.writeFileSync(out, filtered.text);
	return { file: out, map: filtered.map };
}

/** gcc -E line markers are not rdef. Drop them and keep the original lines. */
function dropMarkers(text) {
	const map = [];
	const out = [];
	let file = '';
	let lineNo = 1;
	for (const line of text.split(/\r?\n/)) {
		const mark = /^#\s+(\d+)\s+"((?:[^"\\]|\\.)*)"/.exec(line);
		if (mark) {
			lineNo = Number(mark[1]);
			file = mark[2].replace(/\\(.)/g, '$1');
			continue;
		}
		out.push(line);
		map.push({ file, line: lineNo });
		lineNo += 1;
	}
	return { text: out.join('\n'), map };
}

/** One kanso-rc diagnostic. The line is the editor line, not the temp file. */
function problemsFrom(stderr, fallback, map) {
	const problems = [];
	for (const line of stderr.split(/\r?\n/)) {
		const compile = /^.+: Error! (.+):(\d+) (.*)$/.exec(line);
		if (compile) {
			const where = mapped(map, Number(compile[2]), compile[1], fallback);
			problems.push({ file: where.file, line: where.line, message: compile[3], severity: 'error' });
			continue;
		}
		const other = /^.+: Error! (.*)$/.exec(line);
		if (other) {
			const missing = /^(.*) not found$/.exec(other[1]);
			problems.push({
				file: missing ? missing[1] : fallback, line: 1,
				message: other[1], severity: 'error',
			});
			continue;
		}
		const warning = /^.+: Warning! (.*)$/.exec(line);
		if (warning)
			problems.push({ file: fallback, line: 1, message: warning[1], severity: 'warning' });
	}
	return problems;
}

/** A preprocessed line, back on the file the person has open. */
function mapped(map, line, reported, fallback) {
	const fromMap = map && line >= 1 ? map[line - 1] : null;
	const place = fromMap && fromMap.file ? fromMap : { file: reported, line };
	if (!place.file || place.file.startsWith('<') || place.file.startsWith('/usr/'))
		return { file: fallback, line: 1 };
	return { file: place.file, line: Math.max(1, place.line || 1) };
}

/**
 * Attribute names for app_version, app_flags and file_types, and the values
 * rc itself defines for a flag or a variety. `from` is where the word starts.
 */
function complete(text, offset) {
	const ctx = contextAt(text, offset);
	if (!ctx.resource)
		return { items: [], from: offset };
	let items = [];
	if (ctx.slot === 'attribute') {
		const quoted = ctx.via === 'message';
		items = FIELDS[ctx.resource].map(([name, type]) => ({
			label: quoted ? `"${name}"` : name, detail: type,
		}));
	} else if (ctx.slot === 'value' && ctx.resource === 'app_flags') {
		items = FLAG_VALUES.map(name => ({ label: name, detail: 'app_flags' }));
	} else if (ctx.slot === 'value' && ctx.field === 'variety') {
		items = VARIETY_VALUES.map(name => ({ label: name, detail: 'variety' }));
	}
	const prefix = ctx.partial;
	items = items.filter(item => bare(item.label).startsWith(prefix));
	return { items, from: ctx.from };
}

function bare(label) {
	return label.startsWith('"') ? label.slice(1) : label;
}

/** What the cursor is filling in, from the tokens before it. */
function contextAt(text, offset) {
	const tokens = tokenize(text, offset);
	let partial = '';
	let from = offset;
	const last = tokens[tokens.length - 1];
	if (last && last.end === offset && (last.kind === 'ident' || last.kind === 'string')) {
		partial = last.text;
		from = last.start;
		tokens.pop();
	}
	const walked = walk(tokens);
	return { ...walked, partial, from };
}

function walk(tokens) {
	let depth = 0;
	let slot = 'none';
	let field = '';
	let via = '';
	let resource = '';
	const stack = [];
	let i = 0;
	while (i < tokens.length) {
		const token = tokens[i];
		if (token.kind === 'ident' && token.text === 'resource' && depth === 0) {
			i += 1;
			if (tokens[i] && tokens[i].text === '(') {
				let nested = 0;
				for (; i < tokens.length; i++) {
					if (tokens[i].text === '(')
						nested += 1;
					else if (tokens[i].text === ')') {
						nested -= 1;
						if (nested === 0) {
							i += 1;
							break;
						}
					}
				}
			}
			const name = tokens[i] && tokens[i].kind === 'ident' ? tokens[i].text : '';
			if (name)
				i += 1;
			let headerVia = '';
			if (tokens[i] && (tokens[i].text === 'message' || tokens[i].text === 'array')) {
				headerVia = tokens[i].text;
				i += 1;
			}
			if (tokens[i] && tokens[i].text === '{') {
				stack.push({ name, via: headerVia });
				depth += 1;
				slot = 'attribute';
				field = '';
				i += 1;
				continue;
			}
			slot = 'value';
			field = '';
			resource = FIELDS[name] ? name : '';
			via = headerVia;
			while (i < tokens.length && tokens[i].text !== ';')
				i += 1;
			if (i < tokens.length && tokens[i].text === ';') {
				slot = 'none';
				resource = '';
				i += 1;
			}
			continue;
		}
		if (token.text === '{') {
			stack.push({ name: '', via: '' });
			depth += 1;
			i += 1;
			continue;
		}
		if (token.text === '}') {
			stack.pop();
			depth -= 1;
			const open = named(stack);
			slot = open ? 'attribute' : 'none';
			field = '';
			i += 1;
			continue;
		}
		const open = named(stack);
		if (open) {
			if (token.text === ',') {
				slot = 'attribute';
				field = '';
			} else if (token.text === '=') {
				slot = 'value';
				const prev = tokens[i - 1];
				field = prev && prev.kind === 'ident' ? prev.text : field;
			} else if ('|&^+-*/%'.includes(token.text)) {
				slot = 'value';
			}
		}
		i += 1;
	}
	const open = named(stack);
	if (open)
		return { resource: open.name, via: open.via, slot, field };
	if (resource && slot === 'value')
		return { resource, via, slot, field };
	return { resource: '', via: '', slot: 'none', field: '' };
}

function named(stack) {
	for (let i = stack.length - 1; i >= 0; i--) {
		if (stack[i].name && FIELDS[stack[i].name])
			return stack[i];
	}
	return null;
}

/** Tokens up to `offset`. A word still being typed ends at the cursor. */
function tokenize(text, offset) {
	const tokens = [];
	let i = 0;
	let bol = true;
	while (i < offset) {
		const ch = text[i];
		if (ch === '\n') {
			bol = true;
			i += 1;
			continue;
		}
		if (ch === ' ' || ch === '\t' || ch === '\r' || ch === '\f') {
			i += 1;
			continue;
		}
		if (bol && ch === '#' && isDirective(text, i)) {
			while (i < offset && text[i] !== '\n')
				i += 1;
			continue;
		}
		bol = false;
		if (text.startsWith('//', i)) {
			while (i < offset && text[i] !== '\n')
				i += 1;
			continue;
		}
		if (text.startsWith('/*', i)) {
			const end = text.indexOf('*/', i + 2);
			i = end < 0 || end >= offset ? offset : end + 2;
			continue;
		}
		if (text.startsWith('$"', i)) {
			i = skipRaw(text, i, offset);
			continue;
		}
		if (ch === '"') {
			tokens.push(readString(text, i, offset));
			i = tokens[tokens.length - 1].end;
			continue;
		}
		if (ch === "'" && i + 5 < text.length && text[i + 5] === "'") {
			i += 6;
			continue;
		}
		if (/[A-Za-z_]/.test(ch)) {
			let j = i + 1;
			while (j < offset && /[A-Za-z0-9_]/.test(text[j]))
				j += 1;
			tokens.push({ kind: 'ident', text: text.slice(i, j), start: i, end: j });
			i = j;
			continue;
		}
		if (/[0-9.]/.test(ch)) {
			let j = i + 1;
			while (j < offset && /[0-9A-Fa-fxXeE.+-]/.test(text[j]))
				j += 1;
			tokens.push({ kind: 'number', text: text.slice(i, j), start: i, end: j });
			i = j;
			continue;
		}
		tokens.push({ kind: 'punct', text: ch, start: i, end: i + 1 });
		i += 1;
	}
	return tokens;
}

function isDirective(text, i) {
	return /^#(if|else|endif|elif|include|define|undef|ifdef|ifndef)\b/.test(text.slice(i, i + 16));
}

function skipRaw(text, i, offset) {
	while (i < offset && text.startsWith('$"', i)) {
		i += 2;
		while (i < offset && text[i] !== '"')
			i += 1;
		if (i < offset && text[i] === '"')
			i += 1;
		let j = i;
		while (j < offset && /[\s]/.test(text[j]))
			j += 1;
		if (text.startsWith('$"', j))
			i = j;
		else
			break;
	}
	return i;
}

function readString(text, i, offset) {
	let j = i + 1;
	let body = '';
	while (j < offset) {
		if (text[j] === '\\' && j + 1 < offset) {
			body += text[j + 1];
			j += 2;
			continue;
		}
		if (text[j] === '"')
			return { kind: 'string', text: body, start: i, end: j + 1 };
		body += text[j];
		j += 1;
	}
	return { kind: 'string', text: body, start: i, end: offset };
}

/** HVIF blobs (`$"6E636966…"`) with the span a hover can use. */
function iconsIn(text) {
	const found = [];
	for (const blob of rawBlobs(text)) {
		const bytes = hexBytes(blob.hex);
		if (!bytes || !isHvif(bytes))
			continue;
		found.push({
			from: headerFrom(text, blob.start), to: blob.end, bytes,
			line: text.slice(0, blob.start).split('\n').length,
		});
	}
	return found;
}

function rawBlobs(text) {
	const blobs = [];
	let i = 0;
	while (i < text.length) {
		if (text.startsWith('//', i)) {
			const nl = text.indexOf('\n', i);
			i = nl < 0 ? text.length : nl + 1;
			continue;
		}
		if (text.startsWith('/*', i)) {
			const end = text.indexOf('*/', i + 2);
			i = end < 0 ? text.length : end + 2;
			continue;
		}
		if (text[i] === '"') {
			i += 1;
			while (i < text.length && text[i] !== '"') {
				if (text[i] === '\\')
					i += 1;
				i += 1;
			}
			i += 1;
			continue;
		}
		if (text.startsWith('$"', i)) {
			const start = i;
			let hex = '';
			while (text.startsWith('$"', i)) {
				const endq = text.indexOf('"', i + 2);
				if (endq < 0) {
					i = text.length;
					break;
				}
				hex += text.slice(i + 2, endq);
				i = endq + 1;
				const ws = /^\s+/.exec(text.slice(i));
				if (ws && text.startsWith('$"', i + ws[0].length))
					i += ws[0].length;
				else
					break;
			}
			blobs.push({ start, end: i, hex });
			continue;
		}
		i += 1;
	}
	return blobs;
}

function headerFrom(text, start) {
	const from = Math.max(0, start - 500);
	const window = text.slice(from, start);
	const at = Math.max(window.lastIndexOf('resource'), window.lastIndexOf("#'"));
	return at < 0 ? start : from + at;
}

function hexBytes(hex) {
	if (hex.length % 2 !== 0 || /[^0-9A-Fa-f]/.test(hex))
		return null;
	return Buffer.from(hex, 'hex');
}

function isHvif(bytes) {
	return bytes.length >= 4 && MAGIC.every((byte, i) => bytes[i] === byte);
}

/**
 * Draw one HVIF icon. `drawn` means the flat-icon reader accepted it and the
 * picture has ink. The reader follows FlatIconImporter in Kanso OS.
 */
function drawIcon(bytes, size = 64) {
	const empty = { parsed: false, drawn: false, error: '', png: null, rgba: null,
		width: size, height: size, shapes: 0, paths: 0, styles: 0, opaque: 0, visible: 0 };
	if (!bytes || !isHvif(bytes))
		return { ...empty, error: 'not an HVIF icon' };
	if (bytes.length > MAX_ICON)
		return { ...empty, error: 'icon is larger than 256 KiB' };
	let icon;
	try {
		icon = parseHvif(bytes);
	} catch (error) {
		return { ...empty, error: error.message };
	}
	if (!icon.ok)
		return { ...empty, error: icon.error, shapes: icon.shapes, paths: icon.paths, styles: icon.styles };
	const picture = rasterize(icon, size);
	const drawn = picture.opaque > 0;
	return {
		parsed: true, drawn, error: drawn ? '' : 'nothing was drawn',
		png: rgbaPng(size, size, picture.rgba), rgba: picture.rgba,
		width: size, height: size, shapes: icon.shapes.length,
		paths: icon.paths.length, styles: icon.styles.length,
		opaque: picture.opaque, visible: picture.visible,
	};
}

/** Read one icon. An older writer stored one extra byte on a stroke. */
function parseHvif(bytes) {
	try {
		return readIcon(bytes, false);
	} catch (error) {
		let again;
		try {
			again = readIcon(bytes, true);
		} catch {
			throw error;
		}
		if (again.consumed < bytes.length - 1)
			throw error;
		return again;
	}
}

/** One pass over the flat-icon sections. `strokeExtra` reads the old shorten byte. */
function readIcon(bytes, strokeExtra) {
	const reader = new Reader(bytes);
	reader.expect(reader.u32() === 0x6669636e, 'bad magic');
	const styles = readStyles(reader);
	const paths = readPaths(reader);
	const shapes = readShapes(reader, styles.length, paths.length, strokeExtra);
	return { ok: true, error: '', styles, paths, shapes, consumed: reader.i };
}

function readStyles(reader) {
	const count = reader.need(reader.u8(), 'styles');
	const styles = [];
	for (let i = 0; i < count; i++) {
		const kind = reader.need(reader.u8(), 'style');
		if (kind === 1)
			styles.push({ kind: 'solid', color: readColor(reader, true, false) });
		else if (kind === 3)
			styles.push({ kind: 'solid', color: readColor(reader, false, false) });
		else if (kind === 4)
			styles.push({ kind: 'solid', color: readColor(reader, true, true) });
		else if (kind === 5)
			styles.push({ kind: 'solid', color: readColor(reader, false, true) });
		else if (kind === 2)
			styles.push(readGradient(reader));
		else
			reader.skip(reader.need(reader.u16(), 'style tag'));
	}
	return styles;
}

function readColor(reader, alpha, gray) {
	if (gray) {
		const red = reader.need(reader.u8(), 'gray');
		const a = alpha ? reader.need(reader.u8(), 'alpha') : 255;
		return [red, red, red, a];
	}
	if (alpha)
		return reader.need(reader.rgba(), 'color');
	return [reader.need(reader.u8(), 'red'), reader.need(reader.u8(), 'green'),
		reader.need(reader.u8(), 'blue'), 255];
}

function readGradient(reader) {
	const type = reader.need(reader.u8(), 'gradient');
	const flags = reader.need(reader.u8(), 'gradient flags');
	const stops = reader.need(reader.u8(), 'stops');
	const matrix = flags & 2 ? readMatrix24(reader) : identity();
	const alpha = (flags & 4) === 0;
	const gray = (flags & 16) !== 0;
	const colors = [];
	for (let i = 0; i < stops; i++) {
		const at = reader.need(reader.u8(), 'stop') / 255;
		colors.push({ at, color: readColor(reader, alpha, gray) });
	}
	colors.sort((a, b) => a.at - b.at);
	return { kind: 'gradient', type, matrix, stops: colors };
}

function readPaths(reader) {
	const count = reader.need(reader.u8(), 'paths');
	const paths = [];
	for (let i = 0; i < count; i++) {
		const flags = reader.need(reader.u8(), 'path flags');
		const points = reader.need(reader.u8(), 'points');
		let made;
		if (flags & 8)
			made = readPlain(reader, points, false);
		else if (flags & 4)
			made = readCommands(reader, points);
		else
			made = readPlain(reader, points, true);
		paths.push({ points: made, closed: (flags & 2) !== 0 });
	}
	return paths;
}

function readPlain(reader, count, curves) {
	const points = [];
	for (let i = 0; i < count; i++) {
		const x = reader.coord();
		const y = reader.coord();
		if (!curves) {
			points.push({ x, y, ix: x, iy: y, ox: x, oy: y });
			continue;
		}
		points.push({
			x, y, ix: reader.coord(), iy: reader.coord(), ox: reader.coord(), oy: reader.coord(),
		});
	}
	return points;
}

function readCommands(reader, count) {
	const size = (count + 3) >> 2;
	const packed = [];
	for (let i = 0; i < size; i++)
		packed.push(reader.need(reader.u8(), 'commands'));
	const points = [];
	let last = { x: 0, y: 0 };
	let pos = 0;
	let index = 0;
	let byte = 0;
	for (let i = 0; i < count; i++) {
		if (pos === 0)
			byte = packed[index++];
		const command = (byte >> pos) & 3;
		pos += 2;
		if (pos === 8)
			pos = 0;
		let point;
		if (command === 0)
			point = corner(reader.coord(), last.y);
		else if (command === 1)
			point = corner(last.x, reader.coord());
		else if (command === 2)
			point = corner(reader.coord(), reader.coord());
		else {
			point = {
				x: reader.coord(), y: reader.coord(),
				ix: reader.coord(), iy: reader.coord(), ox: reader.coord(), oy: reader.coord(),
			};
		}
		points.push(point);
		last = point;
	}
	return points;
}

function corner(x, y) {
	return { x, y, ix: x, iy: y, ox: x, oy: y };
}

function readShapes(reader, styleCount, pathCount, strokeExtra) {
	const count = reader.need(reader.u8(), 'shapes');
	const shapes = [];
	for (let i = 0; i < count; i++) {
		const kind = reader.need(reader.u8(), 'shape');
		if (kind !== 10) {
			reader.skip(reader.need(reader.u16(), 'shape tag'));
			continue;
		}
		const style = reader.need(reader.u8(), 'style index');
		reader.expect(style < styleCount, 'shape references a missing style');
		const used = reader.need(reader.u8(), 'path count');
		const paths = [];
		for (let p = 0; p < used; p++) {
			const index = reader.need(reader.u8(), 'path index');
			if (index < pathCount)
				paths.push(index);
		}
		const flags = reader.need(reader.u8(), 'shape flags');
		let matrix = identity();
		if (flags & 2)
			matrix = readMatrix24(reader);
		else if (flags & 32)
			matrix = translate(reader.coord(), reader.coord());
		let minScale = 0;
		let maxScale = 4;
		if (flags & 8) {
			minScale = reader.need(reader.u8(), 'lod') / 63.75;
			maxScale = reader.need(reader.u8(), 'lod') / 63.75;
		}
		const transformers = [];
		if (flags & 16) {
			const n = reader.need(reader.u8(), 'transformers');
			for (let t = 0; t < n; t++)
				transformers.push(readTransformer(reader, strokeExtra));
		}
		shapes.push({
			style, paths, matrix, minScale, maxScale, hinting: (flags & 4) !== 0, transformers,
		});
	}
	return shapes;
}

function readTransformer(reader, strokeExtra) {
	const kind = reader.need(reader.u8(), 'transformer');
	if (kind === 20) {
		const m = [];
		for (let i = 0; i < 6; i++)
			m.push(reader.f32());
		return { kind: 'affine', matrix: fromArray(m) };
	}
	if (kind === 22) {
		const m = [];
		for (let i = 0; i < 9; i++)
			m.push(reader.f24());
		return { kind: 'perspective', m };
	}
	if (kind === 21 || kind === 23) {
		const width = reader.need(reader.u8(), 'width') - 128;
		const options = reader.need(reader.u8(), 'join');
		reader.need(reader.u8(), 'miter');
		if (kind === 23 && strokeExtra)
			reader.need(reader.u8(), 'shorten');
		return {
			kind: kind === 23 ? 'stroke' : 'contour', width,
			join: kind === 23 ? options & 15 : options, cap: kind === 23 ? options >> 4 : 0,
		};
	}
	reader.skip(reader.need(reader.u16(), 'transformer tag'));
	return { kind: 'skip' };
}

class Reader {
	constructor(bytes) {
		this.bytes = bytes;
		this.i = 4; // magic already checked by the caller through u32 from 0
		this.i = 0;
	}

	need(value, what) {
		if (value === null || value === undefined)
			throw new Error(`truncated HVIF (${what})`);
		return value;
	}

	expect(ok, what) {
		if (!ok)
			throw new Error(what);
	}

	u8() {
		if (this.i >= this.bytes.length)
			return null;
		return this.bytes[this.i++];
	}

	u16() {
		const a = this.u8();
		const b = this.u8();
		if (b === null)
			return null;
		return a | (b << 8);
	}

	u32() {
		const a = this.u8();
		const b = this.u8();
		const c = this.u8();
		const d = this.u8();
		if (d === null)
			return null;
		return (a | (b << 8) | (c << 16) | (d << 24)) >>> 0;
	}

	rgba() {
		const red = this.u8();
		const green = this.u8();
		const blue = this.u8();
		const alpha = this.u8();
		if (alpha === null)
			return null;
		return [red, green, blue, alpha];
	}

	f32() {
		if (this.i + 4 > this.bytes.length)
			throw new Error('truncated HVIF (float)');
		const value = this.bytes.readFloatLE(this.i);
		this.i += 4;
		return value;
	}

	/** 7-bit coord is value-32. 15-bit coord is value/102-128. */
	coord() {
		const first = this.need(this.u8(), 'coord');
		if ((first & 128) === 0)
			return first - 32;
		const low = this.need(this.u8(), 'coord');
		return ((first & 127) * 256 + low) / 102 - 128;
	}

	/** 1 sign bit, 6 exponent bits, 17 mantissa bits. */
	f24() {
		const a = this.need(this.u8(), 'float');
		const b = this.need(this.u8(), 'float');
		const c = this.need(this.u8(), 'float');
		const packed = (a << 16) | (b << 8) | c;
		if (packed === 0)
			return 0;
		const sign = (packed & 0x800000) >> 23;
		const exponent = ((packed & 0x7e0000) >> 17) - 32;
		const mantissa = (packed & 0x01ffff) << 6;
		const bits = ((sign << 31) | ((exponent + 127) << 23) | mantissa) >>> 0;
		const made = Buffer.alloc(4);
		made.writeUInt32LE(bits);
		return made.readFloatLE(0);
	}

	skip(count) {
		if (this.i + count > this.bytes.length)
			throw new Error('truncated HVIF (skip)');
		this.i += count;
	}
}

function identity() {
	return { sx: 1, shy: 0, shx: 0, sy: 1, tx: 0, ty: 0 };
}

function translate(x, y) {
	return { sx: 1, shy: 0, shx: 0, sy: 1, tx: x, ty: y };
}

function fromArray(m) {
	return { sx: m[0], shy: m[1], shx: m[2], sy: m[3], tx: m[4], ty: m[5] };
}

function readMatrix24(reader) {
	const m = [];
	for (let i = 0; i < 6; i++)
		m.push(reader.f24());
	return fromArray(m);
}

/** Scale is applied after the shape matrix, as IconRenderer does. */
function scaled(matrix, scale) {
	return {
		sx: matrix.sx * scale, shy: matrix.shy * scale, shx: matrix.shx * scale,
		sy: matrix.sy * scale, tx: matrix.tx * scale, ty: matrix.ty * scale,
	};
}

function applyAffine(m, x, y) {
	return [m.sx * x + m.shx * y + m.tx, m.shy * x + m.sy * y + m.ty];
}

function invertAffine(m, x, y) {
	const det = m.sx * m.sy - m.shx * m.shy;
	if (Math.abs(det) < 1e-12)
		return [x, y];
	const dx = x - m.tx;
	const dy = y - m.ty;
	return [(m.sy * dx - m.shx * dy) / det, (m.sx * dy - m.shy * dx) / det];
}

function applyPerspective(m, x, y) {
	const den = x * m[2] + y * m[5] + m[8];
	if (Math.abs(den) < 1e-12)
		return [x, y];
	const k = 1 / den;
	return [k * (x * m[0] + y * m[3] + m[6]), k * (x * m[1] + y * m[4] + m[7])];
}

function rasterize(icon, size) {
	const scale = size / 64;
	const rgba = Buffer.alloc(size * size * 4);
	let opaque = 0;
	let visible = 0;
	for (const shape of icon.shapes) {
		if (scale < shape.minScale || (scale > shape.maxScale && shape.maxScale < 4))
			continue;
		const style = icon.styles[shape.style];
		if (!style)
			continue;
		const rings = shapeRings(shape, icon.paths, scale);
		if (rings.length === 0)
			continue;
		visible += 1;
		opaque += paint(rgba, size, rings, style, scaled(shape.matrix, scale));
	}
	return { rgba, opaque, visible };
}

function shapeRings(shape, paths, scale) {
	const stroke = shape.transformers.some(one => one.kind === 'stroke' || one.kind === 'contour');
	const matrix = scaled(shape.matrix, scale);
	const rings = [];
	for (const index of shape.paths) {
		const path = paths[index];
		if (!path)
			continue;
		let curves = path.points.map(point => ({ ...point }));
		let polys = null;
		const closed = path.closed || !stroke;
		for (const transformer of shape.transformers) {
			if (transformer.kind === 'affine') {
				curves = curves.map(point => mapCurve(point, p => applyAffine(transformer.matrix, p[0], p[1])));
				if (polys)
					polys = polys.map(ring => ring.map(p => applyAffine(transformer.matrix, p[0], p[1])));
			} else if (transformer.kind === 'perspective') {
				curves = curves.map(point => mapCurve(point, p => applyPerspective(transformer.m, p[0], p[1])));
				if (polys)
					polys = polys.map(ring => ring.map(p => applyPerspective(transformer.m, p[0], p[1])));
			} else if (transformer.kind === 'stroke' || transformer.kind === 'contour') {
				if (!polys)
					polys = [flatten(curves, closed)];
				const next = [];
				for (const ring of polys)
					next.push(...ribbon(ring, transformer.width, path.closed));
				polys = next;
			}
		}
		if (!polys)
			polys = [flatten(curves, closed)];
		for (const ring of polys) {
			if (ring.length >= 3)
				rings.push(ring.map(p => applyAffine(matrix, p[0], p[1])));
		}
	}
	return rings;
}

function mapCurve(point, fn) {
	const p = fn([point.x, point.y]);
	const i = fn([point.ix, point.iy]);
	const o = fn([point.ox, point.oy]);
	return { x: p[0], y: p[1], ix: i[0], iy: i[1], ox: o[0], oy: o[1] };
}

/** Cubic segments become lines. Eight splits is the bound. */
function flatten(points, closed) {
	if (points.length === 0)
		return [];
	const out = [[points[0].x, points[0].y]];
	const n = points.length;
	const segments = closed ? n : n - 1;
	for (let i = 0; i < segments; i++) {
		const a = points[i];
		const b = points[(i + 1) % n];
		cubic(out, a.x, a.y, a.ox, a.oy, b.ix, b.iy, b.x, b.y, 0);
	}
	return out;
}

function cubic(out, x0, y0, x1, y1, x2, y2, x3, y3, depth) {
	if (depth >= 8 || flatEnough(x0, y0, x1, y1, x2, y2, x3, y3)) {
		out.push([x3, y3]);
		return;
	}
	const x01 = (x0 + x1) / 2;
	const y01 = (y0 + y1) / 2;
	const x12 = (x1 + x2) / 2;
	const y12 = (y1 + y2) / 2;
	const x23 = (x2 + x3) / 2;
	const y23 = (y2 + y3) / 2;
	const x012 = (x01 + x12) / 2;
	const y012 = (y01 + y12) / 2;
	const x123 = (x12 + x23) / 2;
	const y123 = (y12 + y23) / 2;
	const x0123 = (x012 + x123) / 2;
	const y0123 = (y012 + y123) / 2;
	cubic(out, x0, y0, x01, y01, x012, y012, x0123, y0123, depth + 1);
	cubic(out, x0123, y0123, x123, y123, x23, y23, x3, y3, depth + 1);
}

function flatEnough(x0, y0, x1, y1, x2, y2, x3, y3) {
	const dx = x3 - x0;
	const dy = y3 - y0;
	const len = Math.hypot(dx, dy) || 1;
	const d1 = Math.abs(dx * (y1 - y0) - dy * (x1 - x0)) / len;
	const d2 = Math.abs(dx * (y2 - y0) - dy * (x2 - x0)) / len;
	return d1 < 0.25 && d2 < 0.25;
}

/** A stroke or contour as a filled ribbon around the line. */
function ribbon(points, width, closed) {
	const radius = Math.abs(width) / 2;
	if (radius < 0.05 || points.length < 2)
		return [];
	const n = points.length;
	const left = [];
	const right = [];
	for (let i = 0; i < n; i++) {
		const prev = points[closed ? (i - 1 + n) % n : Math.max(0, i - 1)];
		const next = points[closed ? (i + 1) % n : Math.min(n - 1, i + 1)];
		let dx = next[0] - prev[0];
		let dy = next[1] - prev[1];
		const len = Math.hypot(dx, dy) || 1;
		dx /= len;
		dy /= len;
		left.push([points[i][0] - dy * radius, points[i][1] + dx * radius]);
		right.push([points[i][0] + dy * radius, points[i][1] - dx * radius]);
	}
	if (closed)
		return [left, right.slice().reverse()];
	return [left.concat(right.slice().reverse())];
}

function paint(rgba, size, rings, style, pixelMatrix) {
	let minX = size;
	let minY = size;
	let maxX = 0;
	let maxY = 0;
	for (const ring of rings) {
		for (const p of ring) {
			minX = Math.min(minX, p[0]);
			minY = Math.min(minY, p[1]);
			maxX = Math.max(maxX, p[0]);
			maxY = Math.max(maxY, p[1]);
		}
	}
	const x0 = Math.max(0, Math.floor(minX));
	const y0 = Math.max(0, Math.floor(minY));
	const x1 = Math.min(size, Math.ceil(maxX));
	const y1 = Math.min(size, Math.ceil(maxY));
	let painted = 0;
	for (let y = y0; y < y1; y++) {
		for (let x = x0; x < x1; x++) {
			if (winding(x + 0.5, y + 0.5, rings) === 0)
				continue;
			const color = colorAt(style, pixelMatrix, x + 0.5, y + 0.5);
			const at = (y * size + x) * 4;
			if (blend(rgba, at, color))
				painted += 1;
		}
	}
	return painted;
}

function winding(x, y, rings) {
	let wind = 0;
	for (const ring of rings) {
		for (let i = 0, n = ring.length; i < n; i++) {
			const [x0, y0] = ring[i];
			const [x1, y1] = ring[(i + 1) % n];
			if (y0 <= y) {
				if (y1 > y && side(x0, y0, x1, y1, x, y) > 0)
					wind += 1;
			} else if (y1 <= y && side(x0, y0, x1, y1, x, y) < 0) {
				wind -= 1;
			}
		}
	}
	return wind;
}

function side(x0, y0, x1, y1, x, y) {
	return (x1 - x0) * (y - y0) - (x - x0) * (y1 - y0);
}

function colorAt(style, pixelMatrix, px, py) {
	if (style.kind === 'solid')
		return style.color;
	let [x, y] = invertAffine(pixelMatrix, px, py);
	[x, y] = invertAffine(style.matrix, x, y);
	return sampleStops(style.stops, gradientT(style.type, x, y));
}

/** Gradient parameter in the same space IconRenderer uses. 0 is the start. */
function gradientT(type, x, y) {
	if (type === 0)
		return (x + 64) / 128;
	if (type === 1)
		return Math.hypot(x, y) / 64;
	if (type === 2)
		return Math.max(Math.abs(x), Math.abs(y)) / 64;
	if (type === 3)
		return Math.abs(Math.atan2(y, x)) / Math.PI;
	if (type === 4)
		return (Math.abs(x) * Math.abs(y)) / 4096;
	return Math.sqrt(Math.abs(x) * Math.abs(y)) / 64;
}

function sampleStops(stops, t) {
	if (stops.length === 0)
		return [0, 0, 0, 0];
	const clamped = t < 0 ? 0 : t > 1 ? 1 : t;
	if (clamped <= stops[0].at)
		return stops[0].color;
	const last = stops[stops.length - 1];
	if (clamped >= last.at)
		return last.color;
	for (let i = 1; i < stops.length; i++) {
		if (clamped <= stops[i].at) {
			const a = stops[i - 1];
			const b = stops[i];
			const span = b.at - a.at || 1;
			const u = (clamped - a.at) / span;
			return a.color.map((channel, k) => Math.round(channel + (b.color[k] - channel) * u));
		}
	}
	return last.color;
}

/** Source-over. Returns true when the pixel ends up with ink. */
function blend(rgba, at, src) {
	const sa = src[3] / 255;
	const da = rgba[at + 3] / 255;
	const outA = sa + da * (1 - sa);
	if (outA === 0)
		return false;
	for (let c = 0; c < 3; c++)
		rgba[at + c] = Math.round((src[c] * sa + rgba[at + c] * da * (1 - sa)) / outA);
	rgba[at + 3] = Math.round(outA * 255);
	return rgba[at + 3] > 0;
}

const PNG_SIG = Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]);

function pngChunk(type, data) {
	const body = Buffer.concat([Buffer.from(type, 'latin1'), data]);
	const head = Buffer.alloc(4);
	head.writeUInt32BE(data.length);
	const crc = Buffer.alloc(4);
	crc.writeUInt32BE(crc32(body));
	return Buffer.concat([head, body, crc]);
}

/** An RGBA picture. Hover uses it because a data SVG is stripped. */
function rgbaPng(width, height, rgba) {
	const stride = width * 4;
	const raw = Buffer.alloc((stride + 1) * height);
	for (let y = 0; y < height; y++)
		rgba.copy(raw, y * (stride + 1) + 1, y * stride, y * stride + stride);
	const ihdr = Buffer.alloc(13);
	ihdr.writeUInt32BE(width, 0);
	ihdr.writeUInt32BE(height, 4);
	ihdr[8] = 8;
	ihdr[9] = 6;
	return Buffer.concat([PNG_SIG, pngChunk('IHDR', ihdr),
		pngChunk('IDAT', zlib.deflateSync(raw)), pngChunk('IEND', Buffer.alloc(0))]);
}

module.exports = {
	FIELDS, FLAG_VALUES, VARIETY_VALUES, rcProgram, check, complete, iconsIn, drawIcon,
};
