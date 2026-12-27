#!/bin/sh
# Stage KMyMoney 5.2.2.2 and write an unsigned .kpac.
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
OUT=${OUT:-$KPAC_OUT/r4/kmymoney-5.2.2.2-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
if [ -z "${CC:-}" ] && [ -x "$HOME/kanso-br/host/bin/x86_64-buildroot-linux-gnu-gcc" ]; then
	CC=$HOME/kanso-br/host/bin/x86_64-buildroot-linux-gnu-gcc
fi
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
# Shared kmm_* libraries hold the one pluginInterfaces() object.
find "$KMM_TREE/lib" -maxdepth 1 -name '*.so*' ! -type d -exec cp -a {} "$STAGE/usr/lib/kanso/kmymoney/lib/" \;
mkdir -p "$STAGE/usr/lib/kanso/kmymoney/lib/plugins/kmymoney_plugins"
tar -C "$KMM_TREE/lib/plugins/kmymoney_plugins" \
	--exclude=held \
	-cf - . | tar -C "$STAGE/usr/lib/kanso/kmymoney/lib/plugins/kmymoney_plugins" -xf -
tar -C "$QT_TREE/lib" -cf - . | tar -C "$STAGE/usr/lib/kanso/kmymoney/lib" -xf -
tar -C "$QT_TREE/plugins" -cf - . | tar -C "$STAGE/usr/lib/kanso/kmymoney/plugins" -xf -

# The haiku platform is what the launcher selects. Wayland, EGLFS and
# linuxfb need sonames this base image does not provide.
rm -f "$STAGE/usr/lib/kanso/kmymoney/lib"/libQt6Wayland* \
	"$STAGE/usr/lib/kanso/kmymoney/lib"/libQt6Wl* \
	"$STAGE/usr/lib/kanso/kmymoney/lib"/libQt6Egl*
rm -rf "$STAGE/usr/lib/kanso/kmymoney/plugins/wayland-decoration-client" \
	"$STAGE/usr/lib/kanso/kmymoney/plugins/wayland-graphics-integration-client" \
	"$STAGE/usr/lib/kanso/kmymoney/plugins/wayland-shell-integration" \
	"$STAGE/usr/lib/kanso/kmymoney/plugins/egldeviceintegrations"
rm -f "$STAGE/usr/lib/kanso/kmymoney/plugins/platforms"/libqwayland.so \
	"$STAGE/usr/lib/kanso/kmymoney/plugins/platforms"/libqeglfs.so \
	"$STAGE/usr/lib/kanso/kmymoney/plugins/platforms"/libqlinuxfb.so \
	"$STAGE/usr/lib/kanso/kmymoney/plugins/platforms"/libqminimalegl.so
# No GTK in this package. Evdev input plugins need libudev, which the
# base image does not provide.
rm -f "$STAGE/usr/lib/kanso/kmymoney/plugins/platformthemes"/libqgtk3.so \
	"$STAGE/usr/lib/kanso/kmymoney/plugins/generic"/libqevdevkeyboardplugin.so \
	"$STAGE/usr/lib/kanso/kmymoney/plugins/generic"/libqevdevmouseplugin.so \
	"$STAGE/usr/lib/kanso/kmymoney/plugins/generic"/libqevdevtabletplugin.so \
	"$STAGE/usr/lib/kanso/kmymoney/plugins/generic"/libqevdevtouchplugin.so

# Qt needs sonames the base image does not provide (GLVND, ICU, PCRE2,
# HarfBuzz, D-Bus). A jailed program resolves them from this RUNPATH.
vendor_kpac() {
	src=$1
	[ -f "$src" ] || { echo "pack-kpac: missing $src" >&2; exit 1; }
	dest=$(mktemp -d)
	"$KPAC" extract --dest "$dest" "$src"
	find "$dest" -type f -name '*.so*' -exec cp -a {} \
		"$STAGE/usr/lib/kanso/kmymoney/lib/" \;
	find "$dest" -type l -name '*.so*' | while read -r link; do
		ln -sfn "$(basename "$(readlink "$link")")" \
			"$STAGE/usr/lib/kanso/kmymoney/lib/$(basename "$link")"
	done
	rm -rf "$dest"
}
for name in \
	libglvnd-1.7.0 \
	icu74-74.2 \
	pcre2-16-10.42 \
	harfbuzz-8.3.0 \
	graphite2-1.3.14 \
	brotli-1.1.0 \
	dbus-1.14.10 \
	libsystemd-255.4 \
	libcap-2.66 \
	libgcrypt20-1.10.3 \
	libgpg-error-1.47 \
	liblz4-1.9.4 \
	liblzma-5.4.5 \
	bglstub-1.0.0
do
	vendor_kpac "$KPAC_OUT/r4/${name}-x86_64.kpac"
done

# Without kmymoneyui.rc the window has no menu bar. These files are
# unchanged from the KMyMoney 5.2.2 source.
mkdir -p "$STAGE/usr/lib/kanso/kmymoney/share/kxmlgui5/kmymoney"
install -m 644 "$ROOT"/menus/*.rc \
	"$STAGE/usr/lib/kanso/kmymoney/share/kxmlgui5/kmymoney/"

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
                hdr = fh.read(18)
        except OSError:
            continue
        # Relocatable objects (.o) are ELF too. patchelf only accepts
        # executables and shared objects.
        if len(hdr) < 18 or hdr[:4] != b"\x7fELF":
            continue
        if int.from_bytes(hdr[16:18], "little") not in (2, 3):
            continue
        subprocess.check_call([patchelf, "--set-rpath", lib, path])
PY

# The haiku platform plugin uses four BGLView functions that no system
# library has. Without libbglstub.so it cannot load and KMyMoney exits
# before its first window. Name it in the plugin so the loader finds it.
QHAIKU=$STAGE/usr/lib/kanso/kmymoney/plugins/platforms/libqhaiku.so
"$PATCHELF" --remove-needed libbglstub.so "$QHAIKU"
"$PATCHELF" --add-needed libbglstub.so "$QHAIKU"
[ -f "$STAGE/usr/lib/kanso/kmymoney/lib/libbglstub.so" ] || {
	echo "pack-kpac: libbglstub.so is not in the stage" >&2
	exit 1
}

"$CC" -O2 -s -march=x86-64 -mtune=generic \
	-o "$STAGE/usr/bin/KMyMoney" "$ROOT/launcher.c"
chmod 755 "$STAGE/usr/bin/KMyMoney" "$STAGE/usr/lib/kanso/kmymoney/bin/kmymoney"
ln -s ../../../bin/KMyMoney "$STAGE/usr/share/kanso/apps/KMyMoney"

meta=$(mktemp)
trap 'rm -f "$meta"' EXIT
cat > "$meta" << 'EOF'
name kmymoney
version 5.2.2.2
architecture x86_64
summary Personal finance manager (unknown quality)
kind app
net yes
provides kmymoney = 5.2.2.2
requires kanso_base >= 2026.4
applet	Productivity	KMyMoney	/usr/bin/KMyMoney
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$meta" --origin "$STORE/Productivity-Office/kmymoney" --private-dir usr/lib/kanso/kmymoney

rm -f "$OUT"
"$KPAC" create --stage "$STAGE" --meta "$meta" --output "$OUT"
"$KPAC" info "$OUT" | head -30
ls -l "$OUT"
