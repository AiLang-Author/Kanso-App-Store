# Kanso OS SDK, release 2026.4 (GCC 12.3)

Native compilers for a Kanso machine. This is not the cross compiler
used to build the OS image. These programs run on Kanso and produce
binaries for Kanso.

The compiler binaries are a GitHub release, not files in this git
repository. Several of them are larger than GitHub's 100 MB file limit.
The release is `2026.4`.

## What is in release 2026.4

| Tool | Version |
| --- | --- |
| gcc, g++, cc, c++ | 12.3.0, `Kanso GCC 12.3.0`, C and C++ |
| cmake, ctest, cpack | 3.28.1, Kitware's official Linux x86_64 build |
| rustc, cargo | 1.74.1 |
| make | 4.4.1 |
| ninja | 1.11.1 |
| pkg-config | pkgconf 1.6.3 |
| m4, flex, bison | 1.4.19, 2.6.4, 3.8.2 |
| gmp, mpfr, mpc | 6.3.0, 4.1.1, 1.2.1 |

Headers, the C runtime start files (`Scrt1.o` and the rest), and
`libgcc` come from the same Buildroot sysroot as the OS image. gcc
searches `/usr/bin/as` and `/usr/bin/ld`, which the OS image already
has. The Rust wrapper adds `-C target-cpu=x86-64` unless `RUSTFLAGS`
is already set, so generated code stays on the Phenom II baseline.
The make, ninja, and cmake wrappers cap jobs at one per 1.5 GiB of
RAM.

Clang is not in this release. The image build had LLVM libraries and
did not build the clang driver.

The AILANG self-host compiler is not in this repository. It is
`ailang.x` from [Ailang-Self-Hosting-](https://github.com/AiLang-Author/Ailang-Self-Hosting-).

## Install

As root, on a Kanso machine:

```sh
tar -C / -xJf kanso-os-sdk-2026.4-x86_64.tar.xz
```

The archive contains `usr`, `etc/profile.d/kanso-sdk.sh`, and
`opt/cmake`. It does not contain `libc`. BusyBox tar needs the
archive decompressed first (`xz -dc` into tar), or use GNU tar from
another machine and rsync `usr`, `etc/profile.d`, and `opt/cmake`.

```sh
gcc --version
echo 'int main(void){return 0;}' | gcc -x c -o /tmp/sdk-check -
/tmp/sdk-check
cmake --version
rustc --version
```

## Source

GCC is GPL-3.0 with the GCC Runtime Library Exception. GMP and MPFR
are LGPL-3.0. MPC is LGPL-3.0. The release asset
`kanso-os-sdk-2026.4-sources.tar.xz` contains the tarballs that were
compiled, plus the three Buildroot 2024.02 patches applied to GCC.
CMake, Ninja, Rust, Flex, Bison, M4, and pkgconf are their upstream
releases. Rust is the official 1.74.1 `x86_64-unknown-linux-gnu`
tarball. CMake is the official 3.28.1 `linux-x86_64` tarball and was
not recompiled.
