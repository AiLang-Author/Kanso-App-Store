# Reorganization: what is still open

The Kanso App Store repo replaced Kanso-Ports on 2026-12-25. The old repo is
private. It holds the history of the native Kanso apps and the unfinished
Chromium work.

1. **Chromium** comes in once it builds and runs. Decide then whether
   `App-Store-Scripts-Tools-Packager/kpac-sign.sh` accepts it: it is built with Google's clang.
2. **Root password.** It is empty in the image. Lock root before R4 ships.
3. **MediaWerks paths.** The UI code has about 25 paths under
   `/data/sandboxes/ardour`. It can't be packaged until they are gone.
4. **SDK.** Build it before the R4 packages, so image, SDK and packages share
   one compiler.
5. **Ubuntu-copied libraries.** 28 of the 34 library packages are copied from
   the build machine and need source builds.
