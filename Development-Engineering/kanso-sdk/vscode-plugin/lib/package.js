'use strict';
// Reads a .kpac through the kpac program. `kpac info` prints one record per
// line with fields separated by tabs, which is its format for programs.

const { run } = require('./run');

const RELATIONS = new Set(['provides', 'requires', 'conflicts', 'replaces']);

function parseInfo(text) {
	const info = {
		name: '', version: '', kind: 'app', summary: '', signed: false,
		provides: [], requires: [], conflicts: [], replaces: [], files: [],
	};
	for (const line of text.split('\n')) {
		const fields = line.split('\t');
		if (fields[0] === 'kpac' && fields.length >= 4) {
			[info.name, info.version] = [fields[2], fields[3]];
			info.summary = fields[5] || '';
		} else if (fields[0] === 'kind' && fields.length >= 2) {
			info.kind = fields[1];
		} else if (RELATIONS.has(fields[0]) && fields.length >= 2) {
			info[fields[0]].push(fields[1]);
		} else if (fields[0] === 'member' && fields.length >= 6
				&& fields[1] !== 'dir') {
			info.files.push({
				path: fields[5], type: fields[1],
				mode: parseInt(fields[2], 8), size: Number(fields[3]),
			});
		} else if (fields[0] === 'signature') {
			info.signed = fields[1] === 'present';
		}
	}
	return info;
}

/** The contents of a package. Throws when kpac cannot read it. */
async function readPackage(kpac, file) {
	const done = await run(kpac, ['info', file]);
	if (done.code !== 0)
		throw new Error(done.stderr.trim() || `kpac info failed for ${file}`);
	const info = parseInfo(done.stdout);
	if (!info.name)
		throw new Error(`${file}: kpac printed no package name`);
	return info;
}

/** The program a package starts: the application's own name for it, else the
 * first program in /usr/bin. */
function programOf(app, info) {
	const programs = info.files
		.map(file => file.path)
		.filter(name => /^usr\/bin\/[^/]+$/.test(name))
		.map(name => name.slice('usr/bin/'.length));
	if (app && programs.includes(app.program))
		return app.program;
	return programs.sort()[0] || '';
}

module.exports = { parseInfo, readPackage, programOf };
