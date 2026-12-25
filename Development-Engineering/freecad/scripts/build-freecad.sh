#!/bin/bash
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -u
ROOT=$KANSO_PORT_WORK/freecad
QT=$KANSO_PORT_WORK/qt6
LOG=$ROOT/logs/freecad-build.log
mkdir -p "$ROOT/logs"
exec >>"$LOG" 2>&1
echo "===== freecad build $(date -Is) ====="
export LD_LIBRARY_PATH="$QT/install/lib:$QT/svg/lib:$QT/linguist/lib:$QT/uitools/lib:$KANSO_PORT_WORK/telegram/host-libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export PATH="$ROOT/prefix/bin:$QT/install/bin:$QT/linguist/bin:$PATH"
if ! /usr/bin/ninja.kanso -C "$ROOT/build/freecad" -j4; then
  echo "FAIL: build"
  exit 1
fi
echo "DONE build $(date -Is)"
