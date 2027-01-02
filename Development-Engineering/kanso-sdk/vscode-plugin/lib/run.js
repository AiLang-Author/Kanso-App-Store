'use strict';
// Run one program and collect what it prints. No shell is involved: arguments
// are passed as a list, so a file name can never become a command.

const { spawn } = require('child_process');

const MAX_OUTPUT = 16 * 1024 * 1024;

/**
 * Resolves with { code, stdout, stderr }. A program that cannot be started has
 * code -1 and the reason in stderr. `input` is a string, or a stream to pipe.
 */
function run(file, args, options = {}) {
	return new Promise(resolve => {
		const child = spawn(file, args, {
			cwd: options.cwd, env: options.env || process.env,
			signal: options.signal, stdio: ['pipe', 'pipe', 'pipe'],
		});
		const output = { stdout: [], stderr: [] };
		let size = 0;
		let done = false;
		const finish = (code, extra) => {
			if (done)
				return;
			done = true;
			resolve({
				code,
				stdout: Buffer.concat(output.stdout).toString('utf8'),
				stderr: Buffer.concat(output.stderr).toString('utf8') + extra,
			});
		};
		for (const name of ['stdout', 'stderr']) {
			child[name].on('data', chunk => {
				size += chunk.length;
				if (size <= MAX_OUTPUT)
					output[name].push(chunk);
				if (options.onOutput)
					options.onOutput(chunk.toString('utf8'));
			});
		}
		child.on('error', error => finish(-1, error.message));
		child.on('close', (code, signal) =>
			finish(code === null ? -1 : code, signal ? `stopped: ${signal}` : ''));
		// The program may end before it has read everything.
		child.stdin.on('error', () => {});
		if (options.input && typeof options.input.pipe === 'function')
			options.input.pipe(child.stdin);
		else
			child.stdin.end(options.input || '');
	});
}

module.exports = { run };
