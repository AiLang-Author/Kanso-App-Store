#!/bin/sh
# Pack the guest Sotoportego launcher and module. Does not sign.
# This package is the window. The tunnel daemon is not in it yet.
set -eu
STORE=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
KPAC_OUT=${KANSO_KPAC_OUT:-$HOME/kanso-kpac-out}
TMP=${TMPDIR:-/tmp}
BIN=${SOTOPORTEGO_BIN:-$TMP/Sotoportego}
MOD=${SOTOPORTEGO_SO:-$TMP/Sotoportego.so}
STAGE=${SOTOPORTEGO_STAGE:-$TMP/sotoportego-kpac-stage}
OUTDIR=${SOTOPORTEGO_KPAC_OUT:-$KPAC_OUT/apps}
KPAC=${KPAC:-kpac}
STRIP=${STRIP:-$BR/host/bin/x86_64-buildroot-linux-gnu-strip}
DEPS=${KANSO_DEPS:-$STORE/App-Store-Scripts-Tools-Packager/kpac-deps.sh}
NAME=sotoportego
VERSION=0.3.0
[ -f "$BIN" ] && [ -f "$MOD" ] || { echo "pack-kpac: missing $BIN or $MOD" >&2; exit 1; }
rm -rf "$STAGE"
mkdir -p "$STAGE/usr/bin" "$STAGE/usr/lib/kanso/apps" "$OUTDIR"
cp -a "$BIN" "$STAGE/usr/bin/Sotoportego"
cp -a "$MOD" "$STAGE/usr/lib/kanso/apps/Sotoportego.so"
chmod 755 "$STAGE/usr/bin/Sotoportego" "$STAGE/usr/lib/kanso/apps/Sotoportego.so"
"$STRIP" --strip-unneeded "$STAGE/usr/bin/Sotoportego" "$STAGE/usr/lib/kanso/apps/Sotoportego.so"
SIG=$(printf '%s' 'application/x-vnd.VePro-Sotoportego' | od -An -tx1 | tr -d ' \n')
TYPE=$(printf '%s' 'application/x-vnd.be-elfexecutable' | od -An -tx1 | tr -d ' \n')
META="$OUTDIR/$NAME-$VERSION.meta"
{
	printf 'name %s\n' "$NAME"
	printf 'version %s\n' "$VERSION"
	printf 'architecture x86_64\n'
	printf 'summary VPN client for OpenVPN, WireGuard, and Tailscale\n'
	printf 'provides %s = %s\n' "$NAME" "$VERSION"
	printf 'requires kanso_base >= 2026.4\n'
	printf 'net yes\n'
	printf 'applet\tInternet & Networking\tSotoportego\t/usr/bin/Sotoportego\n'
	printf 'attr\tusr/bin/Sotoportego\tBEOS:APP_SIG\t4d494d53\t%s\n' "$SIG"
	printf 'attr\tusr/bin/Sotoportego\tBEOS:TYPE\t4d494d53\t%s\n' "$TYPE"
	printf 'attr\tusr/bin/Sotoportego\tBEOS:APP_FLAGS\t4c4f4e47\t00000000\n'
} > "$META"
"$DEPS" --stage "$STAGE" --append "$META" --origin "$STORE/Internet-Networking/sotoportego" --private-dir usr/lib/kanso/apps
KPAC_FILE="$OUTDIR/$NAME-$VERSION-x86_64.kpac"
rm -f "$KPAC_FILE"
"$KPAC" create --stage "$STAGE" --meta "$META" --output "$KPAC_FILE"
"$KPAC" info --human "$KPAC_FILE"
echo "pack-kpac: unsigned $KPAC_FILE"
