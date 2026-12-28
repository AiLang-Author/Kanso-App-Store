#!/bin/sh
# Builds the dose arithmetic on its own with the host compiler and runs
# its checks. The arithmetic has no kit code, so no Kanso build is needed.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
	-o "$out/dose_math_test" "$here/dose_math_test.cpp" "$here/../DoseMath.cpp"
"$out/dose_math_test"
