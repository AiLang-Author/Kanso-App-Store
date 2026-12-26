# mpv (incomplete, needs attention)

A free, open source, and cross-platform media player.

- Upstream: https://mpv.io/, version 0.41.0
- Licence: GNU GPL v2, file `LICENSE.GPL`
- Store category: none until it is finished
- Status: does not build

## Build

There is no Kanso build yet. The recipe is still the HaikuPorts one: it names the source address and checksum, and its build steps need `pkgman` and Haiku.

To finish it: add a `kanso.build` file that builds with the Kanso GCC 13 (see `Command-Line-Tools/btop` for a small one), then run `App-Store-Scripts-Tools-Packager/kpac-port.sh Unfinished/mpv`.

## Dependencies

Not worked out. The recipe's `BUILD_REQUIRES` lists Haiku package names, not Kanso ones.

## Test

No test has been recorded.

## What does not work

- No `kanso.build`, so it cannot be built or packed.
- The patches have not been compiled with GCC 13.
- No package has been made or opened on a Kanso machine.

## Notes

What is worth keeping is in `patches/`: a video window that uses the Kanso kits, without the Haiku kernel gate (December 2026).
