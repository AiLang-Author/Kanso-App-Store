#!/bin/bash
# Build the native Kanso compiler and build tools with the Kanso GCC 13.
# They run on Kanso and make programs for Kanso. Nothing is downloaded: the
# source archives come from the buildroot download folder and are checked
# against buildroot's own hash files.
#
# OUT         work folder (default ~/kanso-sdk-out); the result is $OUT/stage
# BR_OUT      buildroot output folder with the GCC 13 cross compiler
# BR_SRC      buildroot itself (dl/ and package/)
# JOBS        parallel jobs (default 6)
#
# A finished step is skipped. Remove $OUT/done/<step> to run it again.
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${OUT:-$HOME/kanso-sdk-out}
BR=${BR_OUT:-$HOME/kanso-br}
BS=${BR_SRC:-$HOME/buildroot}
JOBS=${JOBS:-6}
T=x86_64-buildroot-linux-gnu
X=$BR/host/bin/$T-
SYS=$BR/host/$T/sysroot
GV=13.2.0
SRC=$OUT/src B=$OUT/build D=$OUT/deps STAGE=$OUT/stage
BUILD=$(gcc -dumpmachine)

case $("${X}gcc" -dumpfullversion) in $GV) ;; *) echo "build-sdk: ${X}gcc is not GCC $GV" >&2; exit 1;; esac
mkdir -p "$SRC" "$B" "$D" "$STAGE" "$OUT/done" "$OUT/log"

# unpack <package> <archive> [patch folder]
unpack() {
	local n=$1 a=$2 kind want ok=
	[ -d "$SRC/$n" ] && return
	# Every listed sha256 or sha512 for this archive must match, and there must be one.
	while read -r kind want; do
		[ "$("${kind}sum" "$BS/dl/$n/$a" | cut -d' ' -f1)" = "$want" ] || { echo "build-sdk: $a: wrong $kind" >&2; exit 1; }
		ok=1
	done < <({ cat "$BS"/package/"$n"/*.hash "$BS"/package/"$n"/*/*.hash "$HERE"/buildroot/package/kanso-"$n"/*.hash 2>/dev/null || true; } \
		| awk -v a="$a" '($1 == "sha256" || $1 == "sha512") && $3 == a { print $1, $2 }' | sort -u)
	[ -n "$ok" ] || { echo "build-sdk: $a: no known checksum" >&2; exit 1; }
	rm -rf "$SRC/$n.new"; mkdir "$SRC/$n.new"
	case $a in
	*.lz) "$BR/host/bin/lzip" -dc "$BS/dl/$n/$a" 2>/dev/null | tar x -C "$SRC/$n.new" --strip-components=1 ;;
	*) tar xf "$BS/dl/$n/$a" -C "$SRC/$n.new" --strip-components=1 ;;
	esac
	for p in ${3:+"$3"/*.patch}; do patch -s -p1 -d "$SRC/$n.new" < "$p"; done
	mv "$SRC/$n.new" "$SRC/$n"
}

# step <name>: run build_<name> once, with its output in log/<name>.log
step() {
	[ -e "$OUT/done/$1" ] && return
	echo "$(date +%T) $1"
	rm -rf "$B/$1"; mkdir "$B/$1"
	# Not "if ! ( ... )": bash ignores set -e inside a condition.
	local rc=0
	set +e; ( set -e; cd "$B/$1"; "build_$1" ) > "$OUT/log/$1.log" 2>&1; rc=$?; set -e
	if [ $rc -ne 0 ]; then
		echo "build-sdk: $1 failed, see $OUT/log/$1.log" >&2; exit 1
	fi
	touch "$OUT/done/$1"; rm -rf "${B:?}/$1"
}

cross() { env CC="${X}gcc" CXX="${X}g++" AR="${X}ar" RANLIB="${X}ranlib" STRIP="${X}strip" \
	CC_FOR_BUILD=gcc CXX_FOR_BUILD=g++ CFLAGS=-O2 CXXFLAGS=-O2 "$@"; }
conf() { local s=$1; shift; cross "$SRC/$s/configure" --build="$BUILD" --host=$T "$@"; }
# Kanso installs package data only below /usr/share/kanso.
DATA=/usr/share/kanso/sdk
plain() { conf "$1" --prefix=/usr --datarootdir=$DATA --disable-nls "${@:2}"; make -j"$JOBS" MAKEINFO=true; make MAKEINFO=true DESTDIR="$STAGE" install; }

build_gmp() { conf gmp --prefix="$D" --disable-shared --enable-static --with-pic; make -j"$JOBS"; make install; }
build_mpfr() { conf mpfr --prefix="$D" --disable-shared --enable-static --with-pic --with-gmp="$D"; make -j"$JOBS"; make install; }
build_mpc() { conf mpc --prefix="$D" --disable-shared --enable-static --with-pic --with-gmp="$D" --with-mpfr="$D"; make -j"$JOBS"; make install; }

build_binutils() {
	conf binutils --prefix=/usr --target=$T --with-sysroot=/ --disable-nls --disable-werror --disable-multilib \
		--disable-gprofng --disable-gdb --disable-sim --enable-plugins --enable-deterministic-archives \
		--with-system-zlib --without-zstd --enable-ld=default --disable-gold
	make -j"$JOBS" MAKEINFO=true; make MAKEINFO=true DESTDIR="$STAGE" install
}

# Do not pass --with-as or --with-ld: gcc finds as and ld in /usr/bin.
build_gcc() {
	env PATH="$BR/host/bin:$PATH" CC="${X}gcc" CXX="${X}g++" AR="${X}ar" RANLIB="${X}ranlib" STRIP="${X}strip" \
		CFLAGS=-O2 CXXFLAGS=-O2 CFLAGS_FOR_BUILD=-O2 CXXFLAGS_FOR_BUILD=-O2 \
		CC_FOR_BUILD=gcc CXX_FOR_BUILD=g++ GCC_FOR_TARGET="${X}gcc" CC_FOR_TARGET="${X}gcc" CXX_FOR_TARGET="${X}g++" \
		AR_FOR_TARGET="${X}ar" AS_FOR_TARGET="${X}as" LD_FOR_TARGET="${X}ld" NM_FOR_TARGET="${X}nm" RANLIB_FOR_TARGET="${X}ranlib" \
		"$SRC/gcc/configure" --prefix=/usr --libdir=/usr/lib --libexecdir=/usr/libexec \
		--build="$BUILD" --host=$T --target=$T --with-sysroot=/ --with-build-sysroot="$SYS" \
		--with-native-system-header-dir=/usr/include --enable-languages=c,c++ \
		--disable-bootstrap --disable-multilib --disable-nls --disable-lto --disable-plugin --disable-werror \
		--disable-libsanitizer --disable-libgomp --disable-libquadmath --disable-libssp --disable-libvtv --disable-libitm \
		--enable-checking=release --enable-shared --enable-static --enable-threads=posix --enable-tls --enable-__cxa_atexit \
		--enable-default-pie --enable-default-ssp --with-arch=x86-64 --with-tune=generic --with-gnu-as --with-gnu-ld \
		--with-gmp="$D" --with-mpfr="$D" --with-mpc="$D" --with-system-zlib --without-isl --without-zstd \
		--with-pkgversion="Kanso GCC $GV" --with-bugurl="https://github.com/AiLang-Author/Kanso-App-Store"
	PATH="$BR/host/bin:$PATH" make -j"$JOBS" MAKEINFO=true gcc_cv_prog_makeinfo_modern=no all-gcc
	PATH="$BR/host/bin:$PATH" make MAKEINFO=true DESTDIR="$STAGE" install-gcc
	ln -sf gcc "$STAGE/usr/bin/cc"; ln -sf g++ "$STAGE/usr/bin/c++"
}

# What the compiler needs besides itself: start files, libgcc, the C++ and C
# headers and the names the linker looks for. All of it is the cross
# compiler's own, so it matches the libstdc++ and libgcc_s in Kanso OS. The
# shared libraries themselves are the system's and are not in the SDK.
build_runtime() {
	local g=$STAGE/usr/lib/gcc/$T/$GV h=$BR/host
	cp -a "$h/lib/gcc/$T/$GV"/{*.o,*.a} "$g/"
	mkdir -p "$STAGE/usr/include/c++"
	cp -a "$h/$T/include/c++/$GV" "$STAGE/usr/include/c++/"
	cp -a "$SYS/usr/include/." "$STAGE/usr/include/"
	cp -a "$SYS"/usr/lib/{crt1,Scrt1,crti,crtn}.o "$SYS/usr/lib/libc_nonshared.a" "$STAGE/usr/lib/"
	for l in libstdc++.a libsupc++.a libstdc++fs.a; do cp -a "$(readlink -f "$("${X}g++" -print-file-name=$l)")" "$g/$l"; done
	cp -a "$SYS/usr/lib/libc.so" "$SYS/usr/lib/libm.so" "$STAGE/usr/lib/"
	for l in "$SYS"/usr/lib/lib{pthread,dl,rt,util}.a; do [ ! -e "$l" ] || cp -a "$l" "$STAGE/usr/lib/"; done
	printf '/* GNU ld script */\nINPUT ( /usr/lib/libstdc++.so.6 )\n' > "$g/libstdc++.so"
	printf '/* GNU ld script */\nGROUP ( /lib/libgcc_s.so.1 -lgcc )\n' > "$g/libgcc_s.so"
}

build_m4() { plain m4; }
build_bison() { plain bison --disable-yacc; }
build_flex() { ac_cv_func_malloc_0_nonnull=yes ac_cv_func_realloc_0_nonnull=yes plain flex --disable-shared; ln -sf flex "$STAGE/usr/bin/lex"; }
build_make() {
	conf make --prefix=/usr --datarootdir=$DATA --disable-nls --without-guile
	sed -i 's|^#define MAKE_CXX .*|#define MAKE_CXX "g++"|' src/config.h
	make -j"$JOBS" MAKEINFO=true; make MAKEINFO=true DESTDIR="$STAGE" install
}
build_pkgconf() { plain pkgconf --disable-shared --with-pkg-config-dir=/usr/lib/pkgconfig:/usr/share/pkgconfig; ln -sf pkgconf "$STAGE/usr/bin/pkg-config"; }
build_autoconf() { M4=/usr/bin/m4 PERL=/usr/bin/perl plain autoconf; }
build_automake() { PATH="$BR/host/bin:$PATH" PERL=/usr/bin/perl plain automake; }
build_ninja() {
	cmake "$SRC/ninja" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DCMAKE_SYSTEM_NAME=Linux \
		-DCMAKE_C_COMPILER="${X}gcc" -DCMAKE_CXX_COMPILER="${X}g++" -DCMAKE_INSTALL_PREFIX=/usr
	make -j"$JOBS" ninja; install -Dm755 ninja "$STAGE/usr/bin/ninja"
}

# perl-cross only builds inside the source folder. Its modules go below
# /usr/lib/kanso, where the installer lets a package put them.
build_perl() {
	local l=/usr/lib/kanso/sdk/perl5
	cp -a "$SRC/perl/." .; tar xf "$BS/dl/perl/perl-cross-1.5.2.tar.gz" --strip-components=1
	HOSTCC=gcc ./configure --target=$T --target-tools-prefix="$X" --prefix=/usr \
		-Dprivlib=$l -Darchlib=$l/arch -Dsitelib=$l/site -Dsitearch=$l/site/arch \
		-Dld="${X}gcc" -Dccflags=-O2 -Dldflags=-lm -Dmydomain= -Dmyhostname=noname \
		-Dmyuname=Kanso -Dosname=linux -Dperladmin=root
	make -j"$JOBS" all; make DESTDIR="$STAGE" install.perl install.sym
	# Strip cross-tool prefixes and remaining build-machine paths from config.
	local pa=$STAGE$l/arch
	chmod -R u+w "$pa"
	grep -rlI "/$T-" "$pa" | xargs -r sed -i -E "s|/[^ '\"]*/$T-||g"
	for f in "$pa"/{Config.pm,Config_heavy.pl,CORE/config.h}; do
		[ -f "$f" ] || continue
		sed -i "s|$BR/host/$T/sysroot|/|g; s|$BR/[^ '\"]*||g; s|$OUT/[^ '\"]*||g" "$f"
	done
}
build_cmake() {
	cmake "$SRC/cmake" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DCMAKE_SYSTEM_NAME=Linux \
		-DCMAKE_C_COMPILER="${X}gcc" -DCMAKE_CXX_COMPILER="${X}g++" -DCMAKE_INSTALL_PREFIX=/usr \
		-DCMAKE_USE_OPENSSL=OFF -DBUILD_CursesDialog=OFF -DBUILD_QtDialog=OFF \
		-DCMAKE_DATA_DIR="${DATA#/usr/}/cmake" -DCMAKE_DOC_DIR="${DATA#/usr/}/doc/cmake"
	make -j"$JOBS"; make DESTDIR="$STAGE" install
}

unpack gmp gmp-6.3.0.tar.xz
unpack mpfr mpfr-4.1.1.tar.xz
unpack mpc mpc-1.2.1.tar.gz
unpack binutils binutils-2.40.tar.xz "$BS/package/binutils/2.40"
unpack gcc gcc-$GV.tar.xz "$BS/package/gcc/$GV"
unpack m4 m4-1.4.19.tar.xz
unpack bison bison-3.8.2.tar.xz
unpack flex flex-2.6.4.tar.gz
unpack make make-4.4.1.tar.lz
unpack pkgconf pkgconf-1.6.3.tar.xz
unpack autoconf autoconf-2.72.tar.xz
unpack automake automake-1.16.5.tar.xz
unpack ninja ninja-1.11.1.g95dee.kitware.jobserver-1.tar.gz
unpack perl perl-5.38.2.tar.xz
unpack cmake cmake-3.28.1.tar.gz
for s in gmp mpfr mpc m4 make binutils gcc runtime bison flex pkgconf autoconf automake ninja perl cmake; do step $s; done

# Sysroot headers may record the cross compiler that built them.
grep -rlI '/home/bob' "$STAGE/usr/include" 2>/dev/null | while read -r f; do
	sed -i -E "s|/[^ '\"]*/$T-||g; s|/home/bob/[^ '\"]*bin/||g; s|/home/bob|/home/user|g" "$f"
done

# Strip, then refuse anything another compiler made.
find "$STAGE/usr/bin" "$STAGE/usr/libexec" -type f | while read -r f; do
	[ "$(head -c 4 "$f" | od -An -tx1 | tr -d ' ')" != 7f454c46 ] || "${X}strip" --strip-unneeded "$f"
done
bad=$(find "$STAGE" -type f \( -name '*.o' -o -name '*.a' -o -perm -u+x \) | while read -r f; do
	"${X}readelf" -p .comment "$f" 2>/dev/null | grep -oE 'GCC: \([^)]*\) [0-9.]+' | grep -v " $GV\$" | sort -u | sed "s|^|$f: |"; done || true)
[ -z "$bad" ] || { echo "build-sdk: made by another compiler:" >&2; echo "$bad" | head >&2; exit 1; }

# A glibc header copied by GCC's fixincludes; the real one is in /usr/include.
rm -f "$STAGE/usr/lib/gcc/$T/$GV/include-fixed/pthread.h"

# No file in the stage may reference the build machine's home directory.
leaked=$(grep -rlI '/home/bob' "$STAGE" 2>/dev/null || true)
if [ -n "$leaked" ]; then
	echo "build-sdk: stage leaks build-machine paths:" >&2
	echo "$leaked" | while read -r f; do grep -nI '/home/bob' "$f"; done | head -20 >&2
	exit 1
fi
echo "SDK compiler and tools are in $STAGE"
