# Kanso OS AI Assistant

Desk character and host for Kanso. Copyright (c) 2026 Sean Collins, 2 Paws Machine and Engineering. MIT license.

The desk model calls tools itself. `Write` saves files in the user's `Assistant` folder. `Read` and `Find` stay under the home directory. `Launch` starts a program by its `/usr/bin` name. `Open` opens a file in StyledEdit. A whole application, or anything past a small file, is too big for the desk: it should say so and offer a starting point.

Long URLs are drawn inside the speech bubble. The click uses the full address.

- Upstream: native Kanso app
- Licence: MIT, file `LICENSE`
- Store category: Productivity-Office; Deskbar section: System
- Status: works with gaps

## Layout

- `desk/` is the host, the door, and the desk tools.
- `../assistant-workspace/` is the workspace window and its agent.
- `mascot/` and `data/` are the Kanso replicant and its poses. The system image is built from them.
- `face/` is the animated face.

`/usr/bin/Assistant` on a Kanso system is the mascot. The host binary is `assistant-host`.

## Build

The desk host is rebuilt with `desk/build.sh`. The mascot target in the Kanso OS tree is `kanso_bin_Assistant`. The compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`.

## Test

Start Assistant. The mascot should show, and the desk host should answer in its window.

## What does not work

A test run has not been recorded.

## Notes

`desk/` is the host. `mascot/` is the replicant.
