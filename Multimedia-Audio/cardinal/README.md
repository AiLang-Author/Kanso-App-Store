# Cardinal

A modular synthesizer in a rack, as two VST3 plug-ins with a native window: Cardinal Synth is an instrument, Cardinal FX is an effect. Pick modules, put them in the rack, and join them with cables. It is a version of VCV Rack with its modules built in.

- Upstream: https://github.com/DISTRHO/Cardinal, version 26.02, at the commit in `SOURCES`
- Licence: GPL-3.0-or-later for the whole, file `LICENSE`. The artwork has other terms, see below.
- Store category: Multimedia-Audio
- Status: works with gaps

## Artwork: free of charge only

Many panels, and the knobs and sockets of Rack itself, may only be passed on for non-commercial purposes. Some others are used with a permission that their makers gave to Cardinal. So this package can be in a store that gives it away, but it must not be sold. `LICENSES.md` and `LICENSE-PERMISSIONS.md` have the terms of every part, and the package installs both.

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/cardinal
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/cardinal/build.sh
KPAC=/path/to/kpac Multimedia-Audio/cardinal/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13 and builds inside the source folder. The sources with their submodules need about 4 GB, and there are about 1600 files to compile. `build.sh CardinalMini` makes a small version for trying out changes.

## Dependencies

`kanso_base >= 2026.4`, `mediawerks >= 9.11.0.9`. Everything else is linked in: Rack, DPF, the audio file part of Carla, jansson, zstd, libarchive, libsamplerate, speexdsp, NanoVG, NanoSVG, and libsndfile with FLAC, Vorbis and Opus.

## Test

Open MediaWerks, import a MIDI file, add Cardinal Synth to its track, and double-click it. Play: the first patch is a simple synthesizer, and its sound follows the notes.

- A right click on an empty place in the rack shows the modules. Type a part of a name to search.
- Drag from one socket to another for a cable. A right click on a module has its presets and settings.
- Patches are `.vcv` files in `MediaWerks/Presets/Cardinal/patches` in the home folder. File > Open demo / example project has some to begin with.
- The module Audio File plays WAV, AIFF, FLAC, Ogg Vorbis, Opus and MP3 files.
- A song keeps its patch, so a file is only needed to use the patch somewhere else.

## What does not work

- The modules Carla and Ildaeil are left out. They load other plug-ins inside Cardinal, and their windows need X11. MediaWerks loads plug-ins itself.
- Audio To CV Pitch is left out, because it needs FFTW.
- The remote control over the network is off.
- The third version of the original, with eight inputs and outputs and control voltages, is not in the package.

- Without a graphics card the window is slow: 3 to 10 pictures a second in a virtual machine. The panels of a large patch then appear one after the other, within some seconds.
- File > Overwrite template can stop Cardinal from loading. Some modules, such as Solomon and the Surge XT waveshaper, crash when they are in the start patch. If that happens, delete `synth.vcv` or `fx.vcv` in `MediaWerks/Presets/Cardinal/templates` in the home folder. The same modules work in songs and in patches that you open.

## Notes

Two mixdowns of a song sound the same but differ in their bits when the patch has oscillators. They run on freely, as in real modular synthesizers. A patch without them, like the first one of the effect, gives the same bits.

`patches/native-window.patch` has all changes to the original. Most of it is in DPF, the framework below Cardinal:

- `dgl/src/pugl-extra/haiku.cpp` is the window: a BView in the view that MediaWerks gives it. It has the mouse, keys, clipboard, cursor and timers.
- `haiku_gl.cpp` draws with OpenGL into memory through EGL, and copies the picture into a bitmap that the view shows.
- Every plug-in window has a thread of its own, but Rack expects one thread for all windows. A global lock (`dgl/HaikuLock.hpp`) keeps them apart. A thread that wants both takes the window first, then this lock.
- `FileBrowserDialogImpl.cpp` opens files with the Kanso file panel.
- `plugins/Cardinal/src/ImGuiWidget.cpp` had the pointer in the wrong place after a quick move, in the file list and the text editor. The original adds the movement to a position that already has it.
- The code checks for `DISTRHO_KANSO`, not `__HAIKU__`, so the libraries keep their Linux parts.

These parts of the sound file libraries are off in `build.sh`, because the audio file module does not use them:

- Programs, examples, tests and documents: `--disable-programs`, `--disable-extra-programs`, `--disable-examples`, `--disable-oggtest`, `--disable-full-suite`, `--disable-doc`, `--disable-docs`, `--disable-doxygen-docs`.
- `--disable-cpplibs`: the C++ interface of FLAC. `--disable-sqlite` and `--disable-alsa`: only the programs of libsndfile use them.
- `--disable-mpeg`: Carla reads MP3 with a decoder of its own.
- `--disable-shared`: the libraries are linked into the plug-ins.
