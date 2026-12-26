# Kanso SDK

The compiler and build tools that run on a Kanso machine and make programs for Kanso. One compiler version everywhere: GCC 13.2, the same as the buildroot compiler that builds the image and the packages, and the version the signing check accepts.

| Here | What it is |
|---|---|
| `build-sdk.sh` | Builds the compiler and the build tools with the Kanso GCC 13.2, from the source archives in the buildroot download folder. Downloads nothing, and stops if any part was made by another compiler |
| `pack-kpac.sh` | Packs the result as an unsigned `kanso-sdk` package |
| `buildroot/` | The recipes for building the SDK inside an image, and the headers, CMake files and wrappers the package uses |

In the package: gcc and g++ 13.2, binutils 2.40, make, cmake, ninja, bison, flex, m4, autoconf, automake, pkg-config, Perl, the C and C++ headers, and the Kanso headers.

## Build

You need a finished Kanso buildroot output folder (`~/kanso-br`) and the buildroot folder with its downloads (`~/buildroot`).

```sh
./build-sdk.sh
KANSO_OS_DIR=/path/to/kanso-os KPAC=/path/to/kpac ./pack-kpac.sh
```

A finished step is skipped when the script runs again.

## Test

On Kanso, compile and run the examples in `/usr/share/kanso/examples/selfhost`.

## Rules

- GCC is the default compiler. clang is for projects that cannot be built without it, such as Chromium.
- No second `libstdc++` or `libgcc_s`. The base system has them.
- BusyBox, Bash and the other everyday commands come with the system, not with the SDK.

## Not in the package yet

clang 21, Rust 1.90, Node 22 and cbindgen. They are only in the Kanso OS release `Kanso-SDK-2026-12-23`, and their build scripts are not in git.
