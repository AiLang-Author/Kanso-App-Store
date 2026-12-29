#!/bin/bash
# Pack the ChowCentaur that build.sh made into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
BUILD=${CENTAUR_OUT:-${KANSO_SOURCES_DIR:-$STORE/sources}/chowcentaur-build}
BUNDLE=$BUILD/plugin/VST3/Release/ChowCentaur.vst3
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${CENTAUR_STAGE:-$TMP/chowcentaur-kpac-stage}
VERSION=1.4.0.1
OUT=${CENTAUR_KPAC_OUT:-$BUILD/chowcentaur-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

[ -f "$BUNDLE/Contents/x86_64-haiku/ChowCentaur.so" ] \
	|| { echo "missing $BUNDLE, run build.sh" >&2; exit 1; }

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
mkdir -p "$VST3" "$STAGE/usr/share/kanso/chowcentaur/licenses"
cp -a "$BUNDLE" "$VST3/"
so=$VST3/ChowCentaur.vst3/Contents/x86_64-haiku/ChowCentaur.so
"$STRIP" --strip-unneeded "$so"
chmod 755 "$so"
LICENSES=$STAGE/usr/share/kanso/chowcentaur/licenses
cp "$STORE/Multimedia-Audio/chowcentaur/LICENSE" "$LICENSES/"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/chowdsp_wdf/LICENSE" "$LICENSES/chowdsp_wdf"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/VST3-renku/vst3sdk/LICENSE.txt" "$LICENSES/vst3sdk"

cat > "$META" <<EOF
name chowcentaur
version $VERSION
architecture x86_64
summary Overdrive guitar pedal plug-in for MediaWerks
provides chowcentaur = $VERSION
requires kanso_base >= 2026.4
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/chowcentaur" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
