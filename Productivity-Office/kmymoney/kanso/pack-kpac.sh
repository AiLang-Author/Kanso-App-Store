#!/bin/sh
# Stage KMyMoney 5.2.2 and write an unsigned .kpac.
# Does not sign and does not publish.
#
#   KMM_TREE=/path/to/app QT_TREE=/path/to/qt6 ./pack-kpac.sh
#
# KMM_TREE holds bin/kmymoney, lib/libkf6qt.so*, and
# lib/plugins/kmymoney_plugins/. QT_TREE holds lib/ and plugins/
# (platforms/libqhaiku.so, sqldrivers, tls). Libraries that the base
# image already provides stay out of both trees.
# The HaikuPorts recipe in the parent directory is not this build.
STORE_CATEGORY=Productivity-Office
set -eu
STORE=$(CDPATH= cd -- "$(dirname "$0")/../../.." && pwd)
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
KPAC_OUT=${KANSO_KPAC_OUT:-$HOME/kanso-kpac-out}

ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
KMM_TREE=${KMM_TREE:?set KMM_TREE to the KMyMoney runtime}
QT_TREE=${QT_TREE:?set QT_TREE to the Qt 6 runtime}
STAGE=${STAGE:-$KPAC_OUT/work/kmymoney-stage}
OUT=${OUT:-$KPAC_OUT/kmymoney-5.2.2-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
CC=${CC:-gcc}
PATCHELF=${PATCHELF:-}
if [ -z "$PATCHELF" ]; then
	PATCHELF=$(command -v patchelf || true)
fi
if [ -z "$PATCHELF" ] && [ -x $BR/host/bin/patchelf ]; then
	PATCHELF=$BR/host/bin/patchelf
fi

[ -x "$KMM_TREE/bin/kmymoney" ] || {
	echo "pack-kpac: missing $KMM_TREE/bin/kmymoney" >&2
	exit 1
}
[ -f "$KMM_TREE/lib/libkf6qt.so.6.1.0" ] || {
	echo "pack-kpac: missing libkf6qt.so.6.1.0" >&2
	exit 1
}
[ -d "$QT_TREE/lib" ] && [ -f "$QT_TREE/plugins/platforms/libqhaiku.so" ] || {
	echo "pack-kpac: QT_TREE needs lib/ and plugins/platforms/libqhaiku.so" >&2
	exit 1
}
[ -x "$KPAC" ] || { echo "pack-kpac: kpac not found at $KPAC" >&2; exit 1; }
[ -n "$PATCHELF" ] && [ -x "$PATCHELF" ] || {
	echo "pack-kpac: patchelf not found" >&2
	exit 1
}

rm -rf "$STAGE"
mkdir -p "$STAGE/usr/lib/kanso/kmymoney/bin" \
	"$STAGE/usr/lib/kanso/kmymoney/lib/plugins" \
	"$STAGE/usr/lib/kanso/kmymoney/plugins" \
	"$STAGE/usr/bin" "$STAGE/usr/share/kanso/apps"

cp -a "$KMM_TREE/bin/kmymoney" "$STAGE/usr/lib/kanso/kmymoney/bin/kmymoney"
cp -a "$KMM_TREE/lib/libkf6qt.so.6.1.0" "$STAGE/usr/lib/kanso/kmymoney/lib/"
ln -s libkf6qt.so.6.1.0 "$STAGE/usr/lib/kanso/kmymoney/lib/libkf6qt.so.6"
# CSV and QIF abort during load. See HOLES.md.
mkdir -p "$STAGE/usr/lib/kanso/kmymoney/lib/plugins/kmymoney_plugins"
tar -C "$KMM_TREE/lib/plugins/kmymoney_plugins" \
	--exclude=csvexporter.so --exclude=csvimporter.so \
	--exclude=qifexporter.so --exclude=qifimporter.so \
	--exclude=held \
	-cf - . | tar -C "$STAGE/usr/lib/kanso/kmymoney/lib/plugins/kmymoney_plugins" -xf -
tar -C "$QT_TREE/lib" -cf - . | tar -C "$STAGE/usr/lib/kanso/kmymoney/lib" -xf -
tar -C "$QT_TREE/plugins" -cf - . | tar -C "$STAGE/usr/lib/kanso/kmymoney/plugins" -xf -

find "$STAGE" -perm /7000 -exec chmod a-s,a-t {} +

# One directory for the app, the stand-in, and the private Qt libs.
python3 - "$PATCHELF" "$STAGE" << 'PY'
import os, subprocess, sys
patchelf, root = sys.argv[1:]
lib = "/usr/lib/kanso/kmymoney/lib"
for dirpath, dirnames, filenames in os.walk(root):
    for name in filenames:
        path = os.path.join(dirpath, name)
        if os.path.islink(path):
            continue
        try:
            with open(path, "rb") as fh:
                if fh.read(4) != b"\x7fELF":
                    continue
        except OSError:
            continue
        subprocess.check_call([patchelf, "--set-rpath", lib, path])
PY

"$CC" -O2 -s -march=x86-64 -mtune=generic \
	-o "$STAGE/usr/bin/KMyMoney" "$ROOT/launcher.c"
chmod 755 "$STAGE/usr/bin/KMyMoney" "$STAGE/usr/lib/kanso/kmymoney/bin/kmymoney"
ln -s ../../../bin/KMyMoney "$STAGE/usr/share/kanso/apps/KMyMoney"

meta=$(mktemp)
trap 'rm -f "$meta"' EXIT
cat > "$meta" << 'EOF'
name kmymoney
version 5.2.2
architecture x86_64
summary Personal finance manager (unknown quality)
kind app
net yes
provides kmymoney = 5.2.2
requires kanso_base >= 2026.4
applet	Productivity	KMyMoney	/usr/bin/KMyMoney
EOF

DEPS=${KANSO_DEPS:-$STORE/appstore/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$meta" --origin "$STORE/Productivity-Office/kmymoney" --private-dir usr/lib/kanso/kmymoney

rm -f "$OUT"
"$KPAC" create --stage "$STAGE" --meta "$meta" --output "$OUT"
"$KPAC" info "$OUT" | head -30
ls -l "$OUT"
