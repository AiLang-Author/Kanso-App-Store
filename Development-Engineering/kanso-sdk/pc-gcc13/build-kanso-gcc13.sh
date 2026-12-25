#!/bin/bash
# Native Kanso GCC 13.2.0 for the Phenom. Does not replace /usr/bin/gcc.
set -u
ROOT=/data/sandboxes/gcc-13
PREFIX=/opt/kanso-gcc-13
LOG=$ROOT/gcc-build.log
mkdir -p "$ROOT"
exec >>"$LOG" 2>&1
echo "===== gcc13 $(date -Is) ====="
cd "$ROOT"
if [ ! -f "$ROOT/gcc-13.2.0/configure" ]; then
  echo "extract $(date -Is)"
  xz -dc "$ROOT/gcc-13.2.0.tar.xz" | tar -x -C "$ROOT" || { echo "FAIL: extract"; exit 1; }
fi
mkdir -p "$ROOT/build"
if [ ! -f "$ROOT/build/Makefile" ]; then
  echo "configure $(date -Is)"
  cd "$ROOT/build"
  "$ROOT/gcc-13.2.0/configure" \
    --prefix="$PREFIX" \
    --enable-languages=c,c++ \
    --disable-bootstrap \
    --disable-multilib \
    --disable-libsanitizer \
    --disable-libgomp \
    --disable-libquadmath \
    --disable-libssp \
    --disable-libvtv \
    --disable-nls \
    --disable-lto \
    --disable-plugin \
    --disable-werror \
    --enable-checking=release \
    --enable-shared \
    --enable-static \
    --enable-threads=posix \
    --enable-__cxa_atexit \
    --enable-default-pie \
    --with-arch=x86-64 \
    --with-tune=generic \
    --with-gnu-as \
    --with-gnu-ld \
    --with-system-zlib \
    --without-isl \
    --without-zstd \
    --with-pkgversion="Kanso GCC 13.2.0" \
    --with-bugurl="https://github.com/AiLang-Author/Kanso" \
    || { echo "FAIL: configure"; exit 1; }
fi
echo "compile $(date -Is)"
make -C "$ROOT/build" -j2 || { echo "FAIL: compile"; exit 1; }
echo "install $(date -Is)"
make -C "$ROOT/build" install || { echo "FAIL: install"; exit 1; }
echo "probe $(date -Is)"
cat > "$ROOT/probe.cpp" << 'EOF'
#include <iostream>
int main() { std::cout << "ok\n"; }
EOF
"$PREFIX/bin/g++" -O2 -c -o "$ROOT/probe.o" "$ROOT/probe.cpp" || { echo "FAIL: probe compile"; exit 1; }
readelf -p .comment "$ROOT/probe.o"
if ! readelf -p .comment "$ROOT/probe.o" | grep -q '13.2.0'; then
  echo "FAIL: probe comment is not GCC 13.2.0"
  exit 1
fi
"$PREFIX/bin/g++" -O2 -o "$ROOT/probe" "$ROOT/probe.cpp" || { echo "FAIL: probe link"; exit 1; }
echo "probe dynamic:"
readelf -d "$ROOT/probe" | grep -E 'NEEDED|RPATH|RUNPATH' || true
echo "DONE gcc $(date -Is)"
"$PREFIX/bin/g++" --version | head -1
