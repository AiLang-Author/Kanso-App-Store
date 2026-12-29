#!/bin/bash
# Build what the freecad package needs beside FreeCAD itself, with the Kanso
# GCC 13: OCCT's libTKernel, Qt UiTools, PySide6, numpy, PyYAML, and the zlib,
# expat and xml modules that the Python of the Kanso image lacks.
#
# usage: KANSO_PORT_WORK=... KANSO_GCC=... LIBCLANG=... scripts/build-extras.sh [part ...]
#
# Parts: tkernel uitools pymodules numpy pyside. With none given it builds all.
# The sources of SOURCES have to be unpacked in $KANSO_PORT_WORK/freecad/src.
# LIBCLANG is Qt's libclang 20.1.3 archive, unpacked. Only PySide's generator
# uses it, and nothing of it is shipped.
: "${KANSO_PORT_WORK:?a work folder; each port and qt6 is a folder in it}"
: "${KANSO_GCC:?the folder of the Kanso GCC 13}"
set -euo pipefail
HERE=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
F=$KANSO_PORT_WORK/freecad
P=$F/prefix
Q=$KANSO_PORT_WORK/qt6
N=${NINJA:-/usr/bin/ninja.kanso}
JOBS=${JOBS:-2}
export PATH=$KANSO_GCC/bin:$PATH CC=$KANSO_GCC/bin/gcc CXX=$KANSO_GCC/bin/g++
export LD_LIBRARY_PATH=$F/uitools13/lib:$Q/install/lib:$Q/svg/lib:$KANSO_PORT_WORK/telegram/host-libs
FLAGS="-O2 -fPIC -march=x86-64 -mtune=generic -msse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha -mno-3dnow -mno-3dnowa"

configure() { # name, source, more options
	local build=$F/build/$1 src=$2
	shift 2
	rm -rf "$build"
	cmake -G Ninja -S "$src" -B "$build" -DCMAKE_MAKE_PROGRAM="$N" \
		-DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER="$CC" \
		-DCMAKE_CXX_COMPILER="$CXX" -DCMAKE_C_FLAGS="$FLAGS" \
		-DCMAKE_CXX_FLAGS="$FLAGS" "$@"
}

GL="-DOPENGL_INCLUDE_DIR=$P/include -DOPENGL_gl_LIBRARY=/usr/lib/libGL.so
	-DOPENGL_opengl_LIBRARY=/usr/lib/libGL.so -DOpenGL_GL_PREFERENCE=LEGACY"

# The libTKernel of the full OCCT build has start files of an older compiler.
build_tkernel() {
	local off=
	for module in Draw ApplicationFramework DataExchange ModelingAlgorithms \
			ModelingData Visualization; do
		off="$off -DBUILD_MODULE_$module=OFF"
	done
	configure occt "$F/src/occt" $off -DINSTALL_DIR="$P" \
		-DBUILD_LIBRARY_TYPE=Shared -DBUILD_CPP_STANDARD=C++17 \
		-DBUILD_OPT_PROFILE=Default -DBUILD_RELEASE_DISABLE_EXCEPTIONS=OFF \
		-DUSE_TK=OFF -DUSE_XLIB=OFF -DUSE_FREETYPE=OFF -DUSE_OPENGL=OFF \
		-DUSE_TBB=OFF -DBUILD_DOC_Overview=OFF
	"$N" -C "$F/build/occt" -j"$JOBS" TKernel
	mkdir -p "$F/occt-tkernel"
	cp "$F"/build/occt/lin64/gcc/lib/libTKernel.so.7.8.1 "$F/occt-tkernel/"
}

build_uitools() {
	local off=
	for tool in assistant designer distancefieldgenerator linguist pixeltool \
			qdbus qdoc qtattributionsscanner qtdiag qtplugininfo; do
		off="$off -DFEATURE_$tool=OFF"
	done
	configure qttools "$F/src/qttools-everywhere-src-6.10.3" $off $GL \
		-DCMAKE_PREFIX_PATH="$Q/install" -DCMAKE_INSTALL_PREFIX="$F/uitools13" \
		-DCMAKE_SHARED_LINKER_FLAGS=-Wl,--allow-shlib-undefined \
		-DCMAKE_MODULE_LINKER_FLAGS=-Wl,--allow-shlib-undefined \
		-DQT_BUILD_EXAMPLES=OFF -DQT_BUILD_TESTS=OFF
	"$N" -C "$F/build/qttools" -j"$JOBS"
	cmake --install "$F/build/qttools"
}

build_pymodules() {
	local out=$F/python13 src=$F/src/Python-3.11.8 inc
	local ext=.cpython-311-x86_64-linux-gnu.so
	inc=$(python3 -c 'import sysconfig; print(sysconfig.get_path("include"))')
	rm -rf "$out"
	mkdir -p "$out"
	local flags="$FLAGS -DNDEBUG -shared -s -DPy_BUILD_CORE_MODULE -I$inc -I$inc/internal"
	"$CC" $flags -DHAVE_EXPAT_CONFIG_H -o "$out/pyexpat$ext" "$src/Modules/pyexpat.c" -lexpat
	"$CC" $flags -o "$out/zlib$ext" "$src/Modules/zlibmodule.c" -lz
	# CAM needs packaging, FEM results need ply, the Addon Manager wants defusedxml.
	cp -r "$src/Lib/xml" "$F/src/pyyaml-6.0.2/lib/yaml" "$F/src/packaging-24.2/src/packaging" \
		"$F/src/ply-3.11/ply" "$F/src/defusedxml-0.7.1/defusedxml" "$out/"
	PYTHONPATH=$out python3 -c 'import zlib, gzip, zipfile, yaml, xml.etree.ElementTree
import packaging.version, ply.lex, ply.yacc, defusedxml.ElementTree'
}

# No BLAS library: numpy uses its own routines.
build_numpy() {
	local tools=$F/tools/bin meson=vendored-meson/meson/meson.py
	mkdir -p "$tools"
	printf '#!/bin/sh\nexec python3 -c "%s" "$@"\n' \
		'import sys; from Cython.Compiler.Main import setuptools_main as m; sys.exit(m())' \
		> "$tools/cython"
	chmod 755 "$tools/cython"
	ln -sfn "$N" "$tools/ninja"
	rm -rf "$F/build/numpy" "$F/numpy-out"
	(
		cd "$F/src/numpy-1.26.4"
		export PATH=$tools:$PATH CFLAGS=$FLAGS CXXFLAGS=$FLAGS
		export PYTHONPATH=$F/tools/py:$F/python13
		python3 $meson setup "$F/build/numpy" --prefix=/usr -Dbuildtype=release \
			-Db_ndebug=if-release -Dallow-noblas=true -Dblas=none -Dlapack=none \
			-Dcpu-baseline=sse2 -Dcpu-dispatch=none \
			-Dpython.purelibdir=/py -Dpython.platlibdir=/py
		"$N" -C "$F/build/numpy" -j"$JOBS"
		DESTDIR=$F/numpy-out python3 $meson install -C "$F/build/numpy" --no-rebuild
	)
	(cd / && PYTHONPATH=$F/numpy-out/py:$F/python13 python3 -c '
import numpy as n
assert abs(n.linalg.solve([[2., 1], [1, 3]], [3, 5]) - [.8, 1.4]).max() < 1e-12')
}

build_pyside() {
	export LLVM_INSTALL_DIR=${LIBCLANG:?set LIBCLANG to the unpacked libclang}
	export CLANG_INSTALL_DIR=$LIBCLANG PYTHONPATH=$F/python13
	# The generator parses Qt's headers with clang, which needs the OpenGL
	# ones but not the rest of prefix/include.
	mkdir -p "$F/glinc"
	ln -sfn "$P/include/GL" "$F/glinc/GL"
	export CPATH=$F/glinc:$F/uitools13/include:$Q/svg/include
	"$CC" -shared -fPIC -O2 -o "$F/notmpfile.so" "$HERE/notmpfile.c"
	export LD_PRELOAD=$F/notmpfile.so
	configure pyside "$F/src/pyside-setup-everywhere-src-6.10.3" $GL \
		-DCMAKE_INSTALL_PREFIX="$F/pyside13" \
		-DCMAKE_INSTALL_RPATH='$ORIGIN:$ORIGIN/../shiboken6' \
		-DCMAKE_INSTALL_RPATH_USE_LINK_PATH=OFF \
		-DCMAKE_PREFIX_PATH="$Q/install;$F/uitools13;$Q/svg" \
		-DQt6UiTools_DIR="$F/uitools13/lib/cmake/Qt6UiTools" \
		-DQt6Svg_DIR="$Q/svg/lib/cmake/Qt6Svg" \
		-DQt6SvgWidgets_DIR="$Q/svg/lib/cmake/Qt6SvgWidgets" \
		-DPython_EXECUTABLE=/usr/bin/python3 \
		-DMODULES="Core;Gui;Widgets;Network;PrintSupport;UiTools;Svg;SvgWidgets" \
		-DBUILD_TESTS=OFF -DDISABLE_PYI=ON -DNO_QT_TOOLS=yes
	"$N" -C "$F/build/pyside" -j"$JOBS"
	cmake --install "$F/build/pyside"
	unset LD_PRELOAD CPATH
	# PySide leaves out a module without a word when it does not find its Qt part.
	local module
	for module in Core Gui Widgets Network PrintSupport UiTools Svg SvgWidgets; do
		[ -e "$F/pyside13/lib/python3.11/site-packages/PySide6/Qt$module.abi3.so" ] || {
			echo "build-extras: PySide6 has no Qt$module" >&2
			exit 1
		}
	done
}

[ $# -gt 0 ] || set -- tkernel uitools pymodules numpy pyside
for part; do
	"build_$part"
done
