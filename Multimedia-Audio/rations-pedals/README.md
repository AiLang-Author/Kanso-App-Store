# Rations Pedals

Five guitar pedals, each a VST3 plug-in: Boost, Chorus, Flanger, Delay and Reverb.

- Upstream: https://github.com/rations/rations-pedals, version 0.2.0, at the commit in `SOURCES`
- Licence: MIT, file `LICENSE`
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/rations-pedals
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/rations-pedals/build.sh
KPAC=/path/to/kpac Multimedia-Audio/rations-pedals/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13. `SOURCES` names the exact upstream versions and the Kanso patches put on them.

## Dependencies

`kanso_base >= 2026.4`. The plug-in SDK, Cairo and Pixman are linked in.

## Test

Open MediaWerks, add Rations Boost to an audio track from FX, and double-click it. Turn a knob, press the footswitch, and listen to the song with it on and off. Save, quit and open the song again: the pedal and its settings should still be there.

## What does not work

- Not tried yet: playing a guitar through them live, and a foot controller (MIDI learn).
- The stand-alone programs need JACK and are not packaged.

## Notes

The window is native: Cairo draws the picture and a BView shows it. There is no X11 in it. The view is the one of NAMp Rations, in `Multimedia-Audio/namp/haiku`; `haiku/` here has only what differs. It needs a host that offers a native view, which MediaWerks does from 9.11.0.4 on.

These parts of the plug-in SDK are off because the pedals do not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there. `RPEDALS_BUILD_TOOLS` are upstream's own checks and `RPEDALS_BUILD_STANDALONES` are the JACK programs.
