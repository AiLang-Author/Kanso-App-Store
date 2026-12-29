#!/bin/bash
# Build OpenAL Soft with the Kanso Media Kit backend.
#
# usage: KANSO_OS_DIR=<Kanso OS checkout> ./build.sh
#
# Sources: clone https://github.com/kcat/openal-soft.git into
# $KANSO_SOURCES_DIR/openal-soft (or $STORE/sources/openal-soft).
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
STORE=$(cd "$HERE/../../.." && pwd)
SRC=${KANSO_SOURCES_DIR:-$STORE/sources}
OS=${KANSO_OS_DIR:?set KANSO_OS_DIR to a Kanso OS checkout}
BR=${KANSO_BR_OUT:-$HOME/kanso-br}
OUT=${OPENAL_OUT:-$SRC/openal-soft-build}
JOBS=${JOBS:-3}
SYSROOT=$BR/host/x86_64-buildroot-linux-gnu/sysroot
CROSS=$BR/host/bin/x86_64-buildroot-linux-gnu-

KANSO_INC=$OS/src/kanso/libs/include
KANSO_LIBS=$BR/target/usr/lib

[ -f "$SRC/openal-soft/CMakeLists.txt" ] || {
	echo "build: missing $SRC/openal-soft — clone openal-soft there" >&2
	exit 1
}

# Apply Kanso backend patches if not already applied.
if ! grep -q ALSOFT_BACKEND_HAIKU "$SRC/openal-soft/CMakeLists.txt"; then
	echo "Applying Kanso backend patches..."
	# CMakeLists.txt: add HAIKU backend option before WAVE
	sed -i '/^# Optionally enable the Wave Writer backend/i\
# Optionally enable the Haiku/Kanso Media Kit backend\
option(ALSOFT_BACKEND_HAIKU "Enable Haiku/Kanso Media Kit backend" OFF)\
if(ALSOFT_BACKEND_HAIKU)\
    set(HAVE_HAIKU 1)\
    set(BACKENDS  "${BACKENDS} Haiku,")\
    list(APPEND ALC_SRCS alc/backends/haiku.cpp)\
    list(APPEND ALC_HDRS alc/backends/haiku.h)\
endif()\
' "$SRC/openal-soft/CMakeLists.txt"

	# config_backends.h.in: add HAVE_HAIKU
	echo '' >> "$SRC/openal-soft/config_backends.h.in"
	echo '#cmakedefine01 HAVE_HAIKU' >> "$SRC/openal-soft/config_backends.h.in"

	# alc/alc.cpp: add backend include and list entry
	sed -i '/#if HAVE_WAVE/{i\
#if HAVE_HAIKU\
#include "backends/haiku.h"\
#endif
}' "$SRC/openal-soft/alc/alc.cpp"
	sed -i '/BackendInfo{"null"sv, NullBackendFactory::getFactory},/{i\
#if HAVE_HAIKU\
    BackendInfo{"haiku"sv, HaikuBackendFactory::getFactory},\
#endif
}' "$SRC/openal-soft/alc/alc.cpp"
fi

# Copy backend source files if not present.
for f in haiku.cpp haiku.h; do
	if [ ! -f "$SRC/openal-soft/alc/backends/$f" ]; then
		cp "$HERE/$f" "$SRC/openal-soft/alc/backends/$f"
	fi
done

mkdir -p "$OUT"
cat > "$OUT/toolchain.cmake" <<EOF
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER ${CROSS}gcc)
set(CMAKE_CXX_COMPILER ${CROSS}g++)
set(CMAKE_SYSROOT $SYSROOT)
set(CMAKE_FIND_ROOT_PATH $SYSROOT)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
EOF

KANSO_CXX_FLAGS="-Wno-error"
KANSO_CXX_FLAGS="$KANSO_CXX_FLAGS -I$KANSO_INC/flat"
KANSO_CXX_FLAGS="$KANSO_CXX_FLAGS -I$KANSO_INC"
KANSO_CXX_FLAGS="$KANSO_CXX_FLAGS -I$KANSO_INC/kanso"
KANSO_CXX_FLAGS="$KANSO_CXX_FLAGS -I$KANSO_INC/kanso/media"
KANSO_CXX_FLAGS="$KANSO_CXX_FLAGS -I$KANSO_INC/kanso/support"
KANSO_CXX_FLAGS="$KANSO_CXX_FLAGS -I$KANSO_INC/kanso/app"
KANSO_CXX_FLAGS="$KANSO_CXX_FLAGS -I$KANSO_INC/kanso/interface"
KANSO_CXX_FLAGS="$KANSO_CXX_FLAGS -I$KANSO_INC/kanso/storage"
KANSO_CXX_FLAGS="$KANSO_CXX_FLAGS -I$KANSO_INC/kanso/kernel"

cmake -S "$SRC/openal-soft" -B "$OUT" -G "Unix Makefiles" \
	-DCMAKE_TOOLCHAIN_FILE="$OUT/toolchain.cmake" \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_CXX_FLAGS="$KANSO_CXX_FLAGS" \
	-DCMAKE_SHARED_LINKER_FLAGS="-L$KANSO_LIBS -lmedia -lbe" \
	-DALSOFT_BACKEND_HAIKU=ON \
	-DALSOFT_BACKEND_ALSA=OFF \
	-DALSOFT_BACKEND_PIPEWIRE=OFF \
	-DALSOFT_BACKEND_PULSEAUDIO=OFF \
	-DALSOFT_BACKEND_OSS=OFF \
	-DALSOFT_BACKEND_SNDIO=OFF \
	-DALSOFT_BACKEND_JACK=OFF \
	-DALSOFT_BACKEND_SDL2=OFF \
	-DALSOFT_BACKEND_SDL3=OFF \
	-DALSOFT_BACKEND_WAVE=ON \
	-DALSOFT_RTKIT=OFF \
	-DALSOFT_UTILS=OFF \
	-DALSOFT_EXAMPLES=OFF \
	-DALSOFT_TESTS=OFF

cmake --build "$OUT" -j"$JOBS"

echo "Built: $OUT/libopenal.so.1.25.2"
"${CROSS}readelf" -d "$OUT/libopenal.so.1.25.2" | grep NEEDED
