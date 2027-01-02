'use strict';
// Makes an application folder that meets APP_POLICY.md, as far as a program
// can. It does not invent what only the author knows: a port's licence text,
// and a test that nobody has done.

const fs = require('fs');
const path = require('path');
const { run } = require('./run');
const { isFolder, isFile, BASE_VERSION } = require('./settings');

// Store category -> the Deskbar section word most of its applications use.
const SECTIONS = {
	'Command-Line-Tools': 'none', 'Desktop-Input': 'applets',
	'Development-Engineering': 'development', 'Files-Backup': 'utilities',
	'Games': 'games', 'Graphics-Design': 'media',
	'Internet-Networking': 'internet', 'Multimedia-Audio': 'media',
	'Productivity-Office': 'productivity', 'System-Utilities': 'utilities',
};
const SECTION_NAMES = {
	applets: 'Desktop applets', development: 'Development',
	utilities: 'Utilities', games: 'Games', media: 'Graphics & Media',
	internet: 'Internet & Networking', productivity: 'Productivity',
};
// kpac-port.sh knows fewer sections than kanso_port_program does.
const PORT_SECTIONS = new Set([
	'internet', 'media', 'productivity', 'system', 'applets', 'games']);
const NATIVE_NAME = /^[A-Z][A-Za-z0-9]{1,30}$/;
// kpac-port.sh takes the name up to the first hyphen of the recipe's name.
const PORT_NAME = /^[a-z0-9][a-z0-9_+.]{1,40}$/;
const VERSION = /^\d[A-Za-z0-9.+~_]*$/;

function oneLine(text, what) {
	const value = String(text || '').trim();
	if (!value || /["\\$`<>\r\n\t]/.test(value))
		throw new Error(`${what} has to be one line without quotes, <, >, $ or \\.`);
	return value;
}

function checkRequest(request) {
	if (!isFolder(request.tree))
		throw new Error(`No such folder: ${request.tree}`);
	if (!(request.category in SECTIONS))
		throw new Error(`Not a store category: ${request.category}`);
	const native = request.kind === 'native';
	if (!(native ? NATIVE_NAME : PORT_NAME).test(request.name)) {
		throw new Error(native
			? 'The name of a native application starts with a capital letter and '
				+ 'has letters and digits only.'
			: 'The name of a port has lower-case letters, digits, _, + and . only.');
	}
	if (native && request.category === 'Command-Line-Tools')
		throw new Error('A native application has a window. Choose another category.');
}

function nativeFiles(request) {
	const { name, category } = request;
	const summary = oneLine(request.summary, 'The sentence');
	const author = oneLine(request.author, 'The author');
	const year = new Date().getFullYear();
	const section = SECTIONS[category];
	const values = {
		NAME: name, LOWER: name.toLowerCase(), SUMMARY: summary, AUTHOR: author,
		YEAR: String(year), CATEGORY: category, SECTION: section,
		SECTION_NAME: SECTION_NAMES[section], BASE: BASE_VERSION,
	};
	const folder = path.join(__dirname, '..', 'data', 'native');
	const files = {};
	for (const file of fs.readdirSync(folder)) {
		const text = fs.readFileSync(path.join(folder, file), 'utf8');
		files[file.replace('NAME', name).replace(/\.template$/, '')] = fill(text, values);
	}
	return files;
}

function fill(text, values) {
	return text.replace(/@([A-Z_]+)@/g, (whole, key) => {
		if (!(key in values))
			throw new Error(`the template names an unknown value: ${key}`);
		return values[key];
	});
}

const PORT_STEPS = {
	cmake: ['cmake -S . -B build -G Ninja \\',
		'\t\t-DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \\',
		'\t\t-DCMAKE_SYSROOT="$SYSROOT" || return 1',
		'\tcmake --build build -j"$JOBS"'],
	configure: ['./configure --host="$TRIPLE" --prefix=/usr || return 1',
		'\tmake -j"$JOBS"'],
	make: ['make -j"$JOBS" CC="$CC" CXX="$CXX" PREFIX=/usr'],
};
const PORT_INSTALL = {
	cmake: 'DESTDIR="$STAGE" cmake --install build',
	configure: 'make DESTDIR="$STAGE" install',
	make: 'make DESTDIR="$STAGE" PREFIX=/usr install',
};

function portFiles(request) {
	const { name, category, system } = request;
	const summary = oneLine(request.summary, 'The sentence');
	const licence = oneLine(request.licence, 'The licence');
	const home = oneLine(request.home, 'The project address');
	const source = oneLine(request.source, 'The source address');
	if (!VERSION.test(request.version))
		throw new Error(`Not a version: ${request.version}`);
	if (!/^https:\/\/\S+$/.test(source) || !/^https?:\/\/\S+$/.test(home))
		throw new Error('The addresses start with https://.');
	if (!/^[0-9a-f]{64}$/i.test(request.sha256))
		throw new Error('The SHA-256 has 64 hexadecimal digits.');
	if (!(system in PORT_STEPS))
		throw new Error(`Not a build system: ${system}`);
	const section = SECTIONS[category];
	const window = PORT_SECTIONS.has(section);
	const build = [`store_category=${category}`,
		...(window ? [`section=${section}`, `menu=${name}`] : []),
		'net=no', 'wave=wave1', '', 'kanso_build() {',
		`\t${PORT_STEPS[system].join('\n')}`, '}', '', 'kanso_install() {',
		`\t${PORT_INSTALL[system]}`, '}', ''].join('\n');
	const recipe = [`SUMMARY="${summary}"`, `DESCRIPTION="${summary}"`,
		`HOMEPAGE="${home}"`, `LICENSE="${licence}"`, 'REVISION="1"',
		`SOURCE_URI="${source}"`, `CHECKSUM_SHA256="${request.sha256.toLowerCase()}"`,
		'', 'ARCHITECTURES="x86_64"', ''].join('\n');
	const place = window ? `Deskbar section: ${SECTION_NAMES[section]}` : 'no Deskbar entry';
	const readme = `# ${name}

${sentence(summary)}

- Upstream: ${home}, version ${request.version}
- Licence: ${licence}
- Store category: ${category}; ${place}
- Status: works with gaps

## Build

\`\`\`sh
App-Store-Scripts-Tools-Packager/kpac-port.sh ${category}/${name}
\`\`\`

## Dependencies

\`kanso_base >= ${BASE_VERSION}\`.

## Test

${window ? `Start ${name} from the Deskbar. Its window opens.` : `Run \`${name} --version\`.`}

## What does not work

Nobody has built or tested it on Kanso yet.

## Notes

The recipe names the source address and checksum. \`kanso.build\` has the build steps.
`;
	return {
		'README.md': readme, 'kanso.build': build,
		[`${name}-${request.version}.recipe`]: recipe,
	};
}

function sentence(text) {
	return /[.!?]$/.test(text) ? text : `${text}.`;
}

/**
 * The line APP_POLICY.md wants in THIRD_PARTY.md, put at the end of the table
 * that lists such applications. Returns the new text.
 */
function withThirdPartyLine(text, request) {
	const native = request.kind === 'native';
	const heading = native ? '## Native applications'
		: (request.category === 'Command-Line-Tools' ? '## Command-line tools'
			: '## Applications');
	const folder = `${request.category}/${request.folder}`;
	const licence = native
		? `MIT. Copyright ${new Date().getFullYear()} ${request.author}. The text is `
			+ `\`${folder}/LICENSE\`. Native Kanso app.`
		: `${request.licence}. ${request.home}`;
	const row = `| ${request.folder} | ${native ? '1.0.0' : request.version} | ${licence} |`;
	const lines = (text || '# Licenses\n').replace(/\n$/, '').split('\n');
	const start = lines.indexOf(heading);
	if (start < 0) {
		return [...lines, '', heading, '', '| Port | Version | License |',
			'|---|---|---|', row, ''].join('\n');
	}
	let last = start;
	for (let at = start + 1; at < lines.length && !lines[at].startsWith('## '); at++) {
		if (lines[at].startsWith('|'))
			last = at;
	}
	lines.splice(last + 1, 0, row);
	return lines.join('\n') + '\n';
}

/** Write the folder. Refuses to touch one that exists. */
function create(given) {
	checkRequest(given);
	const native = given.kind === 'native';
	const request = {
		...given, folder: native ? given.name.toLowerCase() : given.name };
	const dir = path.join(request.tree, request.category, request.folder);
	if (fs.existsSync(dir))
		throw new Error(`${dir} exists already.`);
	const files = native ? nativeFiles(request) : portFiles(request);
	fs.mkdirSync(dir, { recursive: true });
	for (const [name, text] of Object.entries(files))
		fs.writeFileSync(path.join(dir, name), text);
	const list = path.join(request.tree, 'THIRD_PARTY.md');
	const text = isFile(list) ? fs.readFileSync(list, 'utf8') : '';
	fs.writeFileSync(list, withThirdPartyLine(text, request));
	return dir;
}

/** Download a source archive and return its SHA-256. */
async function sourceChecksum(address, folder) {
	const file = path.join(folder, 'source');
	const got = await run('curl', ['-fL', '--proto', '=https', '--retry', '2',
		'-o', file, '--', address]);
	if (got.code !== 0)
		throw new Error(`The download failed. ${got.stderr.trim().split('\n').at(-1)}`);
	const sum = await run('sha256sum', [file]);
	return sum.stdout.split(/\s/)[0];
}

module.exports = {
	create, sourceChecksum, withThirdPartyLine, SECTIONS, NATIVE_NAME, PORT_NAME,
	VERSION, PORT_SYSTEMS: Object.keys(PORT_STEPS),
};
