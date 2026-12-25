#!/bin/bash
# Resume the OCCT ninja after the X11 include guard fix. Stamp only on success.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -u
ROOT=$KANSO_PORT_WORK/freecad
LOG=$ROOT/logs/occt-resume.log
NINJA=/usr/bin/ninja.kanso
mkdir -p "$ROOT/logs"
exec >>"$LOG" 2>&1
echo "===== occt resume $(date -Is) ====="
rm -f "$ROOT/stamps/occt"
if ! "$NINJA" -C "$ROOT/build/occt" -j4; then
  echo "FAIL: occt compile"
  exit 1
fi
if ! "$NINJA" -C "$ROOT/build/occt" install; then
  echo "FAIL: occt install"
  exit 1
fi
found=$(find "$ROOT/prefix" -name "libTKOpenGl.so*" | head -5)
echo "TKOpenGl: ${found:-missing}"
if [ -z "$found" ]; then
  echo "FAIL: libTKOpenGl missing"
  exit 1
fi
touch "$ROOT/stamps/occt"
echo "DONE occt $(date -Is)"
