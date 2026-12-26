#!/bin/sh
# Stage LibreOffice 24.8.7.2 and write an unsigned .kpac.
# Does not sign and does not publish.
#
#   LO_TREE=/path/to/instdir QT_TREE=/path/to/qt6 ./pack-kpac.sh
#
# LO_TREE is the install tree (program/, share/, and extra/ for libraries
# the base image does not have). QT_TREE is the Qt 6 runtime (lib/, plugins/).
# The HaikuPorts recipe in this directory is not the build that produced
# the store package.
STORE_CATEGORY=Productivity-Office
set -eu
STORE=$(CDPATH= cd -- "$(dirname "$0")/../../.." && pwd)
KPAC_OUT=${KANSO_KPAC_OUT:-$HOME/kanso-kpac-out}

ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
LO_TREE=${LO_TREE:?set LO_TREE to the LibreOffice instdir}
QT_TREE=${QT_TREE:?set QT_TREE to the Qt 6 runtime}
STAGE=${STAGE:-$KPAC_OUT/work/libreoffice-stage}
OUT=${OUT:-$KPAC_OUT/libreoffice-24.8.7.2-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
CC=${CC:-gcc}

[ -x "$LO_TREE/program/soffice.bin" ] || {
	echo "pack-kpac: missing $LO_TREE/program/soffice.bin" >&2
	exit 1
}
[ -d "$QT_TREE/lib" ] && [ -d "$QT_TREE/plugins" ] || {
	echo "pack-kpac: QT_TREE needs lib/ and plugins/" >&2
	exit 1
}
[ -x "$KPAC" ] || { echo "pack-kpac: kpac not found at $KPAC" >&2; exit 1; }

rm -rf "$STAGE"
mkdir -p "$STAGE/usr/lib/kanso/libreoffice/qt6" "$STAGE/usr/bin" \
	"$STAGE/usr/share/kanso/apps"

tar -C "$LO_TREE" -cf - . | tar -C "$STAGE/usr/lib/kanso/libreoffice" -xf -
tar -C "$QT_TREE" -cf - . | tar -C "$STAGE/usr/lib/kanso/libreoffice/qt6" -xf -

# Drop setuid and the sticky bit. kpac create rejects both.
find "$STAGE" -perm /7000 -exec chmod a-s,a-t {} +

"$CC" -O2 -s -march=x86-64 -mtune=generic \
	-o "$STAGE/usr/bin/LibreOffice" "$ROOT/launcher.c"
chmod 755 "$STAGE/usr/bin/LibreOffice"
ln -s ../../../bin/LibreOffice "$STAGE/usr/share/kanso/apps/LibreOffice"

meta=$(mktemp)
trap 'rm -f "$meta"' EXIT
cat > "$meta" << 'EOF'
name libreoffice
version 24.8.7.2
architecture x86_64
summary Office suite with Writer, Calc, Impress, Draw, Math, and Base
kind app
net no
provides libreoffice = 24.8.7.2
requires kanso_base >= 2026.4
applet	Productivity	LibreOffice	/usr/bin/LibreOffice
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$meta" --origin "$STORE/Productivity-Office/libreoffice" --private-dir usr/lib/kanso/libreoffice

rm -f "$OUT"
"$KPAC" create --stage "$STAGE" --meta "$meta" --output "$OUT"
"$KPAC" info "$OUT" | head -20
ls -l "$OUT"
