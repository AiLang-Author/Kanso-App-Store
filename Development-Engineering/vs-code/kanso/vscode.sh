#!/bin/bash
# VS Code for the signed-in user: code-server on this machine only, behind
# the user's own password, in a jailed Chromium window.
# The first start asks for the password in a Terminal window.
#
#   vscode.sh [folder]          default: the Projects folder, made if missing
#   vscode.sh --set-password     choose a new password (in a terminal)
here=$(dirname "$(readlink -f "$0")")
server=$here/code-server
home=${KANSO_VSCODE_HOME:-$HOME}
config=$home/.config/code-server
# On /data: /users does not let programs run, and extensions such as Claude
# and clangd bring their own.
state=${KANSO_VSCODE_STATE:-/data/users/$(id -un)/.local/share/code-server}
port=${KANSO_VSCODE_PORT:-$((8390 + $(id -u) % 1000))}
export SHELL=/bin/bash
# Terminal takes no command. It runs $SHELL -l, so the setup is this script.
if [ -n "$KANSO_VSCODE_SETUP" ]; then
	set -- --set-password "$KANSO_VSCODE_FOLDER"
	unset KANSO_VSCODE_SETUP KANSO_VSCODE_FOLDER
fi
umask 077

set_password() {
	local first second hash
	echo "Choose a password for VS Code."
	echo "It keeps other accounts on this computer out of your files."
	while :; do
		read -rsp "Password: " first || exit 1; echo
		read -rsp "Again: " second || exit 1; echo
		[ "$first" = "$second" ] || { echo "They do not match."; continue; }
		[ ${#first} -ge 8 ] && break
		echo "Use at least 8 characters."
	done
	hash=$(printf %s "$first" | "$server/lib/node" -e '
		const argon2 = require(process.argv[1]);
		argon2.hash(require("fs").readFileSync(0))
			.then(h => process.stdout.write(h), () => process.exit(1));
	' "$server/node_modules/argon2") && [ -n "$hash" ] \
		|| { echo "The password could not be saved."; read -r; exit 1; }
	mkdir -p "$config"; chmod 700 "$config"
	printf 'auth: password\nhashed-password: "%s"\ncert: false\n' "$hash" \
		> "$config/config.yaml.new"
	mv "$config/config.yaml.new" "$config/config.yaml"
}

# The folder VS Code opens. Its search, file watching and Git stay in there.
# A developer's Projects is on /data, where programs can run.
projects() {
	local data=/data/users/$(id -un)/Projects
	if [ -d "$data" ]; then
		echo "$data"
	else
		mkdir -p "$home/Projects" && echo "$home/Projects"
	fi
}

# The Kanso SDK plugin comes in this package. Each version is installed once,
# so a plugin the user removed stays removed until the package has a newer one.
install_plugin() {
	local file=$(ls "$here"/kanso-sdk-*.vsix 2>/dev/null | tail -1)
	local done=$state/kanso-sdk-plugin version have
	[ -n "$file" ] || return
	version=${file##*/kanso-sdk-}; version=${version%.vsix}
	[ "$(cat "$done" 2>/dev/null)" = "$version" ] && return
	have=$(ls "$state/extensions" 2>/dev/null \
		| sed -n 's/^2paws\.kanso-sdk-\([0-9.]*\).*/\1/p' | sort -V | tail -1)
	# Never replace a newer one the user installed.
	if [ "$(printf '%s\n' "$have" "$version" | sort -V | tail -1)" != "$have" ]; then
		"$server/bin/code-server" --install-extension "$file" \
			--user-data-dir "$state" --extensions-dir "$state/extensions" \
			</dev/null >"$state/plugin.log" 2>&1 \
			|| { alert "The Kanso SDK plugin could not be installed. See $state/plugin.log"; return; }
	fi
	echo "$version" >"$done"
}

running() { (exec 3<>"/dev/tcp/127.0.0.1/$port") 2>/dev/null; }

if [ "$1" = --set-password ]; then
	set_password
	shift
	# A running server still has the old password.
	old=$(cat "$state/server.pid" 2>/dev/null)
	if [ -n "$old" ] && grep -qs code-server "/proc/$old/cmdline"; then
		kill "$old"
		for i in $(seq 1 20); do running || break; sleep 0.25; done
	fi
elif ! grep -qs '^hashed-password:' "$config/config.yaml"; then
	KANSO_VSCODE_SETUP=1 KANSO_VSCODE_FOLDER=$1 SHELL=$here/vscode.sh \
		exec Terminal
fi

# The setup Terminal closes when this script ends, and must not take the
# server or the window with it.
trap '' HUP

if ! running; then
	mkdir -p "$state/User"
	# First start: no telemetry, no Copilot.
	[ -e "$state/User/settings.json" ] \
		|| cat "$here/settings.json" >"$state/User/settings.json"
	install_plugin
	setsid "$server/bin/code-server" --bind-addr "127.0.0.1:$port" \
		--disable-telemetry --disable-update-check \
		--disable-getting-started-override \
		--app-name "VS Code" --i18n "$here/login.json" \
		--config "$config/config.yaml" --user-data-dir "$state" \
		--extensions-dir "$state/extensions" \
		</dev/null >"$state/server.log" 2>&1 &
	echo $! >"$state/server.pid"
	for i in $(seq 1 40); do running && break; sleep 0.5; done
	running || { alert "VS Code did not start. See $state/server.log"; exit 1; }
fi

mkdir -p "$state"
# The window runs in its own App Jail, which alone may reach the server.
window=/usr/lib/kanso/vscode/kanso-vscode-window
if ! grep -qs "^vscode	$window	" /run/kanso/sandboxes.tab \
	|| [ ! -x "$window" ]; then
	alert "VS Code's window needs Kanso OS 2026.4.2 or newer."
	exit 1
fi
if [ ! -x /usr/lib/kanso/chromium/chrome ]; then
	alert "VS Code's window needs the Chromium package from the App Store."
	exit 1
fi
[ -d "$1" ] || set -- "$(projects)"
[ -d "$1" ] && set -- "$(readlink -f "$1")" || set --
setsid kanso-jailrun "$window" "$@" </dev/null >"$state/window.log" 2>&1 &
