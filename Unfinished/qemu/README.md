# QEMU (incomplete, needs attention)

A generic and open source machine emulator and virtualizer.

- Upstream: https://www.qemu.org/, version 8.2.2
- Licence: GNU GPL v2, the text comes with the upstream source
- Store category: none until it is finished
- Status: does not build

## Build

There is no Kanso build yet. The recipe is still the HaikuPorts one: it names the source address and checksum, and its build steps need `pkgman` and Haiku.

To finish it: add a `kanso.build` file that builds with the Kanso GCC 13 (see `Command-Line-Tools/btop` for a small one), then run `App-Store-Scripts-Tools-Packager/kpac-port.sh Unfinished/qemu`.

## Dependencies

Not worked out. The recipe's `BUILD_REQUIRES` lists Haiku package names, not Kanso ones.

## Test

No test has been recorded.

## What does not work

- No `kanso.build`, so it cannot be built or packed.
- The patches have not been compiled with GCC 13.
- No package has been made or opened on a Kanso machine.

## Notes

What is worth keeping is in `patches/`: a window and an audio output that use the Kanso kits, without the Haiku kernel thread (December 2026).
