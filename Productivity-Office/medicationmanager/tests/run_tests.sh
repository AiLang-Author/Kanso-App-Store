#!/bin/sh
# Builds the dose arithmetic and the tracker on their own with the host compiler and runs
# their checks. Neither has kit code, so no Kanso build is needed.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
	-o "$out/dose_math_test" "$here/dose_math_test.cpp" "$here/../DoseMath.cpp"
"$out/dose_math_test"
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
	-o "$out/tracker_test" "$here/tracker_test.cpp" "$here/../Tracker.cpp" \
	"$here/../DoseMath.cpp"
"$out/tracker_test"
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
	-o "$out/import_test" "$here/import_test.cpp" "$here/../SensorImport.cpp" \
	"$here/../Tracker.cpp" "$here/../DoseMath.cpp"
"$out/import_test"

# The store needs sqlite3.h. A host without the development package uses
# the header from the Kanso Buildroot sysroot, the SQLite the app ships
# against, and links the host's libsqlite3.so.0.
sqlite_include=
if [ ! -f /usr/include/sqlite3.h ]; then
	sysroot=${KANSO_BR_OUT:-$HOME/kanso-br}/host/x86_64-buildroot-linux-gnu/sysroot
	if [ ! -f "$sysroot/usr/include/sqlite3.h" ]; then
		echo "SKIP: tracker store (no sqlite3.h; set KANSO_BR_OUT)"
		exit 0
	fi
	mkdir "$out/include"
	cp "$sysroot/usr/include/sqlite3.h" "$out/include/"
	sqlite_include="-I$out/include"
fi
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
	$sqlite_include -o "$out/store_test" "$here/store_test.cpp" \
	"$here/../TrackerStore.cpp" "$here/../Tracker.cpp" \
	"$here/../DoseMath.cpp" -l:libsqlite3.so.0
"$out/store_test" "$out/tracker.sqlite"
