# 7zip

File archiver.

- Upstream: https://www.7-zip.org/, version 26.06
- Licence: GNU LGPL v2.1 and unRAR restriction, file `licenses/copying.txt`
- Store category: Command-Line-Tools; no Deskbar entry
- Status: works. The package is in the store.

## Build

```sh
export KANSO_OS_DIR=/path/to/Kanso-Operating-System
App-Store-Scripts-Tools-Packager/kpac-port.sh Command-Line-Tools/7zip
```

The recipe names the source address and checksum; `kanso.build` has the build steps.

## Dependencies

`kanso_base >= 2026.4`.

## Test

Run `7zz`.

## What does not work

Nothing known.

## Notes

See `App-Store-Scripts-Tools-Packager/README.md` for the checks before signing.
