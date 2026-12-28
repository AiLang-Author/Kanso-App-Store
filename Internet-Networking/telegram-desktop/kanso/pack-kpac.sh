#!/bin/sh
# Stage Telegram Desktop 7.1.3 on the shared Qt packages and write an
# unsigned .kpac. Does not sign and does not publish.
#
#   TG_TREE=/path/to/telegram QT_LIBS=/path/to/folder ./pack-kpac.sh
#
# TG_TREE holds the Telegram program and lib/ with its libraries. Only what
# Telegram itself links is taken from lib/; Qt and its plug-ins are not.
# QT_LIBS holds the qt6-base, qt6-svg, qt6-imageformats and bglstub packages.
# They are only read, for the names of the libraries they provide.
# The HaikuPorts recipe in the parent directory is not this build.
STORE_CATEGORY=Internet-Networking
set -eu
STORE=$(CDPATH= cd -- "$(dirname "$0")/../../.." && pwd)
BR=${KANSO_BR:-$HOME/kanso-br}/host/bin
KPAC_OUT=${KANSO_KPAC_OUT:-$HOME/kanso-kpac-out}

ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
TG_TREE=${TG_TREE:?set TG_TREE to the Telegram runtime}
QT_LIBS=${QT_LIBS:?set QT_LIBS to a folder with the shared Qt packages}
VERSION=7.1.3.2
STAGE=${STAGE:-$KPAC_OUT/work/telegram-stage}
OUT=${OUT:-$KPAC_OUT/telegram-desktop-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
CC=${CC:-$BR/x86_64-buildroot-linux-gnu-gcc}
PATCHELF=${PATCHELF:-$BR/patchelf}

for f in "$TG_TREE/Telegram" "$TG_TREE/lib" "$KPAC" "$CC" "$PATCHELF"; do
	[ -e "$f" ] || { echo "pack-kpac: missing $f" >&2; exit 1; }
done

rm -rf "$STAGE"
A=$STAGE/usr/lib/kanso/telegram
mkdir -p "$A/lib" "$STAGE/usr/bin" "$STAGE/usr/share/kanso/apps"
cp -L "$TG_TREE/Telegram" "$A/Telegram"
for so in libada.so.2 libavcodec.so.60 libavfilter.so.9 libavformat.so.60 \
	libavutil.so.58 liblz4.so.1 libminizip.so libopenal.so.1 \
	libopenh264.so.7 libopus.so.0 librnnoise.so libswresample.so.4 \
	libswscale.so.7 libudev.so.1 libxxhash.so.0; do
	cp -L "$TG_TREE/lib/$so" "$A/lib/$so"
done
find "$STAGE" -perm /7000 -exec chmod a-s,a-t {} +

# libbglstub.so has the BGLView functions the Qt platform plug-in needs. As
# a library of the program they are there when Qt loads the plug-in, and
# programs Telegram starts do not inherit a preload.
# The shared Qt comes first: an upgrade from 7.1.3.1 can leave that package's
# own Qt files behind, and they must not be loaded.
L=/usr/lib/kanso/lib
"$PATCHELF" --set-rpath '$ORIGIN' "$A"/lib/*
"$PATCHELF" --add-needed libbglstub.so "$A/Telegram"
"$PATCHELF" --set-rpath \
	"$L/qt6-base/lib:$L/qt6-svg/lib:$L/bglstub/lib:\$ORIGIN/lib" "$A/Telegram"

"$CC" -Wall -O2 -s -march=x86-64 -mtune=generic \
	-o "$STAGE/usr/bin/Telegram" "$ROOT/launcher.c"
chmod 755 "$STAGE/usr/bin/Telegram" "$A/Telegram" "$A"/lib/*
ln -s ../../../bin/Telegram "$STAGE/usr/share/kanso/apps/Telegram"

meta=$(mktemp)
provides=$(mktemp)
trap 'rm -f "$meta" "$provides"' EXIT
for p in qt6-base qt6-svg bglstub; do
	f=$(ls "$QT_LIBS/$p"-[0-9]*.kpac)
	"$KPAC" info "$f" | tr '\t' ' ' | grep '^provides so:' >> "$provides"
done
# Telegram uses private Qt functions: test it again when qt6-base moves to
# another Qt version.
cat > "$meta" << EOF
name telegram-desktop
version $VERSION
architecture x86_64
summary Telegram messenger
kind app
net yes
provides telegram-desktop = $VERSION
requires kanso_base >= 2026.4
requires qt6-base >= 6.10.3.3
requires qt6-svg >= 6.10.3
requires qt6-imageformats >= 6.10.3
requires bglstub >= 1.0.0
applet	Internet & Networking	Telegram	/usr/bin/Telegram
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --repo-provides "$provides" --stage "$STAGE" --append "$meta" \
	--origin "$STORE/Internet-Networking/telegram-desktop" \
	--private-dir usr/lib/kanso/telegram

rm -f "$OUT"
"$KPAC" create --stage "$STAGE" --meta "$meta" --output "$OUT"
"$KPAC" info "$OUT" | grep -v '^member'
ls -l "$OUT"
