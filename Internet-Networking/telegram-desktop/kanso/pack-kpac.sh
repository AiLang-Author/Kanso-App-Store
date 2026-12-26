#!/bin/sh
# Stage Telegram Desktop 7.1.3 and write an unsigned .kpac.
# Does not sign and does not publish.
#
#   TG_TREE=/path/to/telegram QT_TREE=/path/to/qt6 ./pack-kpac.sh
#
# TG_TREE holds Telegram, lib/, and plugins/. QT_TREE holds lib/ and
# plugins/ (platforms/libqhaiku.so and tls/libqopensslbackend.so).
# The HaikuPorts recipe in this directory is not the build that produced
# the store package.
STORE_CATEGORY=Internet-Networking
set -eu
STORE=$(CDPATH= cd -- "$(dirname "$0")/../../.." && pwd)
KPAC_OUT=${KANSO_KPAC_OUT:-$HOME/kanso-kpac-out}

ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
TG_TREE=${TG_TREE:?set TG_TREE to the Telegram runtime}
QT_TREE=${QT_TREE:?set QT_TREE to the Qt 6 runtime}
STAGE=${STAGE:-$KPAC_OUT/work/telegram-stage}
OUT=${OUT:-$KPAC_OUT/telegram-desktop-7.1.3-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
CC=${CC:-gcc}

[ -x "$TG_TREE/Telegram" ] || {
	echo "pack-kpac: missing $TG_TREE/Telegram" >&2
	exit 1
}
[ -d "$QT_TREE/lib" ] && [ -d "$QT_TREE/plugins/platforms" ] || {
	echo "pack-kpac: QT_TREE needs lib/ and plugins/platforms/" >&2
	exit 1
}
[ -f "$QT_TREE/plugins/tls/libqopensslbackend.so" ] || {
	echo "pack-kpac: QT_TREE needs plugins/tls/libqopensslbackend.so" >&2
	exit 1
}
[ -x "$KPAC" ] || { echo "pack-kpac: kpac not found at $KPAC" >&2; exit 1; }

rm -rf "$STAGE"
mkdir -p "$STAGE/usr/lib/kanso/telegram/qt6" "$STAGE/usr/bin" \
	"$STAGE/usr/share/kanso/apps"

tar -C "$TG_TREE" -cf - . | tar -C "$STAGE/usr/lib/kanso/telegram" -xf -
tar -C "$QT_TREE" -cf - . | tar -C "$STAGE/usr/lib/kanso/telegram/qt6" -xf -

# Drop setuid and the sticky bit. kpac create rejects both.
find "$STAGE" -perm /7000 -exec chmod a-s,a-t {} +

"$CC" -O2 -s -march=x86-64 -mtune=generic \
	-o "$STAGE/usr/bin/Telegram" "$ROOT/launcher.c"
chmod 755 "$STAGE/usr/bin/Telegram"
ln -s ../../../bin/Telegram "$STAGE/usr/share/kanso/apps/Telegram"

meta=$(mktemp)
trap 'rm -f "$meta"' EXIT
cat > "$meta" << 'EOF'
name telegram-desktop
version 7.1.3
architecture x86_64
summary Telegram messenger
kind app
net yes
provides telegram-desktop = 7.1.3
requires kanso_base >= 2026.4
applet	Internet & Networking	Telegram	/usr/bin/Telegram
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$meta" --origin "$STORE/Internet-Networking/telegram-desktop" --private-dir usr/lib/kanso/telegram

rm -f "$OUT"
"$KPAC" create --stage "$STAGE" --meta "$meta" --output "$OUT"
"$KPAC" info "$OUT" | head -30
ls -l "$OUT"
