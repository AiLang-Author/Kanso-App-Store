# BYOD

Build Your Own Distortion: a pedalboard for guitar and bass as a VST3 plug-in with a native window, by Jatin Chowdhury (ChowDSP) and others. 69 pedals, from a Tube Screamer and a Big Muff to neural amp models, cabinets, wah, reverbs and a tuner, can be put on the board and connected in any order.

- Upstream: https://github.com/Chowdhury-DSP/BYOD, version 1.3.1, at the commit in `SOURCES`
- Licence: GPL 3, file `LICENSE`. JUCE (GPL 3) and other libraries are linked in; their licences are in the package.
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/byod
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/byod/build.sh
KPAC=/path/to/kpac Multimedia-Audio/byod/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13 and Python 3 on the build machine. It takes about 15 minutes.

## Dependencies

`kanso_base >= 2026.4`. The plug-in SDK (MIT) is linked in.

## Test

Open MediaWerks, add BYOD to an audio track from FX, and double-click it. Choose a preset, for example Players > Clapton, and play the song.

- Add pedal puts a pedal at the end of the chain. A right click on the board puts one there without cables, and a click on a cable puts one into it.
- Drag from an output (right edge of a pedal) to an input (left edge) to connect them. Drag a cable off an input to take it away. A pedal without cables goes into the cable that it is dropped on.
- The button at the top right of a pedal opens its menu: more settings, its cables, Replace with, Duplicate, Remove. Circuit parts, where a pedal has it, changes the resistors and capacitors of its circuit.
- Drag a knob up or down, with Shift for fine steps, or use the wheel. A double click sets it back.
- The line at the bottom says what the control under the mouse does.
- Everything works from the keyboard too: Tab goes from control to control, Page Up and Page Down from pedal to pedal. The arrow keys turn a knob or move the pedal, Space turns the pedal on or off, Enter opens its menu with the cables, and Delete removes it.
- Amp IRs can open an impulse response of your own, and GuitarML a model of your own (`.json`), at the end of their menus.
- Presets are saved in `MediaWerks/Presets/BYOD` in the home folder, and the Preset menu lists them under My presets. They are in the original's format, so files from other systems can be opened.

## What does not work

- Not tried yet: a real sound card, mono tracks, and a real MIDI controller.
- With MediaWerks 9.11.0.6 or older, the program does not quit while a menu of the plug-in is open. 9.11.0.7 mends that.
- The neural amps need a fast computer. At 48 kHz on an AMD FX-8320 from 2012, one GuitarML pedal takes about 55% of a core, and the preset Modern Hi-Gain takes all of one, so it can drop out while it plays. A mixdown is not affected.
- Left out: presets from the maker's server, the pedals that are sold apart, and the drawing of a pedal's circuit. The values of the circuit's parts can be changed.
- Own impulse responses and amp models are opened one file at a time, not as a folder.

## Notes

The original draws with JUCE in an X11 window. This one does not: `src/BoardView.cpp` draws the window with the Interface Kit, and `src/Layout.cpp` says where the controls of a pedal are. The pedals, the chain, the presets and the undo are the original's, with the parts of JUCE that they need for the sound. `tools/strip.py` copies them for the build without their window code and mends the mistakes that are listed in it. `src/shim` stands in for the parts of JUCE that belong to windows. `src/Board.cpp` puts the chain together, and `src/Desk.cpp` is between it and the window, because JUCE and the Interface Kit want a thread each.

A mixdown runs on a new copy of the board, so that echoes and sweeps start at the same place each time.

Off in this build, from upstream's options: `BYOD_BUILD_PRESET_SERVER` (presets over the network) and `BYOD_ENABLE_ADD_ON_MODULES` (closed parts that are sold apart). These parts of the plug-in SDK are off because the plug-in does not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there.
