# OpenCE

Halo: Combat Evolved, rebuilt from its decompiled source.

- Upstream: https://github.com/OpenCommunityEdition/OpenCE, main of 2026-12-27
- Licence: GNU AGPL v3 or later, see `LICENSE`
- Store category: Games; Deskbar section: games
- Status: works with gaps

## Build

`App-Store-Scripts-Tools-Packager/kpac-port.sh Games/opence` does it all. It
downloads the source and musl 1.2.5, checks their SHA-256, and compiles them
with the Kanso compiler. SDL3 comes from the Kanso OS checkout in
`KANSO_OS_DIR`.

## Dependencies

- kanso_base 2026.4 or newer: OpenGL, media kit, C and C++ libraries
- In the package: SDL3, built from the Kanso OS 3D kit
- To play: your disc of Halo: Combat Evolved for the PC, or a disc image (.iso)
  of the PC or the Xbox version
- For maps made by the community: the Halo Custom Edition installer

## Test

Put the disc image in your Downloads folder and start `opence` from the
Deskbar. Halo Disc Import opens and finds the image. Press Import, about 1.4 GB
for the PC version, and then Play Halo. The main menu follows. Start the
campaign and check the picture, the sound and aiming.

## What does not work

- Aiming in a window: the pointer can leave the window. Play fullscreen, or
  press F11 to change.
- Rumble on game controllers.
- The demo's disc has not been tried.

## Getting the maps

Halo Disc Import (`opence-import`) is in the Games menu, and opens by itself
when there are no maps. It looks at discs in the drive, in Downloads, on the
Desktop, in the home folder and on USB sticks; "Choose" takes any other file or
folder. It reads:

- a disc image of the PC or the Xbox version;
- the PC disc in the drive, or a folder with the disc's files;
- the Halo Custom Edition installer, whose maps go to
  `.opence/custom_edition`.

It decompresses the files itself. The installers are Windows programs, and it
never runs them. A damaged or incomplete file is refused. `opence-import --to
FOLDER FILE...` does the same without a window.

## Notes

Controllers that Kanso knows (Joystick Setup) work in the menus and the game.
SDL3 is built with `KANSO_SDL_JOYSTICK=ON` for that.

The server browser lists the public servers. Community Maps downloads maps;
most of them need the Custom Edition files.

Sound is buffered for 2048 samples, 43 ms, so a busy PC does not crackle.
`audio.buffer_frames` in `config.toml` changes it.

The game's data holds 32-bit pointers, so its code is compiled with 32-bit
longs and pointers (`gcc -mx32`) and joined with a 64-bit half into one
ordinary 64-bit program. It uses no 32-bit libraries and no kernel support for
x32. `port/kanso/README.md` in the patched source describes this.

Upstream reads the Xbox version's maps. The patch adds the PC version's, for
the campaign, multiplayer and the menu.

The maps, settings and saved games are in `.opence` in the player's home.
Removing the package leaves that folder.

While you play, the view follows the mouse itself, not the pointer, so it does
not stop at the edge of the screen. The pointer is not moved. In the menus it is
an ordinary pointer.

The game runs its rules 30 times a second, as on the Xbox, and draws the
frames between. `display.interpolation = false` in `config.toml` draws 30
frames a second.

`game-data.toml` lists the SHA-256 of a PC disc's maps. `JAIL_MOUNTS.md` is a
design for sharing the maps between users; it is not built.
