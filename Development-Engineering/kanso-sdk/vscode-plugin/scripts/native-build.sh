#!/bin/sh
# Build one native application, and its package, with the Kanso OS build.
#
# usage: native-build.sh <build folder> <target>...
#   target   kanso_bin_<App> for the program, kpac-<name> for the package
#
# Native applications are packed by the Kanso OS build. The options are those
# of do_build in scripts/kanso-dev.sh, with the store's applications added.
# kanso-rc, which writes a program's resources, runs on this computer, so it is
# built first with this computer's compiler.
#
# KANSO_OS_DIR, KANSO_APP_STORE_DIR and KANSO_BR_OUT are as in the App Store's
# package tools. KANSO_KPAC is a kpac program that runs on this computer.
set -eu

[ $# -ge 2 ] || { echo "usage: $0 <build folder> <target>..." >&2; exit 2; }
build=$1
shift
: "${KANSO_OS_DIR:?set KANSO_OS_DIR to a Kanso OS checkout}"
: "${KANSO_APP_STORE_DIR:?set KANSO_APP_STORE_DIR to the App Store checkout}"
: "${KANSO_BR_OUT:?set KANSO_BR_OUT to the Buildroot output}"
: "${KANSO_KPAC:?set KANSO_KPAC to a kpac program}"
toolchain=$KANSO_BR_OUT/host/share/buildroot/toolchainfile.cmake
[ -f "$KANSO_OS_DIR/cmake/KansoApps.cmake" ] || {
	echo "native-build: $KANSO_OS_DIR is not a Kanso OS checkout" >&2; exit 1; }
[ -f "$toolchain" ] || {
	echo "native-build: no cross toolchain at $KANSO_BR_OUT" >&2; exit 1; }

export CMAKE_POLICY_VERSION_MINIMUM=3.5
host_tools=$build/host-tools
if [ ! -x "$host_tools/kanso-rc" ]; then
	echo "native-build: building kanso-rc for this computer"
	PATH="$KANSO_BR_OUT/host/bin:$PATH" \
	cmake -S "$KANSO_OS_DIR" -B "$host_tools" -G Ninja \
		-DCMAKE_C_COMPILER=/usr/bin/gcc \
		-DCMAKE_CXX_COMPILER=/usr/bin/g++ \
		-DPKG_CONFIG_EXECUTABLE=/usr/bin/pkg-config \
		-DKANSO_BUILD_RC_ONLY=ON \
		-DKANSO_BUILD_TESTS=OFF \
		-DFETCHCONTENT_FULLY_DISCONNECTED=ON \
		-DCMAKE_BUILD_TYPE=Release
	PATH="$KANSO_BR_OUT/host/bin:$PATH" ninja -C "$host_tools" kanso-rc
fi

echo "native-build: configuring"
cmake -S "$KANSO_OS_DIR" -B "$build" -G Ninja \
	-DCMAKE_TOOLCHAIN_FILE="$toolchain" \
	-DPKG_CONFIG_EXECUTABLE="$KANSO_BR_OUT/host/bin/pkg-config" \
	-DCMAKE_BUILD_TYPE=RelWithDebInfo \
	-DFETCHCONTENT_FULLY_DISCONNECTED=ON \
	-DKANSO_BUILD_KITS=ON \
	-DKANSO_LINK_PROGRAMS=ON \
	-DKANSO_BUILD_TESTS=OFF \
	-DKANSO_BUILD_PORTS=ON \
	-DKANSO_APP_STORE_DIR="$KANSO_APP_STORE_DIR" \
	-DKANSO_KPAC="$KANSO_KPAC" \
	-DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
	-DKANSO_RC="$host_tools/kanso-rc"
for target in "$@"; do
	echo "native-build: building $target"
	cmake --build "$build" --target "$target"
done
