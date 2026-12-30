#!/bin/sh
# Build SDL from the Kanso OS 3D kit for a game package.
#
# usage: kanso-sdl.sh sdl2|sdl3 <build folder> <library folder>
#
# kpac-port.sh runs a recipe with the needed variables set: CC, CXX, AR,
# RANLIB, STRIP, SYSROOT, JOBS and OS_DIR. Video is the native backend, sound
# is BSoundPlayer, and no Linux video or audio backend is compiled in.
#
# KANSO_SDL_JOYSTICK=ON adds game controllers, read through BJoystick. SDL3
# only, and off unless the recipe asks: SDL2's driver does not build yet.
set -eu
joystick=${KANSO_SDL_JOYSTICK:-OFF}
[ $# -eq 3 ] || { echo "usage: $0 sdl2|sdl3 <build folder> <library folder>" >&2; exit 2; }
which=$1 build=$2 dest=$3
kit=$OS_DIR/src/kanso/kits/3d/$which
inc=$OS_DIR/src/kanso/libs/include
[ -f "$kit/CMakeLists.txt" ] || { echo "kanso-sdl: no $which in $OS_DIR" >&2; exit 1; }
mkdir -p "$build" "$dest"
case "$which$joystick" in
*OFF|sdl3ON) ;;
*) echo "kanso-sdl: KANSO_SDL_JOYSTICK is OFF, or ON with sdl3" >&2; exit 2 ;;
esac
cat > "$build/toolchain.cmake" <<TC
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER "$CC")
set(CMAKE_CXX_COMPILER "$CXX")
set(CMAKE_AR "$AR")
set(CMAKE_RANLIB "$RANLIB")
set(CMAKE_STRIP "$STRIP")
set(CMAKE_SYSROOT "$SYSROOT")
set(CMAKE_FIND_ROOT_PATH "$SYSROOT")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(PKG_CONFIG_EXECUTABLE "$(dirname "$CC")/pkg-config")
TC
flags="-I$inc/flat -I$inc"
off="-DSDL_ALSA=OFF -DSDL_PIPEWIRE=OFF -DSDL_PULSEAUDIO=OFF -DSDL_JACK=OFF
	-DSDL_OSS=OFF -DSDL_SNDIO=OFF -DSDL_X11=OFF -DSDL_WAYLAND=OFF
	-DSDL_KMSDRM=OFF -DSDL_VULKAN=OFF -DSDL_JOYSTICK=$joystick -DSDL_HAPTIC=OFF
	-DSDL_HIDAPI=OFF -DSDL_SENSOR=OFF -DSDL_POWER=OFF -DSDL_DBUS=OFF -DSDL_IBUS=OFF"
case $which in
sdl2)
	cxx="$flags -std=c++17"
	own="-DSDL_KANSO_VIDEO=ON -DSDL_OPENGLES=OFF -DSDL_FILESYSTEM=OFF
		-DSDL_LOCALE=OFF -DSDL_MISC=OFF -DSDL_TEST=OFF -DSDL_ESD=OFF
		-DSDL_NAS=OFF -DSDL_ARTS=OFF"
	target=SDL2 ;;
sdl3)
	for d in "" /app /interface /support /storage /kernel /opengl; do
		flags="$flags -I$inc/kanso$d"
	done
	cxx=$flags
	own="-DHAIKU=ON -DSDL_CAMERA=OFF -DSDL_DIALOG=OFF -DSDL_GPU=OFF
		-DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF"
	target=SDL3-shared ;;
*) echo "kanso-sdl: not sdl2 or sdl3: $which" >&2; exit 2 ;;
esac
# shellcheck disable=SC2086
cmake -S "$kit" -B "$build" -DCMAKE_TOOLCHAIN_FILE="$build/toolchain.cmake" \
	-DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="$flags" -DCMAKE_CXX_FLAGS="$cxx" \
	-DCMAKE_SHARED_LINKER_FLAGS="-Wl,--allow-shlib-undefined" \
	-DSDL_SHARED=ON -DSDL_STATIC=OFF $off $own
cmake --build "$build" --target $target -j"$JOBS"
cp -a "$build"/lib"$(echo $which | tr a-z A-Z)"*.so.0* "$dest/"
# The native backend has to be in the result, and no Linux sound library.
lib=$(find "$dest" -maxdepth 1 -type f -name "lib$(echo $which | tr a-z A-Z)*.so.0*" | head -1)
"${CC%gcc}nm" -C "$lib" | grep -q HAIKU_CreateWindow || { echo "kanso-sdl: no native video in $lib" >&2; exit 1; }
"${CC%gcc}readelf" -d "$lib" | grep -q 'libmedia\.so' || { echo "kanso-sdl: no native sound in $lib" >&2; exit 1; }
[ "$joystick" = OFF ] || "${CC%gcc}nm" -C "$lib" | grep -q BJoystick ||
	{ echo "kanso-sdl: no controllers in $lib" >&2; exit 1; }
