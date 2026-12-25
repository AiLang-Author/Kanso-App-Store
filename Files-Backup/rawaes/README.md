# rawaes

Command-line encryption utility.

- Upstream: https://github.com/bbjimmy/rawaes, version 1.1. The source here is that release with Kanso edits.
- Licence: its own terms, file `licenses/Rawaes`
- Store category: Files-Backup; no Deskbar entry: it is a command-line tool
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_RawAes
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Encrypt a file with `rawaes -e KEY a.txt b.bin`, decrypt it with
`rawaes -d KEY b.bin c.txt`, and compare `a.txt` with `c.txt`.

2026-12-25: a 48-byte file came back identical with 128, 192 and 256-bit keys.

## What does not work

- The output does not match OpenSSL's AES, so only rawaes can read its files.
- A decrypted file is padded with zero bytes to a multiple of 16 bytes.
- Files made before this fix cannot be decrypted correctly.

## Notes

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
