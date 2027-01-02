#!/bin/bash
# Pack VS Code into an unsigned .kpac: the code-server release with its
# compiled files replaced by what build.sh made, and the Kanso SDK plugin.
# Signing is a separate kpac-sign.sh, and this script does not publish.
#
# usage: VSCODE_WORK=<the folder build.sh used> ./pack-kpac.sh
STORE_CATEGORY=Development-Engineering
set -euo pipefail
export LC_ALL=C
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
STORE=$(CDPATH= cd -- "$ROOT/../.." && pwd)
TOOLS=$STORE/App-Store-Scripts-Tools-Packager
W=${VSCODE_WORK:?set VSCODE_WORK to the folder build.sh used}
PLUGIN=$STORE/Development-Engineering/kanso-sdk/vscode-plugin
HOST=${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin
T=$HOST/x86_64-buildroot-linux-gnu
VERSION=4.151.0
# VERSION is code-server's, the last number is ours.
PACKAGE=$VERSION.1
STAGE=$W/stage
META=$W/vs-code.kpacmeta
OUT=${VSCODE_KPAC_OUT:-$W/vs-code-$PACKAGE-x86_64.kpac}
KPAC=${KPAC:-kpac}

for each in node rg argon2.node vscode-sqlite3.node watchdog.node spdlog.node \
	pty.node watcher.node; do
	[ -f "$W/out/$each" ] || { echo "pack-kpac: $each is missing, run build.sh" >&2; exit 1; }
done

rm -rf "$STAGE"
P=$STAGE/usr/lib/kanso/vs-code
S=$P/code-server
V=$S/lib/vscode
LICENSES=$STAGE/usr/share/kanso/vs-code/licenses
mkdir -p "$S" "$LICENSES" "$STAGE/usr/bin" "$STAGE/usr/share/kanso/apps"
archive=code-server-$VERSION-linux-amd64.tar.gz
grep "^$archive " "$ROOT/SOURCES" | { read -r _ _ sum
	echo "$sum  $W/dl/$archive" | sha256sum -c - >/dev/null; }
gzip -dc "$W/dl/$archive" | tar -xf - -C "$S" --strip-components=1

# Optional parts that only exist compiled, or that Kanso cannot use. README.md
# says what each one did.
rm -rf "$V/extensions/copilot" "$V/node_modules/@microsoft/copilot-sdk-linux-x64" \
	"$V/node_modules/kerberos/build" \
	"$V/node_modules/@vscode/deviceid/build" \
	"$V/node_modules/@vscode/sandbox-runtime/vendor"
rm -f "$V/extensions/microsoft-authentication/dist/"{libmsalruntime.so,msal-node-runtime.node}
# Files for Windows.
find "$S" -type f \( -name '*win32*.node' -o -name '*.exe' -o -name '*.dll' \) -delete

# module folder, file
module() {
	rm -rf "$1/build"
	mkdir -p "$1/build/Release"
	cp "$W/out/$2" "$1/build/Release/$2"
}
module "$S/node_modules/argon2" argon2.node
module "$V/node_modules/@vscode/sqlite3" vscode-sqlite3.node
module "$V/node_modules/@vscode/native-watchdog" watchdog.node
module "$V/node_modules/@vscode/spdlog" spdlog.node
module "$V/node_modules/node-pty" pty.node
module "$V/node_modules/@parcel/watcher" watcher.node
rm -rf "$V/node_modules/@vscode/ripgrep-universal/bin"
install -D -m755 "$W/out/rg" "$V/node_modules/@vscode/ripgrep-universal/bin/linux-x64/rg"
install -m755 "$W/out/node" "$S/lib/node"
find "$STAGE" -type f \( -name '*.node' -o -name rg -o -path '*/lib/node' \) \
	-exec "$T-strip" --strip-unneeded {} +

install -m755 "$ROOT/kanso/vscode.sh" "$P/"
install -m644 "$ROOT/kanso/settings.json" "$ROOT/kanso/login.json" "$P/"
python3 -I "$PLUGIN/pack-vsix.py" "$P"
cp "$ROOT"/licenses/* "$LICENSES/"
cp "$PLUGIN/LICENSE" "$LICENSES/LICENSE.kanso-sdk-plugin"

"$T-gcc" -O2 -s -Wall -march=x86-64 -mtune=generic -o "$STAGE/usr/bin/VSCode" \
	"$ROOT/kanso/VSCode.c"
# Its identity and icon go into the program. At each start Kanso writes the
# attributes of /usr/bin anew from there, and drops what it does not find.
python3 -I "$ROOT/kanso/icon.py" "$W/vs-code.hvif"
python3 -I - "$W/vs-code.hvif" > "$W/VSCode.rdef" << 'PY'
import sys
print('resource app_signature "application/x-vnd.Kanso-VSCodeLauncher";')
print('resource app_flags B_MULTIPLE_LAUNCH | B_BACKGROUND_APP | B_ARGV_ONLY;')
print('resource vector_icon $"%s";' % open(sys.argv[1], "rb").read().hex().upper())
PY
"$HOST/kanso-rc" -o "$W/VSCode.rsrc" "$W/VSCode.rdef"
"$T-objcopy" --add-section ".kanso.rsrc=$W/VSCode.rsrc" \
	--set-section-flags .kanso.rsrc=readonly,noload "$STAGE/usr/bin/VSCode"
ln -s ../../../bin/VSCode "$STAGE/usr/share/kanso/apps/VSCode"

find "$STAGE" -type d -exec chmod 755 {} +
find "$STAGE" -type f ! -perm -100 -exec chmod 644 {} +
find "$STAGE" -type f -perm -100 -exec chmod 755 {} +
python3 -I "$TOOLS/kpac-self-contained.py" "$STAGE"

cat > "$META" << END
name vs-code
version $PACKAGE
architecture x86_64
summary Code editor with the Kanso SDK plugin, ready to use
kind app
net yes
provides vs-code = $PACKAGE
requires kanso_base >= 2026.4.2
requires chromium >= 162
applet	Development	VS Code	/usr/bin/VSCode
END
# The same as attributes, for the time until the next start.
python3 -I - "$W/vs-code.hvif" >> "$META" << 'PY'
import sys
for name, kind, value in (
        ("ICON", b"VICN", open(sys.argv[1], "rb").read()),
        ("APP_SIG", b"MIMS", b"application/x-vnd.Kanso-VSCodeLauncher\0"),
        ("TYPE", b"MIMS", b"application/x-vnd.be-elfexecutable\0"),
        ("APP_FLAGS", b"APPF", b"\x0d\0\0\0")):
    print("attr\tusr/bin/VSCode\tBEOS:%s\t%s\t%s" % (name, kind.hex(), value.hex()))
PY
"$TOOLS/kpac-deps.sh" --stage "$STAGE" --append "$META" --origin "$ROOT" \
	--private-dir usr/lib/kanso/vs-code
rm -f "$OUT"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT" | grep -v '^member' | head -20
echo "unsigned $OUT"
