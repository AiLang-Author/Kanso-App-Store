# ZL Equalizer

An equalizer with 24 bands as a VST3 plug-in with a native window, by zsliu98 (ZL Audio). Each band can be dynamic: its gain follows the sound, or another track through the side-chain.

- Upstream: https://github.com/ZL-Audio/ZLEqualizer, version 1.4.2, at the commit in `SOURCES`
- Licence: AGPL 3, file `LICENSE`. Highway (Apache 2.0 or BSD 3-Clause) and zldsp_fft are linked in; their licences are in the package.
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/zl-equalizer
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/zl-equalizer/build.sh
KPAC=/path/to/kpac Multimedia-Audio/zl-equalizer/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. The plug-in SDK (MIT) is linked in.

## Test

Open MediaWerks, add ZL Equalizer to an audio track from FX, and double-click it. Play the song and double-click in the graph to add a band.

- Drag a band to move it. The wheel changes its Q, with Control or Command its slope, and Shift is for fine steps. A double-click on a band sets its gain to 0, a right click opens its menu.
- Dynamic makes the gain of a band go to Target gain when the sound is over Threshold. The small ring in the graph is the target and can be dragged too. Learn finds the threshold and the knee while the song plays.
- The line at the bottom says what the control under the mouse does.
- Everything works from the keyboard too: Tab goes from control to control, the arrow keys turn or choose, and Space presses. In the graph the arrows move the chosen band, Page Up and Page Down choose one, Enter adds one, Delete removes it and Space turns it on or off.
- The window can be made larger; the graph gets the room.

## What does not work

- Not tried yet: a real sound card, mono tracks, a side-chain from another track in MediaWerks.
- Not here from the original: EQ Match, the preset browser, choosing several bands at once, the piano keys, the loudness meter and the collision display, other languages and colours.
- Settings and presets saved by the original on another system are not read.
- Turning a band or the equalizer on or off, and changing the kind of a filter, can click while something plays. This comes from the engine of the original. Gain, frequency and Q glide.
- While Learn is on, two mixdowns of a song differ, because the band goes on learning. Turn it off before a mixdown.

## Notes

The original is made with JUCE and draws in an X11 window. This one has neither. The sound is the original's own engine, `source/dsp` and `source/zlp/controller.cpp`, unchanged. `src/shim` stands in for the few pieces of JUCE that those files name. `src/Equalizer.cpp` connects the engine to the host, `src/EqView.cpp` draws the window with the Interface Kit, `src/Layout.h` says what is where in it, and `src/Graph.cpp` works out the curves and the spectrum with the original's filters and Fourier transform.

The logos of ZL Audio are not under the AGPL, so they are not used.

These parts of the plug-in SDK are off because the plug-in does not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there.
