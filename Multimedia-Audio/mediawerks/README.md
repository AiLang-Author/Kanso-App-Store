# MediaWerks

MediaWerks is a native audio workstation frontend for [Ardour 9.11](https://ardour.org/) on [Kanso OS](https://github.com/AiLang-Author/Kanso-Operating-System).

The binary is `ardour-ui`, and the application signature is `application/x-vnd.kanso-mediawerks`.

## What it is

Kanso OS is a Linux-kernel-powered fork of Haiku OS. MediaWerks is built in the native BeAPI style: it uses Kanso's application, window, view, interface, and tracker kits directly. Those kits lead down to the OS interfaces and system calls without a GTK, Qt, or other GUI compatibility/adapter layer.

MediaWerks provides the native Kanso UI for Ardour. It includes arrange, mixer, inspector, transport, device/setup, and plug-in views. The Ardour engine remains on the Linux side of the system: the UI links Ardour's `libardour` and uses the Linux audio and host facilities supplied by Kanso, including ALSA/PipeWire audio paths and Linux plug-in hosts.

This is a GUI/engine integration, not a rewritten Ardour engine:

- **Native UI:** BeAPI application and controls, built specifically for Kanso.
- **DAW engine:** Ardour 9.11, built from `engine/` and linked through `libardour`.
- **Audio backend:** Linux audio facilities exposed by Kanso.
- **Plug-ins:** support for VST2, VST3, LV2, LADSPA, and CLAP where available.
- **No adapter GUI:** no GTK or Qt translation layer sits between MediaWerks and BeAPI.

## Building

```sh
export OUT=~/kanso-mediawerks-out
engine-build/build-deps.sh fetch    # download and check the library sources
engine-build/build-deps.sh          # build the libraries
engine-build/build-x11.sh           # the X11 stand-in plug-in windows use
engine-build/build-engine.sh        # build Ardour's engine
make ENGINE_OUT=$OUT                # build MediaWerks
```

It needs the Kanso GCC 13 toolchain (`~/kanso-br`) and a Kanso OS checkout (`KANSO_OS_DIR`).

## What is in `engine/`

Ardour 9.11.0 without its GTK GUI: no `gtk2_ardour`, bundled GTK (`libs/tk`), canvas, widgets or control-surface plug-ins, all of which link GTK. The first commit of the folder has the upstream files unchanged, so `git log -- engine` shows every Kanso edit. Two of those are ALSA fixes made on the PC. `engine-build/pc-gcc12` records how the PC's engine was built.

Ardour is GNU GPL v2; the text is `engine/COPYING`.

This folder was the separate MediaWerks repository until it moved here. The code equals that repository's `main` at `af7a9ba`.

## Build

On the sandbox, the Makefile defaults match the existing prefix:

```
sh build.sh
```

On another machine, point the build at an installed engine and the Kanso headers:

- `PREFIX` — Ardour install prefix (`lib/ardour9`, headers, pkg-config)
- `SRCROOT` — unpacked Ardour 9.11 source
- `KANSO_FLAT` — Kanso flat BeAPI headers
- `KASEN_HOST` — kasen host headers
- `X11INC` — kanso_x11 headers

`OUT` defaults to `$PREFIX/bin/ardour-ui`.

Video monitoring is not wired. Stock Ardour plays a picture in time with the transport through harvid. Cutting picture in a preview window is a later editor, not this package.

## License

GPL-2.0-only. See `COPYING`. This program links libardour.
