#!/bin/sh
# Package one native application with the Kanso OS CMake functions.
#
# usage: pack-native.sh --dry-run <application folder>
#        pack-native.sh <application folder> <build folder>
#
# Does not stage or write metadata itself. cmake --build of kpac-<name>
# does, through kanso_package_build. There is no second packer.
#
# On Kanso, libbe.so and the files under /usr/share/kanso/cmake come from
# the image and the kanso-sdk package. On a development host, set
# KANSO_OS_DIR to a checkout that has cmake/KansoOne.cmake, and
# KANSO_BR_OUT to the Buildroot output (default ~/kanso-br).
#
# KANSO_KPAC   kpac that runs on this computer (default: kpac on PATH)
# KANSO_RC     kanso-rc that runs on this computer
# KANSO_APP_STORE_DIR  store checkout, when the folder is not inside one
# KANSO_BASE_PROVIDES  passed through when set
set -eu

dry=0
if [ "${1:-}" = "--dry-run" ]; then
	dry=1
	shift
fi
if [ "$dry" -eq 1 ]; then
	[ $# -eq 1 ] || { echo "usage: $0 --dry-run <application folder>" >&2; exit 2; }
else
	[ $# -eq 2 ] || { echo "usage: $0 <application folder> <build folder>" >&2; exit 2; }
fi

app=$1
build=${2:-}
case "$app" in
	*"'"*|*'\'*|*'
'*)
		echo "pack-native: application path has a character cmake will not take" >&2
		exit 1
		;;
esac
[ -d "$app" ] || { echo "pack-native: $app is not a directory" >&2; exit 1; }
[ -f "$app/CMakeLists.txt" ] || {
	echo "pack-native: $app has no CMakeLists.txt" >&2; exit 1; }
app=$(CDPATH= cd -- "$app" && pwd)

if [ -n "${KANSO_OS_DIR:-}" ]; then
	src=$KANSO_OS_DIR
elif [ -f /usr/share/kanso/cmake/one-app/CMakeLists.txt ]; then
	src=/usr/share/kanso/cmake/one-app
else
	echo "pack-native: set KANSO_OS_DIR, or install the kanso-sdk package" >&2
	exit 1
fi
[ -f "$src/cmake/KansoOne.cmake" ] || [ -f "$src/../KansoOne.cmake" ] || {
	echo "pack-native: $src has no KansoOne.cmake" >&2
	exit 1
}

if [ -n "${KANSO_KPAC:-}" ]; then
	kpac=$KANSO_KPAC
elif command -v kpac >/dev/null 2>&1; then
	kpac=$(command -v kpac)
else
	echo "pack-native: set KANSO_KPAC to a kpac program" >&2
	exit 1
fi
[ -x "$kpac" ] || { echo "pack-native: kpac is not executable: $kpac" >&2; exit 1; }

native=0
if [ -e /usr/lib/libbe.so ] && [ -e /usr/include/kanso/Application.h ]; then
	native=1
fi

rc=${KANSO_RC:-}
if [ -z "$rc" ] && command -v kanso-rc >/dev/null 2>&1; then
	rc=$(command -v kanso-rc)
fi
if [ "$native" -eq 0 ]; then
	br=${KANSO_BR_OUT:-$HOME/kanso-br}
	toolchain=$br/host/share/buildroot/toolchainfile.cmake
	[ -f "$toolchain" ] || {
		echo "pack-native: no cross toolchain at $br" >&2
		exit 1
	}
	if [ -z "$rc" ] && [ -x "$br/host/bin/kanso-rc" ]; then
		rc=$br/host/bin/kanso-rc
	fi
fi
if [ -z "$rc" ] || [ ! -x "$rc" ]; then
	echo "pack-native: kanso-rc is not installed. The SDK package does not ship it yet." >&2
	exit 1
fi

set --
if [ "$native" -eq 0 ]; then
	set -- "$@" -DCMAKE_TOOLCHAIN_FILE="$toolchain" \
		-DPKG_CONFIG_EXECUTABLE="$br/host/bin/pkg-config"
fi
set -- "$@" -DKANSO_ONE_APP="$app" -DKANSO_KPAC="$kpac" -DKANSO_RC="$rc"
if [ -n "${KANSO_APP_STORE_DIR:-}" ]; then
	set -- "$@" -DKANSO_APP_STORE_DIR="$KANSO_APP_STORE_DIR"
fi
if [ -n "${KANSO_BASE_PROVIDES:-}" ]; then
	set -- "$@" -DKANSO_BASE_PROVIDES="$KANSO_BASE_PROVIDES"
fi

if [ "$dry" -eq 1 ]; then
	printf '%s\n' "source $src" "kpac $kpac" "rc $rc"
	printf '%s\n' "cmake -S $src -B <build> -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo"
	printf 'arg %s\n' "$@"
	exit 0
fi

# kpac-<name> is EXCLUDE_FROM_ALL. The name is the lowercased target.
targets=
while read -r name; do
	[ -n "$name" ] || continue
	low=$(printf '%s' "$name" | tr '[:upper:]' '[:lower:]')
	targets="$targets kpac-$low"
done <<EOF
$(sed -n 's/^[[:space:]]*kanso_port_program(\([A-Za-z0-9_]*\).*/\1/p' "$app/CMakeLists.txt")
EOF
[ -n "$targets" ] || {
	echo "pack-native: $app does not call kanso_port_program" >&2
	exit 1
}

mkdir -p "$build"
export CMAKE_POLICY_VERSION_MINIMUM=3.5
echo "pack-native: configuring $app"
cmake -S "$src" -B "$build" -G Ninja \
	-DCMAKE_BUILD_TYPE=RelWithDebInfo \
	"$@"
for target in $targets; do
	echo "pack-native: building $target"
	cmake --build "$build" --target "$target"
done
found=0
for file in "$build"/kpac/*.kpac; do
	if [ -f "$file" ]; then
		found=1
		ls -lh "$file"
	fi
done
[ "$found" -eq 1 ] || {
	echo "pack-native: no .kpac was written" >&2
	exit 1
}
