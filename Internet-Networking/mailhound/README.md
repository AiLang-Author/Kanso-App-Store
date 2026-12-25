# Mail Hound

The mail program, from Thunderbird.

- Upstream: https://www.thunderbird.net, version 160.0
- Licence: MPL v2, the text comes with the upstream source
- Store category: Internet-Networking; Deskbar section: Internet & Networking
- Status: works. It is part of the system image.

## Build

```sh
export KANSO_OS_DIR=/path/to/Kanso-Operating-System
Internet-Networking/mailhound/build.sh
```

The script downloads the source and checks it. `CMakeLists.txt` builds the launcher; the Kanso OS image build uses it.

## Dependencies

The Kanso GCC 13 toolchain and sysroot (`KANSO_BR_OUT`).

## Test

Open it and add a mail account.

## What does not work

Nothing recorded.

## Notes

`OS_TARGET.md` lists the changes for Kanso. `icedove/` is the older HaikuPorts recipe.
