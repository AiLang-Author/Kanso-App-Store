# First Night

An animated music video, 6 minutes 35 seconds, and a live test of Kanso's animation engine. Nothing is recorded: the drawings are vector files, turned into pixels while the song plays, the way a game draws its scenes.

- Upstream: none. Written for Kanso OS.
- Licence: Sean Collins Software License (SCSL v1.0), file `LICENSE`
- Store category: Multimedia-Audio; Deskbar section: Demos
- Status: works

## What it does

`FirstNight` opens a 960×540 window and plays the video. The window can be resized. Esc, Q or closing the window stops it.

`FirstNight --ask` asks first whether to watch it, and says it is a live animation engine test. It asks once per user. The Assistant runs it on a user's first start; the Assistant appears when the video ends or the answer is No. The mark is `~/.config/kanso/assistant/first_night.offered`, written before the question is shown. Starting First Night from the menu always plays it.

## How it works

- `FirstNight.cpp` is the window and the sound. It uses the media kit, no GTK.
- `player/` is an AILang program, `note.x`. It draws the picture into `/dev/shm/first_night-<uid>`.
- The song is the clock. The song time comes from the media services clock (the mixer's time source, which follows the sound card). The window writes it, and `note.x` draws the frame for that time. Without a mixer or sound card the video runs on system time.

`player/App/VIF.ailang` is a copy of the AILang library of that name. The only change is that it loads `tvgkern.bin` from the program's own folder. `tvgkern.S` is the source of that file.

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
export KANSO_AILANG=/path/to/ailang.x
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kpac-first-night
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. No other packages. No network.

## Test

Start First Night. The curtain and a robot under a spotlight appear within seconds, with music. Press Esc: the window closes and no `note.x` process is left.

## What does not work

Scenes with stage lights draw at 7 to 12 pictures a second on an AMD FX-8320, not 30. The picture stays with the song and skips frames.

## Notes

- `player/` comes from the standalone First Night folder, which also runs in the arcade cabinet. Two changes were made here: the shared folder is an argument, and the worker processes end when the player does.
- The curtain opens on black for a few seconds before the song's first scene. That is the film.
