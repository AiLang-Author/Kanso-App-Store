'use strict';
// A Kanso machine for testing, over SSH as root: the QEMU guest of
// run-qemu.sh, or a PC. It is the machine from the settings and no other.
//
// `kpac install` takes only packages signed with the Kanso key, and asks for
// an administrator's password. So a test build is copied in the way
// scripts/kanso-dev.sh copies one: unpacked beside the system, then renamed
// into place. That is for test machines. It does not test the installer.

const { spawn } = require('child_process');
const { run } = require('./run');
const { withFolder } = require('./temporary');

const LOOPBACK = new Set(['127.0.0.1', 'localhost', '::1']);
const PROGRAM = /^[A-Za-z0-9_][A-Za-z0-9_.+-]*$/;
const USER = /^[a-z_][a-z0-9_-]*$/;
const HOST = /^[A-Za-z0-9:][A-Za-z0-9.:_-]*$/;

function isLoopback(settings) {
	return LOOPBACK.has(settings.host);
}

/** Arguments of ssh up to the command. */
function sshArguments(settings) {
	if (!HOST.test(settings.host) || !Number.isInteger(settings.port))
		throw new Error(`Not a host and port: ${settings.host} ${settings.port}`);
	// A guest gets a new key with every image. A real machine keeps its own.
	const known = isLoopback(settings)
		? ['-o', 'StrictHostKeyChecking=no', '-o', 'UserKnownHostsFile=/dev/null']
		: ['-o', 'StrictHostKeyChecking=accept-new'];
	return [...known, '-o', 'LogLevel=ERROR', '-o', 'ConnectTimeout=5',
		'-o', 'BatchMode=yes', '-T', '-p', String(settings.port),
		`root@${settings.host}`];
}

function onMachine(settings, script, options = {}) {
	return run('ssh', [...sshArguments(settings), script], options);
}

const ABOUT = `
. /etc/os-release
echo "id=$ID"
echo "system=$PRETTY_NAME"
echo "build=$BUILD_ID"
echo "vendor=$(cat /sys/class/dmi/id/sys_vendor 2>/dev/null)"
echo "model=$(cat /sys/class/dmi/id/product_name 2>/dev/null)"
echo "desktop=$(pidof app_server >/dev/null && echo yes || echo no)"
echo "gdbserver=$(command -v gdbserver)"
`;

/**
 * What the machine says about itself. Throws when it does not answer, or is
 * not Kanso: everything else here writes into its system.
 */
async function about(settings) {
	const done = await onMachine(settings, ABOUT);
	if (done.code !== 0) {
		throw new Error(`No Kanso machine answers at ${settings.host} port `
			+ `${settings.port}. ${done.stderr.trim()}`.trim());
	}
	const found = {};
	for (const line of done.stdout.split('\n')) {
		const at = line.indexOf('=');
		if (at > 0)
			found[line.slice(0, at)] = line.slice(at + 1).trim();
	}
	if (found.id !== 'kanso') {
		throw new Error(`The machine at ${settings.host} port ${settings.port} is not `
			+ `Kanso. It says it is ${found.system || 'nothing'}.`);
	}
	return found;
}

function machineLine(machine) {
	const model = machine.vendor === 'QEMU' ? 'QEMU x86_64'
		: [machine.vendor, machine.model].filter(Boolean).join(' ');
	const build = machine.build ? ` (${machine.build})` : '';
	return `${model || 'x86_64'}, ${machine.system || 'Kanso OS'}${build}`;
}

// As in kanso-dev.sh: rename works on a running program, and the trap leaves
// nothing behind when the copy is cut off.
const UNPACK = `
set -e
umask 022
d=/.kanso-push
trap "rm -rf $d" EXIT
rm -rf $d
mkdir -p $d
tar -xf - -C $d
cd $d
find . \\( -type f -o -type l \\) | while IFS= read -r f; do
	t=\${f#.}
	mkdir -p "\${t%/*}"
	mv -f "$f" "$t"
done
cd /
rm -f /usr/lib/kanso/kanso-mimedb
if [ -x /usr/lib/kanso/kanso-bootattrs ]; then
	/usr/lib/kanso/kanso-bootattrs || echo "kanso-bootattrs failed" >&2
fi
sync
`;

/** Copy an unpacked package into the machine's system. */
async function deploy(file, settings, options = {}) {
	await about(settings);
	return withFolder('kanso-deploy-', async folder => {
		const unpacked = await run(settings.kpac, ['extract', file, '--dest', folder]);
		if (unpacked.code !== 0)
			throw new Error(`Cannot unpack ${file}: ${unpacked.stderr.trim()}`);
		const tar = spawn('tar', ['--owner=0', '--group=0', '--numeric-owner',
			'--mode=go-w', '-C', folder, '-cf', '-', 'usr'],
		{ stdio: ['ignore', 'pipe', 'ignore'] });
		const packed = new Promise(resolve => {
			tar.on('error', () => resolve(-1));
			tar.on('close', resolve);
		});
		const done = await onMachine(settings, UNPACK,
			{ input: tar.stdout, signal: options.signal });
		tar.kill();
		if (done.code !== 0)
			throw new Error(`The copy failed. ${done.stderr.trim()}`);
		if (await packed !== 0)
			throw new Error('tar could not read the unpacked package');
	});
}

/**
 * A shell script that becomes `command`. With a session user it first joins
 * that user's desktop session, as scripts/kanso-app-smoke.sh does.
 */
function inSession(settings, command) {
	if (!settings.sessionUser)
		return `exec ${command}`;
	const user = settings.sessionUser;
	if (!USER.test(user))
		throw new Error(`Not a user name: ${user}`);
	return `uid=$(id -u ${user}) || exit 1
echo $$ > /sys/fs/cgroup/kanso/session-$uid/apps/cgroup.procs || exit 1
export XDG_RUNTIME_DIR=/run/user/$uid KANSO_SESSION_USER=${user}
exec su -s /bin/sh ${user} -c 'cd; exec ${command}'`;
}

function programPath(program) {
	if (!PROGRAM.test(program))
		throw new Error(`Not a program name: ${program}`);
	return `/usr/bin/${program}`;
}

/**
 * Command line that runs a program and shows its output until it ends. With a
 * terminal at the other side too, closing this one ends the program.
 */
function launchCommand(program, settings) {
	const words = sshArguments(settings).map(word => (word === '-T' ? '-tt' : word));
	return ['ssh', ...words,
		inSession(settings, `${programPath(program)} 2>&1`)];
}

/** Is it there? Throws when the machine does not answer or is not Kanso. */
async function hasProgram(program, settings) {
	await about(settings);
	const done = await onMachine(settings, `test -x ${programPath(program)}`);
	return done.code === 0;
}

/** First line that `program --version` prints. */
async function versionLine(program, settings) {
	const done = await onMachine(settings, `${programPath(program)} --version`);
	const line = (done.stdout || done.stderr).trim().split('\n')[0];
	if (done.code !== 0 || !line)
		throw new Error(`${program} --version ended with ${done.code}: ${line}`);
	return line;
}

/**
 * What GDB connects to: gdbserver on the machine, through SSH's own pipe.
 * One line. GDB's `target remote | ...` ends at a newline, so the rest of a
 * multi-line script never runs and gdbserver is never started.
 */
function debugTarget(program, settings, pid) {
	const what = pid ? `--attach - ${Number(pid)}` : `--once - ${programPath(program)}`;
	const script = inSession(settings, `gdbserver ${what}`).split('\n').join('; ');
	const words = ['ssh', ...sshArguments(settings), script];
	return '| ' + words.map(shellQuote).join(' ');
}

function shellQuote(word) {
	return /^[A-Za-z0-9_@%+=:,./-]+$/.test(word)
		? word : `'${word.replace(/'/g, `'\\''`)}'`;
}

/** Process numbers of a running program. */
async function processes(program, settings) {
	programPath(program);
	const done = await onMachine(settings, `pidof ${program}`);
	return done.stdout.trim().split(/\s+/).filter(Boolean).map(Number);
}

/** Ask the processes of a program to end that were not there before. */
async function stopNew(program, before, settings) {
	const mine = (await processes(program, settings))
		.filter(pid => !before.includes(pid));
	if (mine.length > 0)
		await onMachine(settings, `kill ${mine.join(' ')}`);
}

module.exports = {
	sshArguments, onMachine, about, machineLine, deploy, launchCommand,
	hasProgram, versionLine, debugTarget, processes, stopNew, isLoopback, shellQuote, inSession,
};
