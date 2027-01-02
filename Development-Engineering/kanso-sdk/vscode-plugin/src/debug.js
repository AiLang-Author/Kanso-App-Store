'use strict';
// Debugging with GDB alone. GDB 14 and newer speaks VS Code's debug protocol
// itself (`gdb -i dap`), so no other extension is needed: Microsoft's C++ is
// not on Open VSX, where VS Code on Kanso gets its extensions.
//
// For a Kanso machine, GDB talks to gdbserver through the standard input and
// output of ssh. No port is opened on the machine.

const fs = require('fs');
const path = require('path');
const vscode = require('vscode');
const commands = require('../lib/commands');
const remote = require('../lib/remote');
const { isFile } = require('../lib/settings');
const { currentSettings } = require('./state');

/** The program with symbols that a build leaves on this computer, or ''. */
function builtProgram(app, settings) {
	if (app.kind !== 'native')
		return portProgram(app, settings);
	const file = settings.native ? commands.sdkProgram(app, settings)
		: path.join(settings.nativeBuildDir, 'kanso-bin', app.program);
	return isFile(file) ? file : '';
}

/** kpac-port.sh strips what it packs. The build folder still has the original. */
function portProgram(app, settings) {
	const build = path.join(settings.packageDir, 'work',
		`${app.packageName}-${app.version}`, 'build', 'src');
	const program = app.program || app.name;
	if (app.kind !== 'port' || !fs.existsSync(build))
		return '';
	const found = fs.readdirSync(build, { recursive: true })
		.filter(name => path.basename(name) === program)
		.map(name => path.join(build, name));
	return found.find(isElf) || '';
}

function isElf(file) {
	if (!isFile(file))
		return false;
	const handle = fs.openSync(file, 'r');
	const start = Buffer.alloc(4);
	fs.readSync(handle, start);
	fs.closeSync(handle);
	return start.toString('latin1') === '\x7fELF';
}

async function resolveConfiguration(state, given) {
	const app = state.app;
	if (!app)
		throw new Error('Choose an application first.');
	const settings = currentSettings();
	const configuration = {
		type: 'kanso', name: given.name || `Debug ${app.name}`,
		request: given.request || 'launch',
		program: given.program || builtProgram(app, settings) || undefined,
		stopAtEntry: Boolean(given.stopAtEntry),
	};
	if (settings.native) {
		if (!configuration.program)
			throw new Error('Build the application first.');
		if (configuration.request === 'launch') {
			configuration.stopAtBeginningOfMainSubprogram = configuration.stopAtEntry;
			return configuration;
		}
	}
	return connect(app, settings, configuration);
}

/** GDB's own word for a program that gdbserver has is always attach. */
async function connect(app, settings, configuration) {
	const program = app.program || app.name;
	let pid = 0;
	const running = await remote.processes(program, settings);
	if (configuration.request === 'attach') {
		[pid] = running;
		if (!pid)
			throw new Error(`${program} is not running on the Kanso machine.`);
	}
	return { ...configuration, request: 'attach',
		startedProgram: pid ? '' : program, earlier: running,
		target: remote.debugTarget(program, settings, pid),
		solibFolders: [path.join(settings.nativeBuildDir, 'lib/kanso/apps'),
			path.join(settings.nativeBuildDir, 'kanso-lib')] };
}

/**
 * GDB sees "attach" where the person said "start", so two things are missing.
 * It stops at the program's first instruction, which nobody asked for, and at
 * the end it leaves the program running.
 */
function tracker(session) {
	const { startedProgram: program, stopAtEntry } = session.configuration;
	if (!program)
		return undefined;
	return {
		onDidSendMessage(message) {
			if (message.type === 'response' && message.command === 'configurationDone'
					&& message.success && !stopAtEntry)
				session.customRequest('continue', { threadId: 1 });
		},
	};
}

/** End the program that this session started, and no other copy of it. */
function endProgram(session) {
	const { startedProgram: program, earlier } = session.configuration;
	if (session.type === 'kanso' && program)
		remote.stopNew(program, earlier, currentSettings());
}

function register(state) {
	const factory = {
		createDebugAdapterDescriptor(session) {
			const folders = session.configuration.solibFolders || [];
			const args = ['-q', '-iex', 'set debuginfod enabled off'];
			if (folders.length > 0) {
				args.push('-iex', `set solib-search-path ${folders.join(':')}`);
				// The breakpoint is set before /usr/lib/kanso/apps is loaded.
				args.push('-iex', 'set breakpoint pending on');
			}
			return new vscode.DebugAdapterExecutable('gdb', [...args, '-i', 'dap']);
		},
	};
	const provider = {
		async resolveDebugConfiguration(_folder, given) {
			try {
				return await resolveConfiguration(state, given);
			} catch (error) {
				vscode.window.showErrorMessage(error.message);
				return undefined;
			}
		},
	};
	return [
		vscode.debug.onDidTerminateDebugSession(endProgram),
		vscode.debug.registerDebugAdapterDescriptorFactory('kanso', factory),
		vscode.debug.registerDebugAdapterTrackerFactory('kanso',
			{ createDebugAdapterTracker: tracker }),
		vscode.debug.registerDebugConfigurationProvider('kanso', provider),
	];
}

module.exports = { register, builtProgram };
