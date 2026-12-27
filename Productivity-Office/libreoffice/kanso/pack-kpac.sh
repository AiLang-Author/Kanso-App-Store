#!/bin/sh
# Stage LibreOffice 24.8.7.2.4 and write an unsigned .kpac.
# Does not sign and does not publish.
#
#   LO_TREE=/path/to/instdir QT_TREE=/path/to/qt6 BGLSTUB=/path/to/libbglstub.so \
#     CUPSLIB=/path/to/libcups.so.2 KANSO_SRC=/path/to/kanso ./pack-kpac.sh
#
# LO_TREE is the install tree (program/, share/, and extra/ for libraries
# the base image does not have). QT_TREE is the qt6-base library package,
# unpacked: its usr/lib/kanso/lib/qt6-base folder. It is only read. The
# package requires qt6-base, so the installer fetches Qt from the store.
# Libraries LibreOffice itself links (ICU 74, X11 through cairo) stay in
# extra/, because qt6-base does not promise to keep its own copies.
# BGLSTUB is libbglstub.so, which the launcher preloads: the Qt haiku
# plug-in uses BGLView functions no system library has.
# CUPSLIB is libcups.so.2 from Kanso's own image build. It is in the package
# because Kanso up to R4.1 has none, and LibreOffice does not start without
# it. There it finds no printers; later images print.
# KANSO_SRC is a Kanso OS checkout; the launcher uses its Locale Kit headers.
# The HaikuPorts recipe in this directory is not the build that produced
# the store package.
STORE_CATEGORY=Productivity-Office
set -eu
STORE=$(CDPATH= cd -- "$(dirname "$0")/../../.." && pwd)
KPAC_OUT=${KANSO_KPAC_OUT:-$HOME/kanso-kpac-out}

ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
LO_TREE=${LO_TREE:?set LO_TREE to the LibreOffice instdir}
QT_TREE=${QT_TREE:?set QT_TREE to the unpacked qt6-base folder}
BGLSTUB=${BGLSTUB:?set BGLSTUB to libbglstub.so}
CUPSLIB=${CUPSLIB:?set CUPSLIB to libcups.so.2 from the Kanso image build}
STAGE=${STAGE:-$KPAC_OUT/work/libreoffice-stage}
OUT=${OUT:-$KPAC_OUT/libreoffice-24.8.7.2.4-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
KANSO_SRC=${KANSO_SRC:?set KANSO_SRC to a Kanso OS checkout}
KANSO_BR=${KANSO_BR:-$HOME/kanso-br}
CXX=${CXX:-$KANSO_BR/host/bin/x86_64-buildroot-linux-gnu-g++}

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
mkdir -p "$STAGE/usr/lib/kanso/libreoffice/extra" "$STAGE/usr/bin" \
	"$STAGE/usr/share/kanso/apps"

tar -C "$LO_TREE" -cf - . | tar -C "$STAGE/usr/lib/kanso/libreoffice" -xf -

L=$STAGE/usr/lib/kanso/libreoffice
rm -rf "$L/qt6"
rm -f "$L"/extra/libQt6*
cp "$BGLSTUB" "$L/extra/libbglstub.so"
cp -L "$CUPSLIB" "$L/extra/libcups.so.2"
chmod 755 "$L/extra/libbglstub.so" "$L/extra/libcups.so.2"
readelf -d "$L/program/libvcllo.so" | grep -q 'libcups' \
	&& [ -f "$L/share/psprint/driver/SGENPRT.PS" ] || {
	echo "pack-kpac: this LO_TREE cannot print; use --enable-cups" >&2
	exit 1
}
# LibreOffice's own needs that the base image and LO_TREE lack.
for so in libicuuc.so.74 libicui18n.so.74 libicudata.so.74 libX11.so.6 \
	libxcb.so.1 libXau.so.6 libXdmcp.so.6 libbsd.so.0 libmd.so.0; do
	[ -e "$L/extra/$so" ] || cp -L "$QT_TREE/lib/$so" "$L/extra/$so"
done
QT_SONAMES=$(cd "$QT_TREE/lib" && ls libQt6*.so.6)
# The base image has GCC 13's libstdc++ and libgcc_s. One C++ runtime only.
rm -f "$L"/extra/libstdc++.so* "$L"/extra/libgcc_s.so*
# LibreOffice must be built with --disable-dconf. A libdconf from the build
# PC needs a newer GLib than Kanso has: the configuration library then does
# not load and soffice.bin aborts with a DeploymentException.
rm -f "$L"/extra/libdconf.so*
if readelf -d "$L/program/libconfigmgrlo.so" | grep -q 'libdconf' \
	|| grep -q 'dconf:' "$L/program/fundamentalrc"; then
	echo "pack-kpac: this LO_TREE was built with dconf; use --disable-dconf" >&2
	exit 1
fi
python3 "$STORE/App-Store-Scripts-Tools-Packager/kpac-self-contained.py" "$STAGE" \
	--requires "qt6-base $(for so in $QT_SONAMES; do printf "so:%s " "$so"; done)"

# Drop setuid and the sticky bit. kpac create rejects both.
find "$STAGE" -perm /7000 -exec chmod a-s,a-t {} +

"$CXX" -std=c++17 -Wall -Wno-multichar -O2 -s -march=x86-64 -mtune=generic \
	-I"$KANSO_SRC/src/kanso/libs/include/flat" -I"$KANSO_SRC/src/kanso/libs/include" \
	-o "$STAGE/usr/bin/LibreOffice" "$ROOT/launcher.cpp" \
	-Wl,--as-needed "$KANSO_BR/target/usr/lib/libbe.so" \
	-Wl,-rpath-link,"$KANSO_BR/target/usr/lib"
chmod 755 "$STAGE/usr/bin/LibreOffice"
ln -s ../../../bin/LibreOffice "$STAGE/usr/share/kanso/apps/LibreOffice"

meta=$(mktemp)
trap 'rm -f "$meta"' EXIT
cat > "$meta" << 'EOF'
name libreoffice
version 24.8.7.2.4
architecture x86_64
summary Office suite with Writer, Calc, Impress, Draw, Math, and Base
kind app
net no
provides libreoffice = 24.8.7.2.4
requires kanso_base >= 2026.4
requires qt6-base >= 6.10.3.2
applet	Productivity	LibreOffice	/usr/bin/LibreOffice
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
provides=$(mktemp)
trap 'rm -f "$meta" "$provides"' EXIT
printf 'so:%s\n' $QT_SONAMES > "$provides"
"$DEPS" --repo-provides "$provides" --stage "$STAGE" --append "$meta" --origin "$STORE/Productivity-Office/libreoffice" --private-dir usr/lib/kanso/libreoffice

rm -f "$OUT"
"$KPAC" create --stage "$STAGE" --meta "$meta" --output "$OUT"
"$KPAC" info "$OUT" | head -20
ls -l "$OUT"
