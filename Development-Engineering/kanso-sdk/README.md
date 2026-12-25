# Kanso SDK

The compiler and build tools that run on a Kanso machine and make programs for Kanso. One compiler version everywhere: GCC 13.2, the same as the buildroot compiler that builds the image and the packages, and the version the signing check accepts.

| Here | What it is |
|---|---|
| `buildroot/` | The recipes: gcc, clang 21, autotools, bison, flex, m4, ninja, Rust, and `kanso-sdk` (headers, the CMake package, wrappers). A buildroot add-on folder, loaded beside the Kanso OS one |
| `pc-gcc13/` | The script that built the stopgap GCC 13.2 on the test PC, in `/opt/kanso-gcc-13`. Retired once the full SDK is installed there |
| `RELEASE-2026.4.md` | Notes of the last full release. It has GCC 12.3 and is out of date |

## Build

From a Kanso OS checkout. This writes to `~/kanso-br-dev`, not to the release image's folder:

```sh
KANSO_APP_STORE_DIR=/path/to/this/checkout scripts/kanso-buildroot-dev.sh
```

## Rules

- GCC is the default compiler. clang is for projects that cannot be built without it, such as Chromium.
- No second `libstdc++` or `libgcc_s`. The base system has them.
- BusyBox, Bash and the other everyday commands come with the system, not with the SDK.

## Still to do for R4

- Build the full SDK with these recipes and release it as one download.
- The host tools (Rust 1.90, Node 22, cbindgen, perl, and a clang that is LLVM's own download) are only a download, the Kanso OS release `Kanso-SDK-2026-12-23`, built on a GCC 12 base. Their build scripts are not in git. Bring them here and rebuild on R4.
