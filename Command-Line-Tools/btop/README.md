# btop

Resource monitor for the processor, memory, disks, and network.

- Upstream: https://github.com/aristocratos/btop, version 1.4.8
- Licence: Apache v2, file `LICENSE`
- Store category: Command-Line-Tools; no Deskbar entry
- Status: works. The package is in the store.

## Build

```sh
export KANSO_OS_DIR=/path/to/Kanso-Operating-System
appstore/kpac-port.sh Command-Line-Tools/btop
```

The recipe names the source address and checksum; `kanso.build` has the build steps.

## Dependencies

`kanso_base >= 2026.4`.

## Test

Run `btop --version`.

## What does not work

Nothing known.

## Notes

See `appstore/README.md` for the checks before signing.
