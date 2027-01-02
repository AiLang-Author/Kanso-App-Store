#!/bin/sh
# Build one native application on Kanso itself, with the kanso-sdk package.
#
# usage: sdk-build.sh <application folder> <build folder>
#
# It makes a program to run and debug. The package comes from the Kanso OS
# build: native-build.sh.
set -eu
[ $# -eq 2 ] || { echo "usage: $0 <application folder> <build folder>" >&2; exit 2; }
cmake -S "$1" -B "$2" -G Ninja -DCMAKE_BUILD_TYPE=Debug \
	-DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build "$2"
