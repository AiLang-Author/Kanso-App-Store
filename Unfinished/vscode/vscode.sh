#!/bin/bash
# VS Code for the signed-in user: code-server on this machine only, behind
# the user's own password, in its own Chromium window.
# The first start asks for the password in a Terminal window.
#
#   vscode.sh [folder]
#   vscode.sh --set-password     choose a new password (in a terminal)
here=$(dirname "$(readlink -f "$0")")
server=$(ls -d "$here"/code-server-*/ | head -1)
chromium=${KANSO_CHROMIUM:-/var/tmp/chromium}
home=${KANSO_VSCODE_HOME:-$HOME}
config=$home/.config/code-server
state=$home/.local/share/code-server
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
	setsid "$server/bin/code-server" --bind-addr "127.0.0.1:$port" \
		--disable-telemetry --disable-update-check \
		--disable-getting-started-override \
		--app-name "VS Code" --i18n "$here/login.json" \
		--config "$config/config.yaml" --user-data-dir "$state" \
		</dev/null >"$state/server.log" 2>&1 &
	echo $! >"$state/server.pid"
	for i in $(seq 1 40); do running && break; sleep 0.5; done
	running || { alert "VS Code did not start. See $state/server.log"; exit 1; }
fi

mkdir -p "$state"
url=http://localhost:$port/
[ -d "$1" ] && url="$url?folder=$(readlink -f "$1")"
# GOOGLE_API_KEY=no: builds before 2026-12-28 nag about Google keys.
GOOGLE_API_KEY=no LD_LIBRARY_PATH=$chromium/out/Kanso:$chromium \
	setsid "$chromium/out/Kanso/chrome" --in-process-gpu --disable-gpu \
	--user-data-dir="$home/.config/kanso-chromium" --no-first-run \
	--app="$url" </dev/null >"$state/window.log" 2>&1 &
