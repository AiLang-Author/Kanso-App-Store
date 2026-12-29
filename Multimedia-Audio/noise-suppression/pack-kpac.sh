#!/bin/bash
# Pack the plug-in that build.sh made into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
BUILD=${SUPPRESS_OUT:-${KANSO_SOURCES_DIR:-$STORE/sources}/noise-suppression-build}
BUNDLE=$BUILD/plugin/VST3/Release/NoiseSuppression.vst3
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${SUPPRESS_STAGE:-$TMP/noise-suppression-kpac-stage}
VERSION=1.22.1
OUT=${SUPPRESS_KPAC_OUT:-$BUILD/noise-suppression-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

[ -f "$BUNDLE/Contents/x86_64-haiku/NoiseSuppression.so" ] \
	|| { echo "missing $BUNDLE, run build.sh" >&2; exit 1; }

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
mkdir -p "$VST3" "$STAGE/usr/share/kanso/licenses/noise-suppression"
cp -a "$BUNDLE" "$VST3/"
so=$VST3/NoiseSuppression.vst3/Contents/x86_64-haiku/NoiseSuppression.so
"$STRIP" --strip-unneeded "$so"
chmod 755 "$so"
LICENSES=$STAGE/usr/share/kanso/licenses/noise-suppression
cp "$STORE/Multimedia-Audio/noise-suppression/LICENSE" "$LICENSES/"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/noise-suppression/external/rnnoise/COPYING" "$LICENSES/rnnoise"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/VST3-renku/vst3sdk/LICENSE.txt" "$LICENSES/vst3sdk"

cat > "$META" <<EOF
name noise-suppression
version $VERSION
architecture x86_64
summary Takes background noise out of a voice, for MediaWerks
provides noise-suppression = $VERSION
requires kanso_base >= 2026.4
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/noise-suppression" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
