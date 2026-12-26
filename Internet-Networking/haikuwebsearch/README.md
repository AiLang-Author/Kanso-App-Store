# HaikuWebSearch

A Haiku Application that provides a replicant to search the internet.

- Upstream: https://github.com/Oyami-Srk/HaikuWebSearch, version 0~git. The source here is that release with Kanso edits.
- Licence: MIT, file `LICENSE`
- Store category: Internet-Networking; Deskbar section: Internet & Networking
- Status: works with gaps

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_HaikuWebSearch
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages.

## Test

Start HaikuWebSearch, type some words and press Enter. The results open in
the web browser. Drag the handle in the corner onto the desktop, quit the app
and search from there too. With SearXNG stopped, a message says so.

## What does not work

Kanso does not ship SearXNG yet. Without one on this PC, or on the PC that
hosts the virtual machine, there are no results.

When jails get their own network (`SANDBOX.md`, J2), a jailed program and a
jailed browser cannot reach a service on this PC. SearXNG needs an exception
then.

Tested 2026-12-26 on Kanso V1 Beta R4 in a virtual machine: the window, Enter,
the Search button, the desktop replicant, and the message.

## Notes

Searches go to SearXNG on port 8888: `127.0.0.1`, then `10.0.2.2`. The
variable `SEARXNG_URL` names another address. More search pages can be listed
in `KansoWebSearch/engines` in the user's settings folder, one `Name address`
on a line with `%s` for the words; a right click on Search picks one.

The `.recipe` names the original source address and checksum. The port notes are in `docs/plan/PORTS_STATUS.md`.
