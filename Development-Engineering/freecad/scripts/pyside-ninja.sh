#!/bin/sh
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
set -eu
export LLVM_INSTALL_DIR=$KANSO_PORT_WORK/freecad/libclang
export CLANG_INSTALL_DIR=$KANSO_PORT_WORK/freecad/libclang
export LD_LIBRARY_PATH=$KANSO_PORT_WORK/telegram/host-libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}
ROOT=$KANSO_PORT_WORK/freecad
BUILD=$ROOT/build/pyside
LOG=$ROOT/logs/pyside.log
echo NINJA_RETRY2 >> "$LOG"
# Two jobs: the generator parses Qt with Clang and this machine has no swap.
/usr/bin/ninja.kanso -C "$BUILD" -j2 >> "$LOG" 2>&1
echo BUILD_OK >> "$LOG"
cmake --install "$BUILD" >> "$LOG" 2>&1
echo INSTALL_OK >> "$LOG"
