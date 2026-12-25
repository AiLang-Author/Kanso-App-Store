#!/bin/bash
# LibreOffice dependencies the office build is not compiling.
# CUPS, Kerberos/GSSAPI, and NSS. SSE2 ceiling. Two jobs, so the
# Telegram build can keep four.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -euo pipefail
set -o errtrace

ROOT=$KANSO_PORT_WORK/libreoffice
PREFIX=$ROOT/prefix
SRC=$ROOT/src
STAMP=$ROOT/stamps
JOBS=2
STAGE=preflight

export CFLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-sse4a -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-rdrnd -mno-rdseed -mno-3dnow -mno-3dnowa"
export CXXFLAGS="$CFLAGS"
# Telegram's host-tools already installed Perl 5.38.2. Kerberos and CUPS
# need it. Do not build a second Perl.
TG_PREFIX=$KANSO_PORT_WORK/telegram/prefix
export PATH="$TG_PREFIX/bin:$PREFIX/bin:$PATH"
# The PC bison was built against the host sysroot path
# the buildroot m4. The installed m4 is /usr/bin/m4.
export M4=/usr/bin/m4
export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export LD_LIBRARY_PATH="$PREFIX/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

mkdir -p "$PREFIX/lib/pkgconfig" "$PREFIX/include" "$PREFIX/bin" "$SRC" "$STAMP"
echo $$ > "$ROOT/build-deps.pid"
if ! command -v perl >/dev/null; then
	echo "FAILED: perl missing (expected $TG_PREFIX/bin/perl)"
	exit 1
fi
trap 'echo "FAILED: ${STAGE} line ${LINENO}"; exit 1' ERR

fetch() {
	local url="$1" out="$2"
	if [ -f "$out" ]; then
		return
	fi
	echo "fetch $url"
	curl -L --fail --retry 3 -o "$out.partial" "$url"
	mv "$out.partial" "$out"
}

extract() {
	local arc="$1" dest="$2" tmp
	mkdir -p "$dest"
	tmp="$SRC/.extract.tar"
	case "$arc" in
		*.tar.xz) xz -dc "$arc" > "$tmp" ;;
		*.tar.gz|*.tgz) gzip -dc "$arc" > "$tmp" ;;
		*) echo "unknown archive $arc"; exit 1 ;;
	esac
	python3 - "$tmp" "$dest" << 'PY'
import sys, tarfile
tarfile.open(sys.argv[1], "r:").extractall(sys.argv[2])
PY
	rm -f "$tmp"
}

stage_done() { [ -f "$STAMP/$1" ]; }
mark() { date > "$STAMP/$1"; echo "=== DONE $1 $(date) ==="; }

STAGE=krb5
if ! stage_done krb5; then
	fetch https://kerberos.org/dist/krb5/1.21/krb5-1.21.3.tar.gz "$SRC/krb5-1.21.3.tar.gz"
	rm -rf "$SRC/krb5-1.21.3"
	extract "$SRC/krb5-1.21.3.tar.gz" "$SRC"
	cd "$SRC/krb5-1.21.3/src"
	./configure --prefix="$PREFIX" --disable-static --without-ldap --without-tcl --without-keyutils
	make -j"$JOBS"
	make install
	mark krb5
fi

STAGE=cups
if ! stage_done cups; then
	fetch https://github.com/OpenPrinting/cups/releases/download/v2.4.11/cups-2.4.11-source.tar.gz "$SRC/cups-2.4.11-source.tar.gz"
	rm -rf "$SRC/cups-2.4.11"
	extract "$SRC/cups-2.4.11-source.tar.gz" "$SRC"
	cd "$SRC/cups-2.4.11"
	./configure --prefix="$PREFIX" --disable-dbus --disable-gssapi --disable-pam --with-ondemand=no --with-dnssd=no --with-tls=no
	# crypt() lives in /lib/libcrypt.so.1. There is no libcrypt.so linker name.
	if ! grep -q '/lib/libcrypt.so.1' Makedefs; then
		sed -i '/^COMMONLIBS/s|$| /lib/libcrypt.so.1|' Makedefs
	fi
	make -j"$JOBS"
	make install
	mark cups
fi

STAGE=gyp
if ! stage_done gyp; then
	fetch https://github.com/nodejs/gyp-next/archive/refs/tags/v0.16.2.tar.gz "$SRC/gyp-next-0.16.2.tar.gz"
	rm -rf "$SRC/gyp-next-0.16.2"
	extract "$SRC/gyp-next-0.16.2.tar.gz" "$SRC"
	cat > "$PREFIX/bin/gyp" << 'EOF'
#!/bin/sh
ROOT=$KANSO_PORT_WORK/libreoffice/src/gyp-next-0.16.2
export PYTHONPATH="$ROOT/pylib:$ROOT${PYTHONPATH:+:$PYTHONPATH}"
exec python3 "$ROOT/gyp_main.py" "$@"
EOF
	chmod 755 "$PREFIX/bin/gyp"
	gyp --help >/dev/null
	mark gyp
fi

STAGE=nss
if ! stage_done nss; then
	fetch https://ftp.mozilla.org/pub/security/nss/releases/NSS_3_101_1_RTM/src/nss-3.101.1-with-nspr-4.35.tar.gz "$SRC/nss-3.101.1-with-nspr-4.35.tar.gz"
	rm -rf "$SRC/nss-3.101.1"
	extract "$SRC/nss-3.101.1-with-nspr-4.35.tar.gz" "$SRC"
	cd "$SRC/nss-3.101.1/nss"
	./build.sh -o --disable-tests -j "$JOBS" --python=python3
	dist=$(find "$SRC/nss-3.101.1/dist" -maxdepth 2 -type d -name lib | head -1)
	inc=$(find "$SRC/nss-3.101.1/dist" -maxdepth 2 -type d -name include | head -1)
	cp -a "$dist"/. "$PREFIX/lib/"
	cp -a "$inc"/. "$PREFIX/include/"
	mark nss
fi

echo "DONE: libreoffice-deps $(date)"
