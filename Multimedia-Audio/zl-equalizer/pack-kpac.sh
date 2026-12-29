#!/bin/bash
# Pack the plug-in that build.sh made into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
BUILD=${ZL_EQUALIZER_OUT:-${KANSO_SOURCES_DIR:-$STORE/sources}/zl-equalizer-build}
BUNDLES=$BUILD/plugin/VST3/Release
NAME=ZLEqualizer
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${ZL_EQUALIZER_STAGE:-$TMP/zl-equalizer-kpac-stage}
VERSION=1.4.2.1
OUT=${ZL_EQUALIZER_KPAC_OUT:-$BUILD/zl-equalizer-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

[ -f "$BUNDLES/$NAME.vst3/Contents/x86_64-haiku/$NAME.so" ] \
	|| { echo "missing $NAME.vst3, run build.sh" >&2; exit 1; }

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
mkdir -p "$VST3" "$STAGE/usr/share/kanso/licenses/zl-equalizer"
cp -a "$BUNDLES/$NAME.vst3" "$VST3/"
so=$VST3/$NAME.vst3/Contents/x86_64-haiku/$NAME.so
"$STRIP" --strip-unneeded "$so"
chmod 755 "$so"
LICENSES=$STAGE/usr/share/kanso/licenses/zl-equalizer
cp "$STORE/Multimedia-Audio/zl-equalizer/LICENSE" "$LICENSES/"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/VST3-renku/vst3sdk/LICENSE.txt" "$LICENSES/vst3sdk"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/zl-equalizer-highway/LICENSE" "$LICENSES/highway"
cp "${KANSO_SOURCES_DIR:-$STORE/sources}/zl-equalizer-fft/LICENSE.md" "$LICENSES/zldsp_fft"

cat > "$META" <<EOF
name zl-equalizer
version $VERSION
architecture x86_64
summary Equalizer with 24 dynamic bands, a plug-in for MediaWerks
provides zl-equalizer = $VERSION
requires kanso_base >= 2026.4
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/zl-equalizer" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
