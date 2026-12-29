#!/bin/bash
# Pack the Big Bubble Muff that build.sh made into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
BUILD=${BBM_OUT:-${KANSO_SOURCES_DIR:-$STORE/sources}/big-bubble-muff-build}
BUNDLE=$BUILD/plugin/VST3/Release/BigBubbleMuff.vst3
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${BBM_STAGE:-$TMP/big-bubble-muff-kpac-stage}
VERSION=0.1.0.2
OUT=${BBM_KPAC_OUT:-$BUILD/big-bubble-muff-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

[ -f "$BUNDLE/Contents/x86_64-haiku/BigBubbleMuff.so" ] \
	|| { echo "missing $BUNDLE, run build.sh" >&2; exit 1; }

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
mkdir -p "$VST3" "$STAGE/usr/share/kanso/licenses/big-bubble-muff"
cp -a "$BUNDLE" "$VST3/"
so=$VST3/BigBubbleMuff.vst3/Contents/x86_64-haiku/BigBubbleMuff.so
"$STRIP" --strip-unneeded "$so"
chmod 755 "$so"
LICENSES=$STAGE/usr/share/kanso/licenses/big-bubble-muff
UPSTREAM=${KANSO_SOURCES_DIR:-$STORE/sources}/Big-Bubble-Muff-VST3
cp "$STORE/Multimedia-Audio/big-bubble-muff/LICENSE" "$UPSTREAM/NOTICE" "$LICENSES/"
cp "$UPSTREAM/resources/fonts/OFL.txt" "$LICENSES/LiberationSans-OFL.txt"
cp "$BUILD/src/cairo/COPYING-MPL-1.1" "$LICENSES/cairo-MPL-1.1"
cp "$BUILD/src/pixman/COPYING" "$LICENSES/pixman"

cat > "$META" <<EOF
name big-bubble-muff
version $VERSION
architecture x86_64
summary Fuzz guitar pedal plug-in for MediaWerks
provides big-bubble-muff = $VERSION
requires kanso_base >= 2026.4
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/big-bubble-muff" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
