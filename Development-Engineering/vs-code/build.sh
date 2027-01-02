#!/bin/bash
# Build the compiled parts of VS Code with the Kanso GCC: Node, the native
# modules and ripgrep. pack-kpac.sh puts them in place of the upstream ones.
#
# usage: VSCODE_WORK=<work folder, 15 GB> ./build.sh
#
# KANSO_BR_OUT is the finished buildroot output (default ~/kanso-br); its
# compiler, sysroot, cargo and rustc are used. JOBS sets the parallel jobs.
# A finished step is skipped when the script runs again.
set -euo pipefail
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
W=${VSCODE_WORK:?set VSCODE_WORK to a work folder}
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
JOBS=${JOBS:-$(nproc)}
T=$BR/host/bin/x86_64-buildroot-linux-gnu
NODE=$W/node-v24.22.3
export CC=$T-gcc CXX=$T-g++ AR=$T-ar LINK=$T-g++
export PATH=$BR/host/bin:$PATH CARGO_HOME=$W/cargo
mkdir -p "$W/dl" "$W/mod" "$W/out"

grep -v '^#' "$ROOT/SOURCES" | while read -r name address sum; do
	[ -f "$W/dl/$name" ] || curl -fL -o "$W/dl/$name" "$address"
	echo "$sum  $W/dl/$name" | sha256sum -c - >/dev/null \
		|| { echo "build: $name is not the recorded file" >&2; exit 1; }
done

# BusyBox tar has no -J or -z.
unpack() { # archive, folder
	rm -rf "$2"; mkdir -p "$2"
	case $1 in *.xz) xz -dc "$1" ;; *) gzip -dc "$1" ;; esac \
		| tar -xf - -C "$2" --strip-components=1
}

if [ ! -x "$W/out/node" ]; then
	unpack "$W/dl/node-v24.22.3.tar.xz" "$NODE"
	(
		cd "$NODE"
		unset LINK
		python3 configure.py --ninja --no-cross-compiling --dest-cpu=x64 \
			--dest-os=linux --without-corepack
		ninja -j"$JOBS" -C out/Release node
	)
	cp "$NODE/out/Release/node" "$W/out/node.new"
	mv "$W/out/node.new" "$W/out/node"
fi

# module archive, node-addon-api version, file it makes
module() {
	[ -f "$W/out/$3" ] && return
	local top=$W/mod/$1
	unpack "$W/dl/$1.tgz" "$top/node_modules/module"
	unpack "$W/dl/node-addon-api-$2.tgz" "$top/node_modules/node-addon-api"
	(
		cd "$top/node_modules/module"
		rm -rf prebuilds
		for patch in "$ROOT"/patches/"$1"-*.patch; do
			[ -f "$patch" ] && patch -p1 < "$patch"
		done
		mkdir -p "$W/bin" && ln -sf "$W/out/node" "$W/bin/node"
		PATH=$W/bin:$PATH node "$NODE/deps/npm/node_modules/node-gyp/bin/node-gyp.js" \
			rebuild --nodedir="$NODE" --jobs="$JOBS"
	)
	cp "$top/node_modules/module/build/Release/$3" "$W/out/$3"
}
module argon2-0.45.2 8.9.2 argon2.node
module vscode-sqlite3-5.1.12-vscode 8.9.2 vscode-sqlite3.node
module vscode-native-watchdog-1.4.6 7.1.1 watchdog.node
module vscode-spdlog-0.15.8 7.1.0 spdlog.node
module node-pty-1.2.0-beta.19 7.1.1 pty.node
module parcel-watcher-2.5.6 7.1.1 watcher.node

if [ ! -x "$W/out/rg" ]; then
	unpack "$W/dl/ripgrep-14.1.1.tar.gz" "$W/ripgrep"
	(
		cd "$W/ripgrep"
		export CARGO_TARGET_X86_64_UNKNOWN_LINUX_GNU_LINKER=$CC
		export RUSTFLAGS="-C link-arg=--sysroot=$("$CC" -print-sysroot)"
		# VS Code asks for PCRE2 when a search pattern looks ahead or behind.
		PCRE2_SYS_STATIC=1 cargo build --release --locked --features pcre2 -j"$JOBS"
	)
	cp "$W/ripgrep/target/release/rg" "$W/out/rg"
fi
ls -l "$W/out"
