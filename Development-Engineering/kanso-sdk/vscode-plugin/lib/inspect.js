'use strict';
// Ask a running application about its windows, through hey --json.

const { onMachine, shellQuote } = require('./remote');

const LIMIT = 8000;
// Everything else may change the application: hey also takes `let`, a command
// the application made up, and any four letters as a message.
const READS = new Set(['get', 'count', 'getsuites']);

/** True unless this hey verb is known to only read. */
function changesApplication(verb) {
	return !READS.has(String(verb || '').toLowerCase());
}

/**
 * The words of a line that a person typed. Quotes keep a space inside a word
 * and stay in it, because hey reads them itself: `with name="My Canvas"`.
 */
function splitWords(text) {
	return String(text || '').match(/(?:[^\s"']|"[^"]*"|'[^']*'|["'])+/g) || [];
}

/** What a reply says, for a person: its values, or its kind. */
function describe(reply) {
	const values = (reply.fields || []).map(item => `${item.name}: ${item.value}`);
	return values.length > 0 ? values.join('\n') : (reply.what || 'Sent.');
}

/** The remote command. Each word is quoted for the shell. */
function heyLine(words, seconds = LIMIT / 1000) {
	// timeout stops hey on the guest. Closing ssh alone leaves it running.
	return ['timeout', String(seconds), 'hey', '--json', ...words].map(shellQuote).join(' ');
}

/** What to say when hey is the one Kanso ships, which has no --json. */
function jsonMissing(detail) {
	const extra = String(detail || '').trim() || 'hey did not print JSON';
	return 'This Kanso system\'s hey has no --json option yet. '
		+ `It comes from patches/L1-hey-json.patch. (${extra})`;
}

/** The one JSON object hey --json prints. */
function readReply(stdout) {
	const text = String(stdout || '').trim();
	let reply;
	try {
		reply = JSON.parse(text);
	} catch {
		throw new Error(jsonMissing());
	}
	if (!reply || typeof reply !== 'object' || Array.isArray(reply))
		throw new Error('hey did not print JSON');
	return reply;
}

/** One named field of a reply, or ''. */
function field(reply, name) {
	const found = (reply.fields || []).find(item => item.name === name);
	return found ? found.value : '';
}

/** The integer hey put on a field, or 0. */
function fieldNumber(reply, name) {
	const found = (reply.fields || []).find(item => item.name === name);
	return found && Number.isInteger(found.number) ? found.number : 0;
}

/**
 * Run hey --json. A quiet application fails at the time limit instead of
 * leaving the view waiting.
 */
async function ask(settings, words, options = {}) {
	const timeout = options.timeout || LIMIT;
	const seconds = Math.max(1, Math.ceil(timeout / 1000));
	// One extra second so the guest timeout is the one that stops hey.
	const signal = options.signal || AbortSignal.timeout(timeout + 1000);
	const done = await onMachine(settings, heyLine(words, seconds), { signal });
	if (!String(done.stdout || '').trim()) {
		const stderr = String(done.stderr || '');
		if (done.code === 124 || stderr.includes('stopped:'))
			throw new Error('The application did not answer in time.');
		// 255 is ssh's own failure, 127 a program that is not there.
		if (done.code === 255)
			throw new Error(`The Kanso machine does not answer. ${stderr.trim()}`.trim());
		if (done.code === 127)
			throw new Error(`hey is not on this Kanso system. ${stderr.trim()}`.trim());
		// Stock hey exits without printing. Say that --json is missing.
		throw new Error(jsonMissing(stderr.trim() || 'hey printed nothing'));
	}
	const reply = readReply(done.stdout);
	if (reply.ok === false)
		throw new Error(reply.error || reply.message || 'hey refused the message');
	return reply;
}

/** One property, or the reason it did not arrive. A quiet target stops at the limit. */
async function property(settings, words, options) {
	try {
		const reply = await ask(settings, words, options);
		const value = field(reply, 'result');
		if (value !== '')
			return value;
		// B_NO_REPLY has no result. Show that instead of a blank line.
		return reply.what && reply.what !== 'B_REPLY' ? reply.what : '';
	} catch (error) {
		return error.message;
	}
}

/** Titles and frames of the application's windows. */
async function windows(settings, target, options) {
	const count = fieldNumber(await ask(settings, [target, 'count', 'Window'], options),
		'result');
	const found = [];
	for (let index = 0; index < count; index++) {
		const at = String(index);
		found.push({
			index,
			title: await property(settings,
				[target, 'get', 'Title', 'of', 'Window', at], options),
			frame: await property(settings,
				[target, 'get', 'Frame', 'of', 'Window', at], options),
		});
	}
	return found;
}

/** Name and frame of each view in one window. Views have no Title. */
async function views(settings, target, index, options) {
	const count = fieldNumber(await ask(settings,
		[target, 'count', 'View', 'of', 'Window', String(index)], options), 'result');
	const found = [];
	for (let view = 0; view < count; view++) {
		const at = ['of', 'View', String(view), 'of', 'Window', String(index)];
		found.push({
			index: view,
			title: await property(settings,
				[target, 'get', 'InternalName', ...at], options),
			frame: await property(settings,
				[target, 'get', 'Frame', ...at], options),
		});
	}
	return found;
}

module.exports = {
	LIMIT, changesApplication, splitWords, describe, heyLine, readReply, jsonMissing,
	field, fieldNumber, ask, windows, views,
};
