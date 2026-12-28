# CHOW Tape Model

An analog tape machine as a VST3 plug-in with a native window, by Jatin Chowdhury (chowdsp). It is modelled after the Sony TC-260: saturation, compression, loss at the playhead, worn tape, wow and flutter.

- Upstream: https://github.com/jatinchowdhury18/AnalogTapeModel, version 2.11.4, at the commit in `SOURCES`
- Licence: GPL 3, file `LICENSE`
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/chow-tape
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/chow-tape/build.sh
KPAC=/path/to/kpac Multimedia-Audio/chow-tape/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13, and Python 3 on the build machine for the presets and the neural networks.

## Dependencies

`kanso_base >= 2026.4`. The plug-in SDK (MIT) is linked in.

## Test

Open MediaWerks, add CHOW Tape Model to an audio track from FX, and double-click it. Play the song and turn Drive up. Choose a preset at the bottom, for example Sink and then Chorus IV.

- Knobs: drag up and down or use the wheel. Shift is for a fine turn, a double-click goes back to the value of the preset. A slider goes to where it is clicked.
- Each panel has tabs. An orange dot is under those that are on, and the power sign at the bottom of a panel turns one on or off.
- The line under the panels says what the control under the mouse does.
- Everything works from the keyboard too: Tab goes from control to control, the arrow keys turn or choose, and Space presses.
- Oversampling has its own settings for mixdowns, under In a mixdown.

## What does not work

- Not tried yet: a live instrument through it, a real sound card, mono tracks.
- Settings saved by the original on another system are not read, and neither are its preset files. The 94 presets it comes with are built in.
- A mix group follows what is turned in a window, not automation.

## Notes

The original is made with JUCE and draws in an X11 window. This one has neither: `src/Tape.cpp`, `src/Magnet.cpp` and `src/Parts.cpp` are the sound, written again after the original, and `src/TapeView.cpp` draws the window with the Interface Kit. `src/Layout.h` says what is where in it. Only the presets and the neural networks of the STN mode come from upstream's files, through the scripts in `tools`.

With settings that stand still each stage sounds like the original, built from the same commit: `docs/test-record.txt` has the numbers. These things are different on purpose:

- Settings glide, and oversampling, the STN and V1 modes and Mid/Side change in a short silence. In the original some of them click.
- The delay is the same whether a stage is on or off, so tracks stay together. It only changes with the oversampling.
- The STN mode always takes the network that belongs to the settings. The original reads them in an order that changes from start to start, and with it the sound.
- The loss filter keeps nothing of older settings when a knob moves.
- The dry sound and the makeup of the filters are in time with the tape. In the original they are half a sample off.
- Wow and flutter in time with the song have the length that the menu says. In the original they are four times too fast.
- Each mixdown of a song is the same, because the random parts start at the same place.

These parts of the plug-in SDK are off because the plug-in does not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there.
