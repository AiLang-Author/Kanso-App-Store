'use strict';
// The SDK for agents: a Model Context Protocol server on standard input and
// output, one JSON-RPC message per line. It has the same operations as the
// command line, takes application names and no paths, and works only on the
// checkout and the test machine of the settings. It cannot sign or publish.

const readline = require('readline');
const beapi = require('./beapi');
const docs = require('./docs');
const operations = require('./operations');
const { examine } = require('./doctor');

const VERSIONS = ['2025-06-18', '2025-03-26', '2024-11-05'];
const METHOD_NOT_FOUND = -32601;
const INVALID_PARAMS = -32602;
const PARSE_ERROR = -32700;

const INSTRUCTIONS = `Builds, checks and tests applications for Kanso OS.
An application is named <Category>/<app>, as in Games/luanti. The usual order:
kanso_diagnostics, kanso_build, kanso_package, kanso_validate, kanso_test.
In kanso_validate, "warning" does not stop signing, "fail" has to be fixed, and
"notrun" means unknown: never report it as passed. A test record is written only
by kanso_test: do not write docs/test-record.txt by hand. Signing and
publishing are the owner's and are not available here.`;

const APP = {
	app: { type: 'string', description: 'The application, <Category>/<app>' } };

function appTool(name, description, work, hints, extra = {}) {
	return { name, description, annotations: hints, work,
		inputSchema: { type: 'object', properties: { ...APP, ...extra },
			required: ['app'], additionalProperties: false } };
}

function plainTool(name, description, work, properties = {}, required = []) {
	return { name, description, work, annotations: { readOnlyHint: true },
		inputSchema: { type: 'object', properties, required,
			additionalProperties: false } };
}

const READS = { readOnlyHint: true };
const BUILDS = { readOnlyHint: false, destructiveHint: false, idempotentHint: true };
const CHANGES_MACHINE = { readOnlyHint: false, destructiveHint: true };
const BEFORE_TEST = { before_test: { type: 'boolean',
	description: 'Leave out the test record rule, for a version nobody could test yet' } };

let index = null;

function withText(found) {
	return found.map(one => {
		const documentation = docs.lookup(one.owner, one.signature);
		const name = /([A-Za-z_]\w*)\s*\(/.exec(one.signature)?.[1] || '';
		const onKanso = docs.differences(one.owner, name).map(note => note.text);
		return { ...one, ...(documentation ? { documentation } : {}),
			...(docs.unreviewed(one.owner, documentation) ? { unreviewed: true } : {}),
			...(onKanso.length > 0 ? { onKanso } : {}) };
	});
}

function lookUpApi(name) {
	index = index || beapi.load();
	const [owner, member] = name.includes('::') ? name.split('::') : ['', name];
	const found = owner ? beapi.lookUpMember(index, member, owner)
		: beapi.lookUp(index, member);
	if (found.length > 0 && !owner && Object.hasOwn(index.classes, member)) {
		const summary = docs.lookup('', `class ${member}`);
		return { ...(summary ? { summary } : {}), found: withText(found),
			members: beapi.membersOf(index, member, new Map(), true)
				.map(one => `${one.owner}: ${one.signatures.join('; ')}`) };
	}
	return { found: withText(found.length > 0 ? found : beapi.lookUpMember(index, member, '')) };
}

const TOOLS = [
	plainTool('kanso_setup', 'Check what this computer has for building Kanso applications, and what is missing',
		settings => examine(settings)),
	plainTool('kanso_apps', 'List the applications of the App Store checkout',
		settings => operations.listApps(settings)),
	plainTool('kanso_api', 'Look up a BeAPI class, function, constant or Class::Member: the signature, the header, and the API text when there is one',
		(settings, given) => lookUpApi(given.name),
		{ name: { type: 'string', description: 'BWindow, snooze, B_QUIT_REQUESTED or BWindow::Show' } }, ['name']),
	appTool('kanso_diagnostics', 'Check an application folder against APP_POLICY.md. Findings have a file and line',
		(settings, given, options) => operations.diagnostics(settings, given.app,
			{ ...options, beforeTest: given.before_test }), READS, BEFORE_TEST),
	appTool('kanso_build', 'Compile an application. A port is also packaged by this',
		(settings, given, options) => operations.build(settings, given.app, options), BUILDS),
	appTool('kanso_package', 'Build an application into an unsigned .kpac',
		(settings, given, options) => operations.makePackage(settings, given.app,
			{ ...options, beforeTest: given.before_test }), BUILDS, BEFORE_TEST),
	appTool('kanso_validate', 'Run every package check of the App Store on the built package',
		(settings, given, options) => operations.validate(settings, given.app, options), READS),
	appTool('kanso_deploy', 'Copy the built package into the Kanso test machine',
		(settings, given, options) => operations.deploy(settings, given.app, options), CHANGES_MACHINE),
	appTool('kanso_test', 'Copy the built package into the Kanso test machine, run the smoke test, and write docs/test-record.txt if it is good',
		(settings, given, options) => operations.test(settings, given.app, options), CHANGES_MACHINE),
];

class Server {
	constructor(settings, version, write) {
		this.settings = settings;
		this.version = version;
		this.write = write;
		this.running = new Map();
	}

	reply(id, result) {
		this.write({ jsonrpc: '2.0', id, result });
	}

	refuse(id, code, message) {
		this.write({ jsonrpc: '2.0', id, error: { code, message } });
	}

	async receive(line) {
		let message;
		try {
			message = JSON.parse(line);
		} catch {
			this.refuse(null, PARSE_ERROR, 'not JSON');
			return;
		}
		const { id, method, params = {} } = message;
		if (method === 'notifications/cancelled')
			this.running.get(params.requestId)?.abort();
		if (id === undefined || method === undefined)
			return;
		if (method === 'initialize') {
			this.reply(id, {
				protocolVersion: VERSIONS.includes(params.protocolVersion)
					? params.protocolVersion : VERSIONS[0],
				capabilities: { tools: {} }, instructions: INSTRUCTIONS,
				serverInfo: { name: 'kanso-sdk', version: this.version },
			});
		} else if (method === 'ping') {
			this.reply(id, {});
		} else if (method === 'tools/list') {
			this.reply(id, { tools: TOOLS.map(({ work, ...shown }) => shown) });
		} else if (method === 'tools/call') {
			await this.call(id, params);
		} else {
			this.refuse(id, METHOD_NOT_FOUND, `no method ${method}`);
		}
	}

	async call(id, params) {
		const chosen = TOOLS.find(one => one.name === params.name);
		if (!chosen) {
			this.refuse(id, INVALID_PARAMS, `no tool ${params.name}`);
			return;
		}
		const given = params.arguments || {};
		const problem = wrongArguments(chosen.inputSchema, given);
		if (problem) {
			this.refuse(id, INVALID_PARAMS, problem);
			return;
		}
		const stop = new AbortController();
		this.running.set(id, stop);
		try {
			const result = await chosen.work(this.settings, given,
				{ signal: stop.signal, onOutput: this.progress(params) });
			this.reply(id, { content: [
				{ type: 'text', text: JSON.stringify(result, null, 1) }],
			isError: result.ok === false });
		} catch (error) {
			this.reply(id, { content: [{ type: 'text', text: error.message }],
				isError: true });
		} finally {
			this.running.delete(id);
		}
	}

	/** Sends a build's output as progress, when the client asked for it. */
	progress(params) {
		const token = params._meta && params._meta.progressToken;
		if (token === undefined)
			return undefined;
		let count = 0;
		return text => {
			count++;
			this.write({ jsonrpc: '2.0', method: 'notifications/progress', params: {
				progressToken: token, progress: count,
				message: text.trim().split('\n').at(-1).slice(0, 200) } });
		};
	}
}

function wrongArguments(schema, given) {
	for (const name of schema.required || []) {
		if (given[name] === undefined)
			return `${name} is missing`;
	}
	for (const [name, value] of Object.entries(given)) {
		const wanted = schema.properties[name];
		if (!wanted)
			return `no argument ${name}`;
		if (typeof value !== wanted.type)
			return `${name} has to be a ${wanted.type}`;
	}
	return '';
}

function serve(settings, version) {
	const server = new Server(settings, version,
		message => process.stdout.write(JSON.stringify(message) + '\n'));
	const lines = readline.createInterface({ input: process.stdin });
	lines.on('line', line => {
		if (line.trim())
			server.receive(line);
	});
}

module.exports = { serve, Server, TOOLS };
