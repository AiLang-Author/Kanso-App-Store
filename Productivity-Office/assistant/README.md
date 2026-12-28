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
- `face/arcade/` is the renderer of the animated figure, in AILang. It draws the SVG strips in `data/motion/`.

This folder is the only copy of the Assistant. The former repository, Kanso-OS-AI-Assistant, points here.

`/usr/bin/Assistant` on a Kanso system is the mascot. The host binary is `assistant-host`.

## Build

The desk host is rebuilt with `desk/build.sh`. The mascot target in the Kanso OS tree is `kanso_bin_Assistant`. The compiler is the Kanso GCC 13.

The same build makes `assistant-api`, `assistant-host` and `assistant-face`, and the package and the image carry all of them with the whole `data/` folder. `assistant-face` needs the AILang compiler: `KANSO_AILANG`, or `~/Ailang-Self-Hosting-/ailang.x`. The build stops when the compiler or a motion strip is missing. Without them the Assistant would show one still picture and shake it.

## Dependencies

`kanso_base >= 2026.4`, `searxng` for web search, and `first-night` for the first-start video. The store installs them too.

## Test

On a user's first start, First Night asks "Watch the music video?" (`Multimedia-Audio/first-night`). The figure appears after the answer, or after the video. It is asked once per user; without that program there is no question.

Start Assistant. The figure should breathe, blink and look around, and an answer should appear in its bubble. Right-click the figure or the gear and choose Quit Assistant: the figure goes, `pidof assistant-face` prints nothing, and Tracker keeps its process id.

## What does not work

- The first time a motion plays it can stutter while its strips are drawn. After that they are cached. All of them together take about 424 MB.
- Quit Assistant crashes Tracker on a system whose `libbe.so` still keeps a scripted replicant's message on the stack (`BShelf`, `B_CREATE_PROPERTY`).

## Notes

`desk/` is the host. `mascot/` is the replicant.
