#!/bin/bash
# Pack the plug-in that build.sh made into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
BUILD=${DEXED_OUT:-${KANSO_SOURCES_DIR:-$STORE/sources}/dexed-build}
BUNDLES=$BUILD/plugin/VST3/Release
NAME=Dexed
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${DEXED_STAGE:-$TMP/dexed-kpac-stage}
VERSION=1.1.1.1
OUT=${DEXED_KPAC_OUT:-$BUILD/dexed-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

[ -f "$BUNDLES/$NAME.vst3/Contents/x86_64-haiku/$NAME.so" ] \
	|| { echo "missing $NAME.vst3, run build.sh" >&2; exit 1; }

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
mkdir -p "$VST3" "$STAGE/usr/share/kanso/licenses/dexed"
cp -a "$BUNDLES/$NAME.vst3" "$VST3/"
so=$VST3/$NAME.vst3/Contents/x86_64-haiku/$NAME.so
"$STRIP" --strip-unneeded "$so"
chmod 755 "$so"
LICENSES=$STAGE/usr/share/kanso/licenses/dexed
cp "$STORE/Multimedia-Audio/dexed/LICENSE" "$LICENSES/"
cp "$STORE/Multimedia-Audio/dexed/LICENSE.msfa" "$LICENSES/msfa"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/VST3-renku/vst3sdk/LICENSE.txt" "$LICENSES/vst3sdk"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/dexed-tuning/LICENSE.md" "$LICENSES/tuning-library"

cat > "$META" <<EOF
name dexed
version $VERSION
architecture x86_64
summary The sound of the Yamaha DX7, an instrument for MediaWerks
provides dexed = $VERSION
requires kanso_base >= 2026.4
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/dexed" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
