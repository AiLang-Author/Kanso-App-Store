# NAMp Rations

A guitar pedalboard, as a VST3 plug-in.

- Upstream: https://github.com/rations/NAMp-rations, version 0.8.0, at the commit in `SOURCES`
- Licence: see the file, file `LICENSE`
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/namp
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/namp/build.sh
KPAC=/path/to/kpac Multimedia-Audio/namp/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13. `SOURCES` names the exact upstream versions and the Kanso patches put on them.

## Dependencies

`kanso_base >= 2026.4`. The plug-in SDK, Cairo and Pixman are linked in.

## Test

Open MediaWerks, add NAMp Rations to an audio track from FX, and double-click it. Its window should open, the knobs should turn, and the meters should move while the song plays. Save, quit and open the song again: the plug-in and its settings should still be there.

## What does not work

- The small sliders in the MediaWerks FX panel do not follow knobs turned in the plug-in's window until the song is opened again or an edit is undone.
- No amp captures come with it. Load `.nam` files from "Captures, MIDI, Settings".
- NAMp Rack, the stand-alone program, is not packaged.

## Notes

The window is native: Cairo draws the picture, `haiku/platform/` puts it in a BView. There is no X11 in it. It needs a host that offers a native view, which MediaWerks does from 9.11.0.4 on.

These parts of the plug-in SDK are off because the plug-in does not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there.
