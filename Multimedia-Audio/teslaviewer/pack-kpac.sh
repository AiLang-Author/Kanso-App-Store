#!/bin/sh
# Pack the guest TeslaViewer launcher and module. Does not sign.
set -eu
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
KPAC_OUT=${KANSO_KPAC_OUT:-$HOME/kanso-kpac-out}
TMP=${TMPDIR:-/tmp}
BIN=${TESLAVIEWER_BIN:-$TMP/TeslaViewer}
MOD=${TESLAVIEWER_SO:-$TMP/TeslaViewer.so}
STAGE=${TESLAVIEWER_STAGE:-$TMP/teslaviewer-kpac-stage}
OUTDIR=${TESLAVIEWER_KPAC_OUT:-$KPAC_OUT/apps}
KPAC=${KPAC:-kpac}
STRIP=${STRIP:-$BR/host/bin/x86_64-buildroot-linux-gnu-strip}
DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
NAME=teslaviewer
VERSION=1.1.1
[ -f "$BIN" ] && [ -f "$MOD" ] || { echo "pack-kpac: missing $BIN or $MOD" >&2; exit 1; }
rm -rf "$STAGE"
mkdir -p "$STAGE/usr/bin" "$STAGE/usr/lib/kanso/apps" "$OUTDIR"
cp -a "$BIN" "$STAGE/usr/bin/TeslaViewer"
cp -a "$MOD" "$STAGE/usr/lib/kanso/apps/TeslaViewer.so"
chmod 755 "$STAGE/usr/bin/TeslaViewer" "$STAGE/usr/lib/kanso/apps/TeslaViewer.so"
"$STRIP" --strip-unneeded "$STAGE/usr/bin/TeslaViewer" "$STAGE/usr/lib/kanso/apps/TeslaViewer.so"
SIG=$(printf '%s' 'application/x-vnd.tesla-sentry-viewer' | od -An -tx1 | tr -d ' \n')
TYPE=$(printf '%s' 'application/x-vnd.be-elfexecutable' | od -An -tx1 | tr -d ' \n')
META="$OUTDIR/$NAME-$VERSION.meta"
{
	printf 'name %s\n' "$NAME"
	printf 'version %s\n' "$VERSION"
	printf 'architecture x86_64\n'
	printf 'summary Review Tesla Sentry and dashcam video recordings\n'
	printf 'provides %s = %s\n' "$NAME" "$VERSION"
	printf 'requires kanso_base >= 2026.4\n'
	printf 'net yes\n'
	printf 'applet\tGraphics & Media\tTeslaViewer\t/usr/bin/TeslaViewer\n'
	printf 'attr\tusr/bin/TeslaViewer\tBEOS:APP_SIG\t4d494d53\t%s\n' "$SIG"
	printf 'attr\tusr/bin/TeslaViewer\tBEOS:TYPE\t4d494d53\t%s\n' "$TYPE"
	printf 'attr\tusr/bin/TeslaViewer\tBEOS:APP_FLAGS\t4c4f4e47\t00000000\n'
} > "$META"
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Multimedia-Audio/teslaviewer" --private-dir usr/lib/kanso/apps
KPAC_FILE="$OUTDIR/$NAME-$VERSION-x86_64.kpac"
rm -f "$KPAC_FILE"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$KPAC_FILE"
"$KPAC" info --human "$KPAC_FILE"
echo "pack-kpac: unsigned $KPAC_FILE"
