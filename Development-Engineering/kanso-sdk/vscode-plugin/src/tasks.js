'use strict';
// Runs a command line from lib/commands.js in a terminal, as a VS Code task.
// The person sees all of it and can stop it, compiler errors become problems,
// and a passphrase goes from the keyboard to kpac and nowhere else.

const vscode = require('vscode');
const commands = require('../lib/commands');
const apps = require('../lib/app');
const { currentSettings } = require('./state');

function makeTask(definition, command, matchers) {
	const env = {};
	for (const [name, value] of Object.entries(command.env || {})) {
		if (value !== undefined)
			env[name] = String(value);
	}
	const task = new vscode.Task(definition, vscode.TaskScope.Workspace,
		command.title, 'Kanso', new vscode.ProcessExecution(
			command.command, command.args, { env, cwd: command.cwd }), matchers);
	task.presentationOptions = {
		reveal: vscode.TaskRevealKind.Always, panel: vscode.TaskPanelKind.Dedicated,
		clear: true, showReuseMessage: false };
	return task;
}

/** Run to the end. Resolves with the exit code, or -1 when it was stopped. */
async function runTask(command, action, matchers = []) {
	const task = makeTask({ type: 'kanso', action }, command, matchers);
	if (matchers.length === 0)
		task.presentationOptions = { ...task.presentationOptions, focus: true };
	return new Promise((resolve, reject) => {
		let execution = null;
		const ended = [];
		const finish = code => {
			ended.forEach(one => one.dispose());
			resolve(code);
		};
		ended.push(vscode.tasks.onDidEndTaskProcess(event => {
			if (event.execution === execution || event.execution.task === task)
				finish(event.exitCode === undefined ? -1 : event.exitCode);
		}));
		ended.push(vscode.tasks.onDidEndTask(event => {
			// A task that never became a process has no exit code. Give the
			// event above, which comes at the same time, its turn first.
			if (event.execution === execution)
				setTimeout(() => finish(-1), 500);
		}));
		vscode.tasks.executeTask(task).then(started => {
			execution = started;
		}, error => {
			ended.forEach(one => one.dispose());
			reject(error);
		});
	});
}

const MATCHERS = ['$kanso-gcc'];

/** Build and Package in Terminal > Run Task, for the chosen application. */
function provider(state) {
	const make = (definition, app) => {
		const settings = currentSettings();
		const command = definition.action === 'package'
			? commands.packageCommand(app, settings) : commands.build(app, settings);
		return makeTask(definition, command, MATCHERS);
	};
	return {
		provideTasks() {
			if (!state.app)
				return [];
			return ['build', 'package'].map(action => {
				const task = make({ type: 'kanso', action }, state.app);
				if (action === 'build')
					task.group = vscode.TaskGroup.Build;
				return task;
			});
		},
		resolveTask(task) {
			const app = state.app && apps.describe(state.app.dir);
			return app ? make(task.definition, app) : undefined;
		},
	};
}

module.exports = { runTask, provider, MATCHERS };
