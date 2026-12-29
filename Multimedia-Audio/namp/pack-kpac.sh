#!/bin/bash
# Pack the plug-in that build.sh made into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
BUILD=${NAMP_OUT:-${KANSO_SOURCES_DIR:-$STORE/sources}/namp-build}
BUNDLE=$BUILD/plugin/VST3/Release/NAMp-rations.vst3
SO=$BUNDLE/Contents/x86_64-haiku/NAMp-rations.so
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${NAMP_STAGE:-$TMP/namp-kpac-stage}
VERSION=1.0.1.2
OUT=${NAMP_KPAC_OUT:-$BUILD/namp-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

[ -f "$SO" ] || { echo "missing $SO, run build.sh" >&2; exit 1; }

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
mkdir -p "$VST3" "$STAGE/usr/share/kanso/namp/licenses"
cp -a "$BUNDLE" "$VST3/"
"$STRIP" --strip-unneeded "$VST3/NAMp-rations.vst3/Contents/x86_64-haiku/NAMp-rations.so"
chmod 755 "$VST3/NAMp-rations.vst3/Contents/x86_64-haiku/NAMp-rations.so"
LICENSES=$STAGE/usr/share/kanso/namp/licenses
cp "$STORE/Multimedia-Audio/namp/LICENSE" "${KANSO_SOURCES_DIR:-$STORE/sources}/NAMp-rations/NOTICE" "$LICENSES/"
cp "$BUILD/src/cairo/COPYING-MPL-1.1" "$LICENSES/cairo-MPL-1.1"
cp "$BUILD/src/pixman/COPYING" "$LICENSES/pixman"

cat > "$META" <<EOF
name namp
version $VERSION
architecture x86_64
summary Guitar amp and pedalboard plug-in for MediaWerks and Kasen
provides namp = $VERSION
requires kanso_base >= 2026.4
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/namp" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
