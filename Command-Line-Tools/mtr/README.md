# mtr

Network diagnostic that combines ping and traceroute.

- Upstream: https://www.bitwizard.nl/mtr/, version 0.97
- Licence: GNU GPL v2, file `COPYING`
- Store category: Command-Line-Tools; no Deskbar entry
- Status: works. The package is in the store.

## Build

```sh
export KANSO_OS_DIR=/path/to/Kanso-Operating-System
App-Store-Scripts-Tools-Packager/kpac-port.sh Command-Line-Tools/mtr
```

The recipe names the source address and checksum; `kanso.build` has the build steps.

## Dependencies

`kanso_base >= 2026.4`.

## Test

Run `mtr --version`.

## What does not work

Nothing known.

## Notes

See `App-Store-Scripts-Tools-Packager/README.md` for the checks before signing.
