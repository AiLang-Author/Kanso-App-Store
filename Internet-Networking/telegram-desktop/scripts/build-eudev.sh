#!/bin/bash
# libudev for Telegram's vendored libfido2. SSE2 ceiling.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -euo pipefail
set -o errtrace
ROOT=$KANSO_PORT_WORK/telegram
SRC=$ROOT/src
PREFIX=$ROOT/prefix
STAGE=preflight
trap 'echo "FAILED: eudev ${STAGE} line ${LINENO}"; exit 1' ERR

export M4=/usr/bin/m4
export PATH="$PREFIX/bin:$PATH"
export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export CFLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-sse4a -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-rdrnd -mno-rdseed -mno-3dnow -mno-3dnowa"
export CXXFLAGS="$CFLAGS"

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

STAGE=fetch
fetch https://github.com/eudev-project/eudev/releases/download/v3.2.14/eudev-3.2.14.tar.gz "$SRC/eudev-3.2.14.tar.gz"
if [ ! -x "$SRC/eudev-3.2.14/configure" ]; then
	rm -rf "$SRC/eudev-3.2.14"
	extract "$SRC/eudev-3.2.14.tar.gz" "$SRC"
fi

STAGE=configure
cd "$SRC/eudev-3.2.14"
./configure --help > "$ROOT/eudev-help.txt"
args=(--prefix="$PREFIX" --disable-static)
for opt in manpages selinux kmod blkid; do
	if grep -q -- "--disable-$opt" "$ROOT/eudev-help.txt"; then
		args+=("--disable-$opt")
	fi
done
./configure "${args[@]}"
STAGE=build
make -j4
STAGE=install
make install
pkg-config --exists libudev
echo "libudev $(pkg-config --modversion libudev)"
test -f "$PREFIX/lib/libudev.so"
echo "DONE: eudev $(date)"

STAGE=telegram
cd "$ROOT"
if [ -f build.log ]; then
	mv -f build.log build.log.libudev
fi
nohup env M4=/usr/bin/m4 ./build.sh > build.log 2>&1 &
echo $! > build.pid
echo "STARTED: telegram pid $(cat build.pid)"
