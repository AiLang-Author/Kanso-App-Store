#!/bin/sh
# Pack the guest Cinema launcher and module into an unsigned .kpac.
# Does not sign and does not publish.
#
#   pack-kpac.sh
#
# Defaults are the side-build binaries in /tmp. The module is stripped in
# the stage copy. The running guest keeps the copy it already has.
set -eu

echo "pack-kpac: Cinema is not packaged. Its sources are being merged into MediaPlayer: see ../INTEGRATION.md." >&2
exit 1

BIN=${CINEMA_BIN:-/tmp/Cinema}
MOD=${CINEMA_SO:-/tmp/Cinema.so}
STAGE=${CINEMA_STAGE:-/tmp/cinema-kpac-stage}
OUTDIR=${CINEMA_KPAC_OUT:-$HOME/kanso-kpac-out/apps}
KPAC=${KPAC:-kpac}
STRIP=${STRIP:-$HOME/kanso-br/host/bin/x86_64-buildroot-linux-gnu-strip}
DEPS=${KANSO_DEPS:-$HOME/kanso-wt/main/scripts/kpac-deps.sh}
NAME=cinema
VERSION=1.6.8

[ -f "$BIN" ] && [ -f "$MOD" ] || {
	echo "pack-kpac: missing $BIN or $MOD" >&2
	exit 1
}
command -v "$KPAC" >/dev/null 2>&1 || { echo "pack-kpac: kpac not found" >&2; exit 1; }
[ -x "$STRIP" ] || { echo "pack-kpac: strip not found" >&2; exit 1; }

rm -rf "$STAGE"
mkdir -p "$STAGE/usr/bin" "$STAGE/usr/lib/kanso/apps" "$OUTDIR"
cp -a "$BIN" "$STAGE/usr/bin/Cinema"
cp -a "$MOD" "$STAGE/usr/lib/kanso/apps/Cinema.so"
chmod 755 "$STAGE/usr/bin/Cinema" "$STAGE/usr/lib/kanso/apps/Cinema.so"
"$STRIP" --strip-unneeded "$STAGE/usr/bin/Cinema" "$STAGE/usr/lib/kanso/apps/Cinema.so"

SIG=$(printf '%s' 'application/x-vnd.atomozero-Cinema' | od -An -tx1 | tr -d ' \n')
TYPE=$(printf '%s' 'application/x-vnd.be-elfexecutable' | od -An -tx1 | tr -d ' \n')
META="$OUTDIR/$NAME-$VERSION.meta"
{
	printf 'name %s\n' "$NAME"
	printf 'version %s\n' "$VERSION"
	printf 'architecture x86_64\n'
	printf 'summary Play videos from YouTube and your network\n'
	printf 'provides %s = %s\n' "$NAME" "$VERSION"
	printf 'requires kanso_base >= 2026.4\n'
	printf 'net yes\n'
	printf 'applet\tGraphics & Media\tCinema\t/usr/bin/Cinema\n'
	printf 'attr\tusr/bin/Cinema\tBEOS:APP_SIG\t4d494d53\t%s\n' "$SIG"
	printf 'attr\tusr/bin/Cinema\tBEOS:TYPE\t4d494d53\t%s\n' "$TYPE"
	printf 'attr\tusr/bin/Cinema\tBEOS:APP_FLAGS\t4c4f4e47\t00000000\n'
} > "$META"

"$DEPS" --stage "$STAGE" --append "$META" \
	--private-dir usr/lib/kanso/apps

KPAC_FILE="$OUTDIR/$NAME-$VERSION-x86_64.kpac"
rm -f "$KPAC_FILE"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$KPAC_FILE"
"$KPAC" info --human "$KPAC_FILE"
ls -lh "$KPAC_FILE"
echo "pack-kpac: unsigned $KPAC_FILE"
