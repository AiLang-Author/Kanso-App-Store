#!/bin/sh
# Pack this group's libraries. usage: ./build.sh [package ...]
STORE_CATEGORY=System-Libraries
# The published qt6-base. qt6/repack-plugin.sh reads this line.
VERSION=6.10.3.5
set -eu
here=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
[ $# -gt 0 ] || set -- "$(basename "$here")"
exec python3 -I "$here/../../App-Store-Scripts-Tools-Packager/kpac-pack-lib.py" "$@"
