#!/usr/bin/env node
'use strict';
// The Kanso SDK without an editor.

const { resolve } = require('../lib/settings');
const operations = require('../lib/operations');
const { examine } = require('../lib/doctor');
const { serve } = require('../lib/mcp');
const { version } = require('../package.json');

const USAGE = `usage: kanso <command> [<Category>/<app>] [--json] [--before-test]

  setup      what this computer has, and what is missing
  apps       the applications of the App Store checkout
  check      the application folder against APP_POLICY.md
  build      compile
  package    build the unsigned .kpac
  validate   every check of the built package
  deploy     copy the package into the Kanso test machine
  test       deploy, run the smoke test and write docs/test-record.txt
  mcp        the same for agents, on standard input and output

Settings are environment variables:
  KANSO_SDK_STORE_DIR   App Store checkout
  KANSO_OS_DIR, KANSO_BR_OUT, KANSO_KPAC_OUT, KPAC   as in the package tools
  KANSO_SDK_HOST, KANSO_SDK_PORT   test machine (127.0.0.1, 2223)
  KANSO_SDK_USER        start applications in this user's desktop session
  KANSO_SDK_MONITOR     QEMU monitor socket, for the screenshot

Exit code: 0 good, 1 a problem was found, 2 it could not run.
Signing and publishing are done with kpac-sign.sh and kpac-publish.sh.
`;

const MARKS = { pass: 'PASS', fail: 'FAIL', warning: 'WARN', notrun: 'NOT RUN',
	unsigned: 'UNSIGNED', ok: 'OK', missing: 'MISSING', optional: 'OPTIONAL' };

function showCheck(result) {
	const lines = [`${MARKS[result.status].padEnd(9)}${result.title}`
		+ (result.note ? `: ${result.note}` : '')];
	for (const finding of result.findings) {
		const place = finding.file ? `${finding.file}${finding.line ? `:${finding.line}` : ''} ` : '';
		lines.push(`         ${place}${finding.message}`);
	}
	return lines.join('\n');
}

function showSetup(report) {
	return report.lines.map(one => `${MARKS[one.state].padEnd(9)}${one.title}: ${one.detail}`
		+ (one.fix ? `\n         ${one.fix}` : '')).join('\n');
}

function showPackage(report) {
	const signing = { accepted: 'kpac-sign.sh would sign this package.',
		refused: 'kpac-sign.sh would refuse this package.',
		unknown: 'Some checks that signing needs did not run here.' };
	return [`${report.name} ${report.version}`, ...report.results.map(showCheck),
		report.signed ? 'It is signed.' : signing[report.signing]].join('\n');
}

const stream = text => process.stderr.write(text);

// command -> [work, show, is it good]
const COMMANDS = {
	setup: [settings => examine(settings), showSetup, report => report.ready],
	apps: [settings => operations.listApps(settings),
		list => list.map(one => `${one.app} ${one.version}`).join('\n'), () => true],
	check: [(settings, app, options) => operations.diagnostics(settings, app, options),
		showCheck, result => result.status === 'pass'],
	build: [(settings, app, options) => operations.build(settings, app, options),
		result => (result.ok ? 'built' : 'the build failed'), result => result.ok],
	package: [(settings, app, options) => operations.makePackage(settings, app, options),
		result => result.package || 'the package was not made', result => result.ok],
	validate: [(settings, app, options) => operations.validate(settings, app, options),
		showPackage, report => report.failures === 0 && report.notRun === 0],
	deploy: [(settings, app, options) => operations.deploy(settings, app, options),
		result => `${result.package} is on ${result.machine}`, result => result.ok],
	test: [(settings, app, options) => operations.test(settings, app, options),
		result => result.ok ? `wrote ${result.file}` : result.output, result => result.ok],
};

async function main(argv) {
	const flags = argv.filter(word => word.startsWith('--'));
	const [name, app] = argv.filter(word => !word.startsWith('--'));
	const unknown = flags.filter(flag => !['--json', '--before-test'].includes(flag));
	if (name === 'mcp' && unknown.length === 0) {
		serve(resolve({}), version);
		return;
	}
	if (!Object.hasOwn(COMMANDS, name || '') || unknown.length > 0) {
		process.stderr.write(USAGE);
		process.exitCode = 2;
		return;
	}
	const [work, show, good] = COMMANDS[name];
	const json = flags.includes('--json');
	try {
		const result = await work(resolve({}), app,
			{ beforeTest: flags.includes('--before-test'), onOutput: stream });
		console.log(json ? JSON.stringify(result) : show(result));
		process.exitCode = good(result) ? 0 : 1;
	} catch (error) {
		console.error(`kanso ${name}: ${error.message}`);
		process.exitCode = 2;
	}
}


main(process.argv.slice(2));
