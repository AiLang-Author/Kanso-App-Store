# IFF (parked)

This catalog add-on loads catalogs in IFF format, as used for

- Upstream: http://pulkomandy.tk/_/_Development/_IFFCatalog, version 0.5. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: none while it is parked
- Status: does not build

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_IFFCatalog
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start IFF. Its window should open and stay open.

## What does not work

Parked on 2026-12-25: it is an add-on that reads Amiga translation files. It is not a program, and Kanso's translation support is still a placeholder.

It does not build: `kanso_bin_IFFCatalog` failed on 2026-12-24.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
