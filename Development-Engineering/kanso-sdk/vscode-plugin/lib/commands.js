'use strict';
// The command lines behind Build, Package, Sign and Publish. Each is
// { title, command, args, env }, for a terminal or for lib/run.js.

const path = require('path');
const { tool, scriptEnvironment } = require('./settings');

const SCRIPTS = path.join(__dirname, '..', 'scripts');
const CATEGORY = /^[A-Za-z0-9_-]+$/;
const SSH_TARGET = /^[A-Za-z0-9_][A-Za-z0-9_.@-]*$/;

function sdkBuildFolder(app, settings) {
	return path.join(settings.packageDir, 'sdk-build', app.name);
}

/** The program of a build with the SDK on Kanso itself. */
function sdkProgram(app, settings) {
	return path.join(sdkBuildFolder(app, settings), app.program);
}

function command(title, file, args, env) {
	return { title, command: file, args, env };
}

function nativeBuild(app, settings, title, targets) {
	return command(title, 'sh', [path.join(SCRIPTS, 'native-build.sh'),
		settings.nativeBuildDir, ...targets],
	scriptEnvironment(settings, app.tree));
}

/** Compile only. A port has no such step: its script always makes a package. */
function build(app, settings) {
	if (app.kind !== 'native')
		return packageCommand(app, settings);
	if (settings.native) {
		return command(`Build ${app.name}`, 'sh',
			[path.join(SCRIPTS, 'sdk-build.sh'), app.dir, sdkBuildFolder(app, settings)],
			scriptEnvironment(settings, app.tree));
	}
	return nativeBuild(app, settings, `Build ${app.name}`,
		[`kanso_bin_${app.target}`]);
}

/** Make the unsigned .kpac. */
function packageCommand(app, settings) {
	const title = `Package ${app.name}`;
	if (app.kind === 'native')
		return nativeBuild(app, settings, title, [`kpac-${app.packageName}`]);
	const env = scriptEnvironment(settings, app.tree);
	if (app.kind === 'port')
		return command(title, 'sh', [tool(settings, 'kpac-port.sh'), app.spec], env);
	return command(title, 'bash', [path.join(app.dir, app.script)], env);
}

/** Only for a terminal: kpac asks for the key's passphrase there. */
function sign(file, app, settings, key) {
	return command(`Sign ${path.basename(file)}`, 'sh',
		[tool(settings, 'kpac-sign.sh'), file, '--key', key,
			'--pub', settings.publicKey],
		scriptEnvironment(settings, app && app.tree));
}

function publish(file, app, settings, key, host) {
	if (!SSH_TARGET.test(host))
		throw new Error(`Not an SSH target: ${host}`);
	if (!CATEGORY.test(app.category))
		throw new Error(`Not a store category: ${app.category}`);
	return command(`Publish ${path.basename(file)}`, 'sh',
		[tool(settings, 'kpac-publish.sh'), file, '--host', host,
			'--category', app.category, '--key', key, '--pub', settings.publicKey],
		scriptEnvironment(settings, app.tree));
}

module.exports = {
	build, packageCommand, sign, publish, sdkProgram, sdkBuildFolder, SCRIPTS,
};
