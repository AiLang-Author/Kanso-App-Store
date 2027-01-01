#!/bin/bash
# Pack a finished Chromium build into an unsigned .kpac.
# Signing is a separate kpac-sign.sh, and this script does not publish.
#
# usage: CHROMIUM_RUN=<folder with chrome and its files> ./pack-kpac.sh
#
# CHROMIUM_RUN is out/Kanso of the build (or a copy of its runtime files) with
# libkanso_ozone.so added. The package has no program in /usr/bin and no menu
# entry: VS Code's window starts Chromium inside its App Jail. Chromium alone
# would run without a sandbox (README.md).
set -euo pipefail
export LC_ALL=C
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
STORE=$(CDPATH= cd -- "$ROOT/../.." && pwd)
TOOLS=$STORE/App-Store-Scripts-Tools-Packager
TMP=${TMPDIR:-/tmp}
RUN=${CHROMIUM_RUN:?set CHROMIUM_RUN to the folder that has chrome}
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
STRIP=$BR/host/bin/x86_64-buildroot-linux-gnu-strip
STAGE=${CHROMIUM_STAGE:-$TMP/chromium-kpac-stage}
VERSION=${CHROMIUM_VERSION:?set CHROMIUM_VERSION, from chrome/VERSION of the source}
OUT=${CHROMIUM_KPAC_OUT:-$TMP/chromium-$VERSION-x86_64.kpac}
KPAC=${KPAC:-kpac}
META=$STAGE.kpacmeta

for each in chrome libkanso_ozone.so resources.pak locales; do
	[ -e "$RUN/$each" ] || { echo "pack-kpac: missing $RUN/$each" >&2; exit 1; }
done

rm -rf "$STAGE"
P=$STAGE/usr/lib/kanso/chromium
mkdir -p "$P" "$STAGE/usr/share/kanso/chromium/licenses"
cp -r "$RUN/." "$P/"
# Left out: the setuid helper (a package may not ship one), build records, and
# Vulkan's test driver and checker.
rm -f "$P/chrome_sandbox" "$P/args.gn" "$P"/*.pak.info "$P"/locales/*.info \
	"$P/libVkICD_mock_icd.so" "$P/libVkLayer_khronos_validation.so"
cp "$ROOT"/licenses/* "$STAGE/usr/share/kanso/chromium/licenses/"

# Symbol tables only. Every file already finds the others by $ORIGIN.
find "$P" -type f -print0 | xargs -0 -P4 -n16 sh -c '
	for f; do
		[ "$(head -c 4 "$f" | tail -c 3)" = ELF ] || continue
		"$0" --strip-unneeded "$f" && chmod 755 "$f"
	done' "$STRIP"
python3 -I "$TOOLS/kpac-self-contained.py" "$STAGE"

find "$STAGE" -type d -exec chmod 755 {} +
find "$STAGE" -type f ! -perm -100 -exec chmod 644 {} +

cat > "$META" << META
name chromium
version $VERSION
architecture x86_64
summary Browser engine for the VS Code window
kind app
net yes
provides chromium = $VERSION
requires kanso_base >= 2026.4
META
"$TOOLS/kpac-deps.sh" --stage "$STAGE" --append "$META" --origin "$ROOT" \
	--private-dir usr/lib/kanso/chromium
rm -f "$OUT"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$OUT"
"$KPAC" info "$OUT" | grep -v '^member' | head -20
echo "unsigned $OUT"
