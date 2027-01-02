# Kanso SDK

The compiler and build tools that run on a Kanso machine and make programs for Kanso. One compiler version everywhere: GCC 13.2, the same as the buildroot compiler that builds the image and the packages, and the version the signing check accepts.

- Upstream: GCC 13.2.0 (https://gcc.gnu.org), binutils 2.40 and the tools listed below; the versions and checksums are buildroot's and those in `buildroot/package/*/*.hash`
- Licence: GPL v3 or later with the GCC Runtime Library Exception, and the licences of the other tools, files `licenses/*`
- Store category: Development-Engineering; Deskbar section: none, it has no window
- Status: works

| Here | What it is |
|---|---|
| `build.sh` | Builds the compiler and the build tools with the Kanso GCC 13.2, from the source archives in the buildroot download folder. Downloads nothing, and stops if any part was made by another compiler |
| `pack-kpac.sh` | Packs the result as an unsigned `kanso-sdk` package |
| `buildroot/` | The recipes for building the SDK inside an image, also for clang 21 with clangd and Rust 1.90, and the headers, CMake files and wrappers the package uses |
| `licenses/` | The licence texts |
| `vscode-plugin/` | The Kanso SDK plugin for VS Code, version 0.3.1, MIT. `pack-vsix.py` there makes its `.vsix` with Python and git only |

In the package: gcc and g++ 13.2, binutils 2.40, make, cmake, ninja, bison, flex, m4, autoconf, automake, pkg-config, Perl, the C and C++ headers, and the Kanso headers.

## Build

You need a finished Kanso buildroot output folder (`~/kanso-br`) and the buildroot folder with its downloads (`~/buildroot`).

```sh
./build.sh
KANSO_OS_DIR=/path/to/kanso-os KPAC=/path/to/kpac ./pack-kpac.sh
```

A finished step is skipped when the script runs again.

The VS Code plugin, which needs neither of the two scripts above:

```sh
vscode-plugin/pack-vsix.py /path/to/output
```

## Dependencies

- `kanso_base` 2026.4 or newer. The shared C and C++ libraries are the system's.

## Test

On Kanso, compile and run the examples in `/usr/share/kanso/examples/selfhost`. `docs/test-record.txt` has the last results.

## What does not work

- clang 21 and Rust 1.90 have recipes in `buildroot/`, but `build.sh` does not build them and the package does not have them.
- Node 22 and cbindgen have no build script in this repository. The release `Kanso-SDK-2026-12-23`, the only place that had them, is no longer on GitHub.
- Package 2.0.2 has no licence texts for most of its tools. `pack-kpac.sh` adds them from 2.0.3 on, which is not built or tested yet.

## Notes

- `vscode-plugin/` is the source of 0.3.1 from the repository Kanso-SDK-VSCode, commit 1214b5e. Its working notes (`AGENTS.md`, and the audits, findings, lanes, reports and reviews in `docs/`) stay there, so a few links in the plugin's pages lead nowhere.
- GCC is the default compiler. clang is for projects that cannot be built without it, such as Chromium.
- No second `libstdc++` or `libgcc_s`. The base system has them.
- BusyBox, Bash and the other everyday commands come with the system, not with the SDK.
- The patches in `buildroot/package/kanso-flex` are beside their recipe because buildroot looks for them there.
- Switched off in the build, because the base system or another package has it, or no program on Kanso uses it:
  - GCC: --disable-bootstrap (the Kanso GCC already is the same version), --disable-multilib, --disable-lto, --disable-plugin, --disable-nls, --disable-werror, and the libraries --disable-libgomp, --disable-libquadmath, --disable-libssp, --disable-libvtv, --disable-libitm, --disable-libsanitizer, --disable-libmpx
  - binutils: --disable-gold, --disable-gdb, --disable-sim, --disable-gprofng
  - the other tools: --disable-shared, --disable-yacc, --disable-doc, --disable-program, --disable-ldconfig
  - CMake: BUILD_TESTING, BUILD_CursesDialog, BUILD_QtDialog, CMAKE_USE_OPENSSL
  - clang: BUILD_SHARED_LIBS, LLVM_LINK_LLVM_DYLIB, LLVM_BUILD_LLVM_DYLIB, LLVM_INCLUDE_TESTS, LLVM_INCLUDE_EXAMPLES, LLVM_INCLUDE_DOCS, LLVM_INCLUDE_BENCHMARKS, LLVM_ENABLE_ZSTD, LLVM_ENABLE_LIBXML2, LLVM_ENABLE_LIBEDIT, LLVM_ENABLE_BINDINGS, LLVM_APPEND_VC_REV, CLANG_LINK_CLANG_DYLIB, CLANG_PLUGIN_SUPPORT, CLANG_INCLUDE_TESTS, CLANG_INCLUDE_DOCS, CLANG_ENABLE_STATIC_ANALYZER, CLANG_TIDY_ENABLE_STATIC_ANALYZER, CLANGD_TIDY_CHECKS, CLANGD_BUILD_DEXP
