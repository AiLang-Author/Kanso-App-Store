#!/bin/sh
# Stage KMyMoney 5.2.2.3 on the shared Qt packages and write an unsigned
# .kpac. Does not sign and does not publish.
#
#   KMM_TREE=/path/to/kmymoney QT_LIBS=/path/to/folder ./pack-kpac.sh
#
# KMM_TREE holds bin/kmymoney, lib/libkf6qt.so*, lib/libkmm_*.so* and
# lib/plugins/kmymoney_plugins/: a build tree, or usr/lib/kanso/kmymoney from
# an unpacked 5.2.2.2 package. Only KMyMoney's own files are taken from it.
# QT_LIBS holds the qt6-base, qt6-svg and bglstub packages. They are only
# read, for the names of the libraries they provide.
# The HaikuPorts recipe in the parent directory is not this build.
STORE_CATEGORY=Productivity-Office
set -eu
STORE=$(CDPATH= cd -- "$(dirname "$0")/../../.." && pwd)
BR=${KANSO_BR:-$HOME/kanso-br}/host/bin
KPAC_OUT=${KANSO_KPAC_OUT:-$HOME/kanso-kpac-out}

ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
KMM_TREE=${KMM_TREE:?set KMM_TREE to the KMyMoney runtime}
QT_LIBS=${QT_LIBS:?set QT_LIBS to a folder with the shared Qt packages}
VERSION=5.2.2.3
STAGE=${STAGE:-$KPAC_OUT/work/kmymoney-stage}
OUT=${OUT:-$KPAC_OUT/kmymoney-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
CC=${CC:-$BR/x86_64-buildroot-linux-gnu-gcc}
PATCHELF=${PATCHELF:-$BR/patchelf}

for f in "$KMM_TREE/bin/kmymoney" "$KMM_TREE/lib/libkf6qt.so.6.1.0" \
	"$KMM_TREE/lib/plugins/kmymoney_plugins" "$KPAC" "$CC" "$PATCHELF"; do
	[ -e "$f" ] || { echo "pack-kpac: missing $f" >&2; exit 1; }
done

rm -rf "$STAGE"
A=$STAGE/usr/lib/kanso/kmymoney
mkdir -p "$A/bin" "$A/lib/plugins" "$A/share/kxmlgui5/kmymoney" \
	"$STAGE/usr/bin" "$STAGE/usr/share/kanso/apps"

cp -a "$KMM_TREE/bin/kmymoney" "$A/bin/kmymoney"
# The shared kmm_* libraries hold the one pluginInterfaces() object. Only the
# files the loader opens: no *.so links for developers, no gdb scripts.
for f in "$KMM_TREE"/lib/libkf6qt.so.* "$KMM_TREE"/lib/libkmm_*.so.* \
	"$KMM_TREE"/lib/libonlinetask_interfaces.so.*; do
	case $f in *.py) ;; *) cp -a "$f" "$A/lib/" ;; esac
done
tar -C "$KMM_TREE/lib/plugins" --exclude=held -cf - kmymoney_plugins \
	| tar -C "$A/lib/plugins" -xf -
# Without kmymoneyui.rc the window has no menu bar. These files are
# unchanged from the KMyMoney 5.2.2 source.
install -m 644 "$ROOT"/menus/*.rc "$A/share/kxmlgui5/kmymoney/"
find "$STAGE" -perm /7000 -exec chmod a-s,a-t {} +

# libkf6qt.so names two OpenGL libraries it uses nothing from.
if nm -D --undefined-only "$A/lib/libkf6qt.so.6.1.0" | grep -qE ' (gl|egl)[A-Z]'; then
	echo "pack-kpac: libkf6qt.so uses OpenGL now" >&2
	exit 1
fi
"$PATCHELF" --remove-needed libGLX.so.0 --remove-needed libOpenGL.so.0 \
	"$A/lib/libkf6qt.so.6.1.0"

# libbglstub.so has the BGLView functions the Qt platform plug-in needs. As
# a library of the program they are there when Qt loads the plug-in, and
# programs KMyMoney starts do not inherit a preload.
"$PATCHELF" --add-needed libbglstub.so "$A/bin/kmymoney"
# The shared Qt comes first: an upgrade from 5.2.2.2 can leave that package's
# own Qt files behind, and they must not be loaded.
L=/usr/lib/kanso/lib
find "$A" -type f \( -name '*.so*' -o -name kmymoney \) -exec "$PATCHELF" \
	--set-rpath "$L/qt6-base/lib:/usr/lib/kanso/kmymoney/lib" {} \;
"$PATCHELF" --set-rpath \
	"$L/qt6-base/lib:$L/bglstub/lib:/usr/lib/kanso/kmymoney/lib" "$A/bin/kmymoney"

"$CC" -Wall -O2 -s -march=x86-64 -mtune=generic \
	-o "$STAGE/usr/bin/KMyMoney" "$ROOT/launcher.c"
chmod 755 "$STAGE/usr/bin/KMyMoney" "$A/bin/kmymoney"
ln -s ../../../bin/KMyMoney "$STAGE/usr/share/kanso/apps/KMyMoney"

meta=$(mktemp)
provides=$(mktemp)
trap 'rm -f "$meta" "$provides"' EXIT
for p in qt6-base qt6-svg bglstub; do
	f=$(ls "$QT_LIBS/$p"-[0-9]*.kpac)
	"$KPAC" info "$f" | tr '\t' ' ' | grep '^provides so:' >> "$provides"
done
# The icons are SVG files; Qt draws them with the qt6-svg plug-ins.
# KMyMoney uses a few private Qt functions: test it again when qt6-base
# moves to another Qt version.
cat > "$meta" << EOF
name kmymoney
version $VERSION
architecture x86_64
summary Personal finance manager (unknown quality)
kind app
net yes
provides kmymoney = $VERSION
requires kanso_base >= 2026.4
requires qt6-base >= 6.10.3.2
requires qt6-svg >= 6.10.3
requires bglstub >= 1.0.0
applet	Productivity	KMyMoney	/usr/bin/KMyMoney
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --repo-provides "$provides" --stage "$STAGE" --append "$meta" \
	--origin "$STORE/Productivity-Office/kmymoney" \
	--private-dir usr/lib/kanso/kmymoney

rm -f "$OUT"
"$KPAC" create --stage "$STAGE" --meta "$meta" --output "$OUT"
"$KPAC" info "$OUT" | grep -v '^member'
ls -l "$OUT"
