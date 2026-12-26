# fd

A simple, fast alternative to find.

- Upstream: https://github.com/sharkdp/fd, version 10.5.2
- Licence: MIT and Apache v2, file `LICENSE-APACHE`
- Store category: Command-Line-Tools; no Deskbar entry
- Status: works. The package is in the store.

## Build

```sh
export KANSO_OS_DIR=/path/to/Kanso-Operating-System
App-Store-Scripts-Tools-Packager/kpac-port.sh Command-Line-Tools/fd
```

The recipe names the source address and checksum; `kanso.build` has the build steps.

## Dependencies

`kanso_base >= 2026.4`.

## Test

Run `fd --version`.

## What does not work

Nothing known.

## Notes

See `App-Store-Scripts-Tools-Packager/README.md` for the checks before signing.
