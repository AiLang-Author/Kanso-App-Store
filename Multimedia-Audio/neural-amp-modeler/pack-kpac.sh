#!/bin/bash
# Pack the plug-in that build.sh made into an unsigned .kpac.
# Signing is a separate kpac sign, and this script does not publish.
#
# usage: KPAC=<kpac tool> ./pack-kpac.sh
STORE_CATEGORY=Multimedia-Audio
set -euo pipefail
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
TMP=${TMPDIR:-/tmp}
BUILD=${NAM_OUT:-${KANSO_SOURCES_DIR:-$STORE/sources}/neural-amp-modeler-build}
BUNDLE=$BUILD/plugin/VST3/Release/NeuralAmpModeler.vst3
STRIP=${STRIP:-${KANSO_BR_OUT:-$HOME/kanso-br}/host/bin/x86_64-buildroot-linux-gnu-strip}
STAGE=${NAM_STAGE:-$TMP/neural-amp-modeler-kpac-stage}
VERSION=0.8.2.1
OUT=${NAM_KPAC_OUT:-$BUILD/neural-amp-modeler-$VERSION-x86_64.kpac}
KPAC=${KPAC:-/usr/local/bin/kpac}
META=$STAGE.kpacmeta

[ -f "$BUNDLE/Contents/x86_64-haiku/NeuralAmpModeler.so" ] \
	|| { echo "missing $BUNDLE, run build.sh" >&2; exit 1; }

rm -rf "$STAGE"
VST3=$STAGE/usr/lib/kanso/add-ons/media/VST3
mkdir -p "$VST3" "$STAGE/usr/share/kanso/licenses/neural-amp-modeler"
cp -a "$BUNDLE" "$VST3/"
so=$VST3/NeuralAmpModeler.vst3/Contents/x86_64-haiku/NeuralAmpModeler.so
"$STRIP" --strip-unneeded "$so"
chmod 755 "$so"
LICENSES=$STAGE/usr/share/kanso/licenses/neural-amp-modeler
cp "$STORE/Multimedia-Audio/neural-amp-modeler/LICENSE" "$LICENSES/"
SRC=${KANSO_SOURCES_DIR:-$STORE/sources}
NAM=$SRC/nam-plugin
cp "$NAM/AudioDSPTools/LICENSE" "$LICENSES/AudioDSPTools"
cp "$NAM/NeuralAmpModelerCore/LICENSE" "$LICENSES/NeuralAmpModelerCore"
cp "$NAM/iPlug2/LICENSE.txt" "$LICENSES/iPlug2"
cp "$NAM/eigen/COPYING.MPL2" "$LICENSES/eigen"
cp "$SRC/VST3-renku/vst3sdk/LICENSE.txt" "$LICENSES/vst3sdk"
# The one header of nlohmann/json names its licence only, the MIT one.
{ echo "Copyright (c) 2013-2025 Niels Lohmann"; echo
	sed -n '/^Permission is hereby/,$p' "$NAM/LICENSE"; } > "$LICENSES/nlohmann-json"
grep -q "WITHOUT WARRANTY" "$LICENSES/nlohmann-json"

cat > "$META" <<EOF
name neural-amp-modeler
version $VERSION
architecture x86_64
summary Guitar amps captured with neural networks, for MediaWerks
provides neural-amp-modeler = $VERSION
requires kanso_base >= 2026.4
net no
EOF

DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/neural-amp-modeler" \
	--private-dir usr/lib/kanso/add-ons

"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT"
echo "unsigned $OUT"
