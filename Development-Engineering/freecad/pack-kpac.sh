#!/bin/bash
# Pack the FreeCAD that scripts/ built into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> FREECAD_WORK=<the freecad work folder>
#        FREECAD_INSTALL=<the installed FreeCAD> ./pack-kpac.sh
#
# FREECAD_WORK holds build/, prefix/ and the parts that scripts/build-extras.sh
# made. Qt is not packed: it comes from qt6-base and qt6-svg.
STORE_CATEGORY=Development-Engineering
set -euo pipefail
export LC_ALL=C
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
STORE=$(CDPATH= cd -- "$ROOT/../.." && pwd)
TMP=${TMPDIR:-/tmp}
WORK=${FREECAD_WORK:?set FREECAD_WORK to the freecad work folder}
INSTALL=${FREECAD_INSTALL:?set FREECAD_INSTALL to the installed FreeCAD, the folder with bin/ and Mod/}
PIVY=${PIVY_TREE:?set PIVY_TREE to the site-packages/pivy that was built}
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
QT=${QT_TREE:?set QT_TREE to the folder that has qt6-base/ and qt6-svg/, unpacked}
TOOL=$BR/host/bin/x86_64-buildroot-linux-gnu
STAGE=${FREECAD_STAGE:-$TMP/freecad-kpac-stage}
VERSION=1.1.4.1
OUT=${FREECAD_KPAC_OUT:-$TMP/freecad-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta
PROVIDES=$STAGE.provides

for each in "$INSTALL/bin/FreeCAD" "$WORK/occt-tkernel/libTKernel.so.7.8.1" \
	"$WORK/uitools13/lib/libQt6UiTools.so.6" "$WORK/numpy-out/py/numpy" \
	"${PYSIDE_SITE:-$WORK/pyside13/lib/python3.11/site-packages}/PySide6" "$WORK/python13/yaml" \
	"$PIVY/_coin.so" "$QT/qt6-base/lib/libQt6Core.so.6" "$QT/qt6-svg/lib/libQt6Svg.so.6"; do
	[ -e "$each" ] || { echo "pack-kpac: missing $each" >&2; exit 1; }
done

rm -rf "$STAGE"
P=$STAGE/usr/lib/kanso/freecad
LICENSES=$P/licenses
mkdir -p "$P/extra" "$LICENSES" "$STAGE/usr/bin" "$STAGE/usr/share/kanso/apps"

cp -r "$INSTALL/." "$P/"
# Files for building against FreeCAD, and for Linux desktops.
rm -rf "$P/include" "$P/lib64/cmake" "$P/bin/freecad-thumbnailer"
rm -f "$P"/lib64/*.a
for each in 3Dconnexion applications metainfo mime pkgconfig thumbnailers pixmaps; do
	rm -rf "$P/share/$each"
done

# FreeCAD puts Ext on Python's search path. The image's Python has no zlib,
# expat or xml module.
SITE=${PYSIDE_SITE:-$WORK/pyside13/lib/python3.11/site-packages}
cp -r "$SITE/PySide6" "$SITE/shiboken6" "$P/Ext/"
cp -P "$SITE"/../../lib{pyside6,shiboken6}.*so* "$P/lib64/"
rm -rf "$P/Ext/PySide6/support/generate_pyi.py" "$P"/Ext/{PySide6,shiboken6}/*.pyi
cp -r "$PIVY" "$P/Ext/pivy"
cp -r "$WORK/numpy-out/py/numpy" "$P/Ext/"
cp -r "$WORK"/python13/{yaml,xml,packaging,ply,defusedxml} "$WORK"/python13/*.so "$P/Ext/"
rm -rf "$P/Ext/numpy/f2py" "$P/Ext/numpy/core/include" "$P/Ext/numpy/core/lib" \
	"$P/Ext/numpy/random/lib"
find "$P/Ext/numpy" -type d -name tests -prune -exec rm -rf {} +
find "$P" -type d -name __pycache__ -prune -exec rm -rf {} +

# The libraries FreeCAD links, and theirs, until nothing new turns up.
for so in $(find "$WORK/prefix/lib" "$WORK/prefix/lib64" -maxdepth 1 -name '*.so*' -printf '%p\n'); do
	echo "$(basename "$so") $so"
done | sort > "$STAGE.available"
while :; do
	added=0
	for so in $(find "$P" -type f \( -name '*.so*' -o -path '*/bin/*' \) -print0 \
			| xargs -0 "$TOOL-readelf" -d 2> /dev/null \
			| sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' | sort -u); do
		[ -e "$P/extra/$so" ] && continue
		[ -e "$P/lib64/$so" ] && continue
		from=$(awk -v n="$so" '$1 == n { print $2; exit }' "$STAGE.available")
		case "$so" in
			libTKernel.so.*) from=$WORK/occt-tkernel/libTKernel.so.7.8.1 ;;
			libQt6UiTools.so.*) from=$WORK/uitools13/lib/$so ;;
		esac
		[ -n "$from" ] || continue
		cp -L "$from" "$P/extra/$so"
		added=1
	done
	[ $added = 1 ] || break
done
rm -f "$STAGE.available"

find "$P" -type f \( -name '*.so*' -o -path '*/bin/*' \) | while read -r file; do
	head -c 4 "$file" | grep -q ELF || continue
	"$TOOL-strip" --strip-unneeded "$file"
	chmod 755 "$file"
done

"$TOOL-gcc" -O2 -s -Wall -march=x86-64 -mtune=generic -o "$STAGE/usr/bin/FreeCAD" \
	"$ROOT/kanso/launcher.c"
ln -s FreeCAD "$STAGE/usr/bin/FreeCADCmd"
ln -s ../../../bin/FreeCAD "$STAGE/usr/share/kanso/apps/FreeCAD"

# Each program and library finds the others through its own RUNPATH.
{
	for lib in qt6-base qt6-svg; do
		(cd "$QT/$lib/lib" && ls libQt6*.so.6)
	done
} | sort -u | sed 's/^/so:/' > "$PROVIDES"
python3 -I "$STORE/App-Store-Scripts-Tools-Packager/kpac-self-contained.py" "$STAGE" \
	--requires "qt6-base qt6-svg $(tr '\n' ' ' < "$PROVIDES")"

for each in "$ROOT"/licenses/*; do
	cp "$each" "$LICENSES/"
done
# The installer refuses an app that has a file anywhere else.
outside=$(cd "$STAGE" && find . ! -type d ! -path './usr/bin/*' \
	! -path './usr/lib/kanso/*' ! -path './usr/share/kanso/*')
[ -z "$outside" ] || { echo "pack-kpac: not allowed in a package: $outside" >&2; exit 1; }
find "$STAGE" -type d -exec chmod 755 {} +
find "$STAGE" -type f ! -perm -100 -exec chmod 644 {} +
find "$STAGE" -perm /7000 -exec chmod a-s,a-t {} +

cat > "$META" << EOF
name freecad
version $VERSION
architecture x86_64
summary Design parts and buildings in 3D
kind app
net yes
provides freecad = $VERSION
requires kanso_base >= 2026.4
requires qt6-base >= 6.10.3.4
requires qt6-svg >= 6.10.3
applet	Development	FreeCAD	/usr/bin/FreeCAD
EOF
DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --repo-provides "$PROVIDES" --stage "$STAGE" --append "$META" \
	--origin "$ROOT" --private-dir usr/lib/kanso/freecad
rm -f "$PROVIDES"

rm -f "$OUT"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT" | grep -v '^member'
echo "unsigned $OUT"
