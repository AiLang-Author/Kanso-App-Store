'use strict';
// What the command line and the agent server can do, on one application. The
// extension does the same work through terminals and views.
//
// There is no sign and no publish here, on purpose. They need the owner, the
// key and its passphrase, and are only in the extension, in a terminal.

const path = require('path');
const apps = require('./app');
const checks = require('./checks');
const commands = require('./commands');
const { run } = require('./run');
const { isFile } = require('./settings');
const { testPackage, deployPackage } = require('./record');

const TAIL = 12000;

function needTools(settings) {
	const missing = checks.missingTools(settings);
	if (missing)
		throw new Error(`${missing} Run the setup check.`);
}

function findApp(settings, spec) {
	needTools(settings);
	const app = apps.fromSpec(settings.storeDir, spec || '');
	if (!app)
		throw new Error(`Not an application folder: ${spec}. Use <Category>/<app>.`);
	return app;
}

function findPackage(app, settings) {
	const file = apps.packageFile(app, settings);
	if (!file || !isFile(file)) {
		throw new Error(`${app.spec} has no package yet`
			+ `${file ? `: ${file} is missing` : ''}. Package it first.`);
	}
	return file;
}

function tail(text) {
	return text.length > TAIL ? `[...]\n${text.slice(-TAIL)}` : text;
}

async function runCommand(command, options) {
	const done = await run(command.command, command.args, {
		env: command.env, signal: options.signal, onOutput: options.onOutput });
	return { ok: done.code === 0, exitCode: done.code,
		output: tail((done.stdout + done.stderr).trim()) };
}

function listApps(settings) {
	needTools(settings);
	return apps.list(settings.storeDir).map(app => ({
		app: app.spec, kind: app.kind, version: app.version }));
}

function diagnostics(settings, spec, options = {}) {
	return checks.checkFolder(findApp(settings, spec), settings, options);
}

async function build(settings, spec, options = {}) {
	return runCommand(commands.build(findApp(settings, spec), settings), options);
}

async function makePackage(settings, spec, options = {}) {
	const app = findApp(settings, spec);
	const command = commands.packageCommand(app, settings);
	// kpac-port.sh leaves out the test record rule for a build that is to be
	// tested. The rule is still there when the package is signed.
	if (options.beforeTest)
		command.env.KANSO_BEFORE_TEST = '1';
	const done = await runCommand(command, options);
	return { ...done, package: done.ok ? findPackage(app, settings) : '' };
}

async function validate(settings, spec, options = {}) {
	const app = findApp(settings, spec);
	return checks.checkPackage(app, findPackage(app, settings), settings, options);
}

async function deploy(settings, spec, options = {}) {
	const file = findPackage(findApp(settings, spec), settings);
	await deployPackage(file, settings, options);
	return { ok: true, package: path.basename(file),
		machine: `${settings.host}:${settings.port}` };
}

async function test(settings, spec, options = {}) {
	const app = findApp(settings, spec);
	return testPackage(app, findPackage(app, settings), settings, options);
}

module.exports = {
	listApps, diagnostics, build, makePackage, validate, deploy, test, findApp,
	findPackage,
};
