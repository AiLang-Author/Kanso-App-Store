# Big Bubble Muff

A fuzz pedal as a VST3 plug-in: the Russian "Bubble Font" Big Muff Pi, simulated as one circuit.

- Upstream: https://github.com/rations/Big-Bubble-Muff-VST3, version 0.1.0, at the commit in `SOURCES`
- Licence: MIT, file `LICENSE`. The font in it is under the SIL Open Font License.
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/big-bubble-muff
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/big-bubble-muff/build.sh
KPAC=/path/to/kpac Multimedia-Audio/big-bubble-muff/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13, and the build machine's own `g++` for a small tool that puts the art into the source. `SOURCES` names the exact upstream versions and the Kanso patch put on them.

## Dependencies

`kanso_base >= 2026.4`. The plug-in SDK, Cairo and Pixman are linked in.

## Test

Open MediaWerks, add BigBubbleMuff to an audio track from FX, and double-click it. Turn a knob, press the footswitch, and listen to the song with it on and off. Press Save in the window, give the preset a name, change a knob and choose the preset again: the knob goes back.

The knobs are Sustain, Tone and Volume, and below them Output and Gate. Hold Shift for a fine turn.

## What does not work

- Not tried yet: playing a guitar through it live.
- Upstream's LV2 version is not packaged. MediaWerks uses the VST3.

## Notes

The window is native: Cairo draws the picture and a BView shows it. There is no X11 in it. The view is shared with the other ports, in `System-Libraries/audio-plugins/plugview`. It needs a host that offers a native view, which MediaWerks does from 9.11.0.4 on. The window is 765 pixels high; from 9.11.0.6 on, MediaWerks makes it fit a smaller screen and lets you resize it.

Presets are text files in `.config/BigBubbleMuff/Presets` in the home folder.

These parts of the plug-in SDK are off because the pedal does not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there. The patch leaves out upstream's tools and tests for the same reason.
