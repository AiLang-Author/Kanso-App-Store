'use strict';
// Where everything is. The names and defaults are those of the store's own
// scripts (App-Store-Scripts-Tools-Packager/README.md in the Kanso App Store),
// so a machine that is set up for the scripts is set up for this too.

const fs = require('fs');
const os = require('os');
const path = require('path');

const TRIPLE = 'x86_64-buildroot-linux-gnu';
const TOOLS_FOLDER = 'App-Store-Scripts-Tools-Packager';
const BASE_VERSION = '2026.4';
const PUBLIC_KEY = 'config/buildroot/board/kanso/qemu-x86_64/rootfs_overlay'
	+ '/usr/share/kanso/keys/kanso-packages-2026.pub';

// setting -> environment variable. The KANSO_SDK_ names are this project's.
const VARIABLES = {
	storeDir: 'KANSO_SDK_STORE_DIR',
	osDir: 'KANSO_OS_DIR',
	buildrootDir: 'KANSO_BR_OUT',
	packageDir: 'KANSO_KPAC_OUT',
	kpac: 'KPAC',
	host: 'KANSO_SDK_HOST',
	port: 'KANSO_SDK_PORT',
	sessionUser: 'KANSO_SDK_USER',
	monitor: 'KANSO_SDK_MONITOR',
};

function expandHome(value) {
	if (value === '~' || value.startsWith('~/'))
		return path.join(os.homedir(), value.slice(1));
	return value;
}

function isFile(file) {
	try {
		return fs.statSync(file).isFile();
	} catch {
		return false;
	}
}

function isFolder(folder) {
	try {
		return fs.statSync(folder).isDirectory();
	} catch {
		return false;
	}
}

function firstFile(files) {
	return files.find(isFile) || files[0];
}

/** True when this program runs on a Kanso machine that has the Kanso SDK. */
function onKanso() {
	return isFile('/usr/lib/cmake/Kanso/KansoConfig.cmake')
		&& isFolder('/usr/lib/kanso');
}

/**
 * Fill in every setting. `given` holds what the user set; an empty value means
 * not set. The order is: given, environment variable, default.
 */
function resolve(given, env = process.env) {
	const pick = (name, fallback) => {
		const value = String(given[name] || env[VARIABLES[name]] || '').trim();
		return value ? expandHome(value) : fallback;
	};
	const home = os.homedir();
	const osDir = pick('osDir', path.join(home, 'kanso-wt/main'));
	const buildrootDir = pick('buildrootDir', path.join(home, 'kanso-br'));
	const packageDir = pick('packageDir', path.join(home, 'kanso-kpac-out'));
	return {
		storeDir: pick('storeDir', env.KANSO_APP_STORE_DIR || ''),
		osDir,
		buildrootDir,
		packageDir,
		nativeBuildDir: path.join(packageDir, 'native-build'),
		kpac: pick('kpac', firstFile([
			path.join(osDir, 'build/src/kanso/tools/kpac/kpac'),
			'/usr/bin/kpac', '/usr/local/bin/kpac'])),
		publicKey: path.join(osDir, PUBLIC_KEY),
		host: pick('host', '127.0.0.1'),
		port: Number(pick('port', '2223')),
		sessionUser: pick('sessionUser', ''),
		monitor: pick('monitor', '/tmp/kanso-qemu-monitor.sock'),
		native: onKanso(),
	};
}

/** The store's check, sign and publish scripts. */
function tool(settings, name) {
	return path.join(settings.storeDir, TOOLS_FOLDER, name);
}

/** The list of the base system's libraries. The image carries it too. */
function baseProvides(settings) {
	const carried = 'usr/share/kanso/base-provides';
	if (settings.native)
		return path.join('/', carried);
	return firstFile([
		path.join(settings.buildrootDir, 'images', `base-provides-${BASE_VERSION}.txt`),
		path.join(settings.buildrootDir, 'target', carried)]);
}

/**
 * The environment the store's scripts run in. `tree` is the folder that holds
 * <Category>/<app>, which may be another repository than the store's.
 */
function scriptEnvironment(settings, tree, env = process.env) {
	const host = path.join(settings.buildrootDir, 'host/bin');
	const result = {
		...env,
		KANSO_APP_STORE_DIR: tree || settings.storeDir,
		KANSO_OS_DIR: settings.osDir,
		KANSO_BR_OUT: settings.buildrootDir,
		KANSO_KPAC_OUT: settings.packageDir,
		KPAC: settings.kpac,
		KANSO_KPAC: settings.kpac,
		KANSO_TARGET: path.join(settings.buildrootDir, 'target'),
		// kpac-deps.sh does not look in KANSO_BR_OUT for it.
		KANSO_BASE_PROVIDES: baseProvides(settings),
		KANSO_CC: path.join(host, `${TRIPLE}-gcc`),
		PATCHELF: path.join(host, 'patchelf'),
	};
	if (!settings.native)
		return result;
	// On Kanso the SDK's own compiler and the running system take the place of
	// the cross compiler and the image.
	return {
		...result,
		KANSO_TOOLCHAIN: '/usr/bin',
		KANSO_SYSROOT: '/',
		KANSO_IMAGE: '/',
		KANSO_TARGET: '/',
		KANSO_CC: '/usr/bin/gcc',
		PATCHELF: 'patchelf',
	};
}

/** Settings as variables, for the agent server. The signing key is not one. */
function toVariables(settings) {
	const result = {};
	for (const [name, variable] of Object.entries(VARIABLES))
		result[variable] = String(settings[name]);
	return result;
}

module.exports = {
	TRIPLE, TOOLS_FOLDER, BASE_VERSION, resolve, tool, baseProvides,
	scriptEnvironment, toVariables, isFile, isFolder, onKanso, expandHome,
};
