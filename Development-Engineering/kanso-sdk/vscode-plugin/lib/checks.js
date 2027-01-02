'use strict';
// The checks a package goes through, each by the store's own script. This file
// adds no rule: it runs the scripts and reports what they say.
//
// Every result has a status:
//   pass     the script found nothing
//   warning  it found something that does not stop kpac-sign.sh
//   fail     it found something that has to be fixed
//   notrun   it could not run here. This is never shown as a pass
// and blocksSigning, which says whether kpac-sign.sh refuses the package. The
// scripts say so themselves in their --json output.

const fs = require('fs');
const path = require('path');
const apps = require('./app');
const { run } = require('./run');
const { readPackage } = require('./package');
const { tool, baseProvides, scriptEnvironment, isFile, isFolder } =
	require('./settings');
const { withFolder } = require('./temporary');

const POLICY_NOTE = 'Every check has to pass before a package is signed. '
	+ 'kpac-sign.sh does not run this one, so it is on you.';

function notRun(check, reason) {
	return { ...check, status: 'notrun', findings: [], note: reason };
}

/** True when this checkout's script has the --json option. */
function hasJson(script) {
	return apps.readText(script).includes('--json');
}

function parseReport(text) {
	try {
		const report = JSON.parse(text);
		return Array.isArray(report.findings) ? report : null;
	} catch {
		return null;
	}
}

/**
 * Run one script. `advisory` is for findings that are only a warning: the
 * application folder check. `args` come after the --json option.
 */
async function runScript(check, script, args, context) {
	if (!isFile(script))
		return notRun(check, `${script} is missing`);
	const python = script.endsWith('.py');
	const json = hasJson(script);
	const command = python ? 'python3' : 'sh';
	const option = json ? ['--json'] : [];
	// The shell scripts read their options first. kpac-self-contained.py takes
	// its first argument as the folder.
	const full = python ? ['-I', script, ...args, ...option]
		: [script, ...option, ...args];
	const done = await run(command, full, {
		env: context.environment, signal: context.signal });
	const result = {
		...check, blocksSigning: check.blocksSigning, findings: [], note: '',
		output: (done.stdout + done.stderr).trim(),
	};
	if (json) {
		const report = parseReport(done.stdout);
		if (!report)
			return { ...notRun(check, firstLine(done.stderr)), output: result.output };
		result.blocksSigning = report.blocks_signing;
		result.findings = report.findings;
		result.status = report.ok ? 'pass' : 'fail';
	} else {
		// Its text is for people. Only the exit code is a promise.
		if (done.code !== 0 && done.code !== 1)
			return { ...notRun(check, firstLine(done.stderr)), output: result.output };
		result.status = done.code === 0 ? 'pass' : 'fail';
		if (done.code === 1) {
			result.note = 'This App Store checkout has no --json option yet, so '
				+ 'the findings are in the output only.';
		}
	}
	if (result.status === 'fail' && check.advisory)
		result.status = 'warning';
	if (result.status === 'fail' && !result.blocksSigning && !result.note)
		result.note = POLICY_NOTE;
	return result;
}

function firstLine(text) {
	return text.trim().split('\n').at(-1) || 'it ended without a result';
}

// The folder.

const FOLDER_CHECK = {
	id: 'folder', title: 'Application folder', blocksSigning: false, advisory: true };

async function checkFolder(app, settings, options = {}) {
	const args = options.beforeTest ? ['--before-test', app.spec] : [app.spec];
	const result = await runScript(FOLDER_CHECK,
		tool(settings, 'app-folder-check.py'), args,
		context(app, settings, options));
	if (result.status === 'warning' && !result.note) {
		result.note = 'A warning when the package is signed. '
			+ 'APP_POLICY.md still asks for it to be fixed before publishing.';
	}
	return result;
}

function context(app, settings, options) {
	return {
		environment: scriptEnvironment(settings, app && app.tree),
		signal: options.signal,
	};
}

// The package.

/**
 * The package and the packages it requires, linked into `folder`. The
 * dependency checks look at a folder as the whole set. Returns the names that
 * no built package was found for.
 */
async function linkSet(file, info, settings, folder) {
	const missing = [];
	const seen = new Set([info.name]);
	fs.symlinkSync(file, path.join(folder, path.basename(file)));
	const queue = [...info.requires];
	while (queue.length > 0) {
		const name = queue.shift();
		if (name.startsWith('so:') || name === 'kanso_base' || seen.has(name))
			continue;
		seen.add(name);
		const found = apps.newestPackage(settings.packageDir, name);
		if (!found) {
			missing.push(name);
			continue;
		}
		fs.symlinkSync(found, path.join(folder, path.basename(found)));
		queue.push(...(await readPackage(settings.kpac, found)).requires);
	}
	return missing;
}

/** Findings about other packages of the set are not this package's. */
function onlyAbout(result, name) {
	if (result.status === 'notrun' || result.findings.length === 0)
		return result;
	const findings = result.findings.filter(finding =>
		!finding.package || finding.package === name);
	if (findings.length > 0)
		return { ...result, findings };
	return { ...result, findings, status: 'pass', note: '' };
}

async function checkSet(file, info, settings, scripts) {
	const base = baseProvides(settings);
	const layout = { id: 'layout', title: 'Package layout', blocksSigning: false };
	const provided = { id: 'dependencies', title: 'Dependencies', blocksSigning: false };
	const loaded = { id: 'libraries', title: 'Libraries load', blocksSigning: false };
	return withFolder('kanso-set-', async folder => {
		const missing = await linkSet(file, info, settings, folder);
		const results = [onlyAbout(await runScript(layout,
			tool(settings, 'kpac-layout-check.py'), [folder], scripts), info.name)];
		if (!isFile(base)) {
			const reason = `${base} is missing. The Buildroot output has it`;
			return [...results, notRun(provided, reason), notRun(loaded, reason)];
		}
		for (const [check, name] of [[provided, 'kpac-deps-check.sh'],
			[loaded, 'kpac-needed-check.sh']]) {
			const result = onlyAbout(await runScript(
				check, tool(settings, name), [base, folder], scripts), info.name);
			if (missing.length > 0 && result.status === 'fail') {
				result.note = `No built package here for ${missing.join(', ')}. `
					+ `Put it in ${settings.packageDir} and check again.`;
			}
			results.push(result);
		}
		return results;
	});
}

async function checkContained(file, info, settings, scripts) {
	const check = {
		id: 'contained', title: 'Compiler and own libraries', blocksSigning: true };
	return withFolder('kanso-stage-', async folder => {
		const done = await run(settings.kpac, ['extract', file, '--dest', folder],
			{ signal: scripts.signal });
		if (done.code !== 0)
			return notRun(check, `cannot unpack: ${firstLine(done.stderr)}`);
		// The same arguments as in kpac-sign.sh, so that both say the same.
		return runScript(check, tool(settings, 'kpac-self-contained.py'),
			[folder, '--check', '--requires', info.requires.join(' ')], scripts);
	});
}

/** Would the installer take it? */
function checkInstall(file, settings, options = {}) {
	return runScript(
		{ id: 'install', title: 'Installation check', blocksSigning: true },
		tool(settings, 'kpac-install-check.py'), [file],
		context(null, settings, options));
}

/** The folder and commit recorded in the package, or null. */
async function readOrigin(file, settings) {
	const done = await run('python3',
		['-I', tool(settings, 'kpac-origin.py'), 'read', file],
		{ env: scriptEnvironment(settings) });
	const words = done.stdout.trim().split(' ');
	if (done.code !== 0 || words.length !== 2)
		return null;
	return {
		folder: words[0], commit: words[1].replace(/-dirty$/, ''),
		dirty: words[1].endsWith('-dirty'),
	};
}

async function checkOrigin(file, settings) {
	const check = { id: 'origin', title: 'Source recorded', blocksSigning: true };
	const origin = await readOrigin(file, settings);
	if (!origin) {
		return { ...check, status: 'fail', note: '', findings: [
			{ message: 'the package records no source folder and commit' }] };
	}
	if (origin.dirty) {
		return { ...check, status: 'fail', note: '', findings: [{ message:
			`${origin.folder} had uncommitted changes when it was packed. `
			+ 'Commit them and build again' }] };
	}
	return { ...check, status: 'pass', findings: [],
		note: `${origin.folder} at ${origin.commit.slice(0, 10)}` };
}

async function checkSum(file, settings) {
	const check = { id: 'checksum', title: 'Checksum', blocksSigning: true };
	const done = await run(settings.kpac, ['verify', file]);
	if (done.code === 0)
		return { ...check, status: 'pass', findings: [], note: '' };
	return { ...check, status: 'fail', note: '', findings: [
		{ message: firstLine(done.stdout || done.stderr) }] };
}

/** Unsigned is a state, not a problem: only the owner signs. */
async function checkSignature(file, info, settings) {
	const check = { id: 'signature', title: 'Package signature', blocksSigning: false };
	if (!info.signed)
		return { ...check, status: 'unsigned', findings: [], note: '' };
	if (!isFile(settings.publicKey))
		return notRun(check, `the public key ${settings.publicKey} is missing`);
	const done = await run(settings.kpac,
		['verify', '--key', settings.publicKey, file]);
	if (done.code === 0)
		return { ...check, status: 'pass', findings: [], note: 'kanso-packages-2026' };
	return { ...check, status: 'fail', note: '', findings: [
		{ message: 'the signature is not from kanso-packages-2026' }] };
}

/**
 * Every check of a package, in order. `app` may be null for a package whose
 * folder is not here. onResult is called as each one ends.
 */
async function checkPackage(app, file, settings, options = {}) {
	const results = [];
	const add = found => {
		for (const result of [found].flat()) {
			results.push(result);
			if (options.onResult)
				options.onResult(result);
		}
	};
	if (app)
		add(await checkFolder(app, settings, options));
	const info = await readPackage(settings.kpac, file);
	const scripts = context(app, settings, options);
	add(await checkSet(file, info, settings, scripts));
	add(await checkContained(file, info, settings, scripts));
	add(await checkInstall(file, settings, options));
	add(await checkOrigin(file, settings));
	add(await checkSum(file, settings));
	add(await checkSignature(file, info, settings));
	return summarize(file, info, results);
}

/** What the results add up to. A check that did not run is not a pass. */
function summarize(file, info, results) {
	const count = status => results.filter(one => one.status === status).length;
	const refused = results.some(one =>
		one.blocksSigning && one.status === 'fail');
	const unknown = results.some(one =>
		one.blocksSigning && one.status === 'notrun');
	let signing = 'accepted';
	if (refused)
		signing = 'refused';
	else if (unknown)
		signing = 'unknown';
	return {
		file, name: info.name, version: info.version, signed: info.signed,
		signing, failures: count('fail'), warnings: count('warning'),
		notRun: count('notrun'), results,
	};
}

/** Can the store's scripts run at all? The reason, or an empty string. */
function missingTools(settings) {
	if (!settings.storeDir)
		return 'The App Store checkout is not set.';
	if (!isFolder(path.dirname(tool(settings, 'README.md'))))
		return `${settings.storeDir} is not an App Store checkout.`;
	return '';
}

module.exports = {
	checkFolder, checkPackage, checkInstall, readOrigin, summarize, missingTools, hasJson,
	parseReport,
};
