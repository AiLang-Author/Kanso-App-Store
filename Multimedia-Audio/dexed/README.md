# Dexed

The sound of the Yamaha DX7 as a VST3 instrument with a native window, by Pascal Gauthier (Digital Suburban) and others. Six operators in 32 algorithms, with 1056 voices, and it opens the .syx files of the DX7.

- Upstream: https://github.com/asb2m10/dexed, version 1.1.1, at the commit in `SOURCES`
- Licence: GPL 3, file `LICENSE`. The FM engine (msfa, by Google) is Apache 2.0, file `LICENSE.msfa`, and the library for scales is MIT.
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/dexed
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/dexed/build.sh
KPAC=/path/to/kpac Multimedia-Audio/dexed/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13 and Python 3 on the build machine. It takes about half a minute.

## Dependencies

`kanso_base >= 2026.4`. The plug-in SDK (MIT) is linked in.

## Test

Open MediaWerks, add a MIDI track with the instrument Dexed, and double-click it in the track. Click the keyboard in the window, or play a MIDI clip.

- The name at the top opens the menu of voices, and the arrows beside it go to the next one.
- Voice begins a new voice, names it, stores it in the bank of the song, and opens and saves .syx files. Files in `MediaWerks/Presets/Dexed` in the home folder are in the voice menu under My files.
- Click the algorithm to choose another. Yellow operators are heard, green ones change the sound of others. The number of an operator turns it on and off.
- Drag the points of an envelope, or the numbers below it. Drag a knob up or down, with Shift for fine steps, or use the wheel.
- Playing and tuning has the pitch wheel, portamento, what the wheels and pedals do, MPE, and scales (.scl) and key maps (.kbm) of Scala.
- The line at the bottom says what the control under the mouse does.
- Everything works from the keyboard too: Tab goes from control to control, Page Up and Page Down from panel to panel, the arrow keys turn, Space and Enter press.

## What does not work

- Adding a track with Dexed needs MediaWerks 9.11.0.8. With an older one, put it on a MIDI track that is there already.
- Not tried yet: a real sound card, a MIDI keyboard and an MPE controller.
- MIDI program changes do not choose a voice. MediaWerks always sends the number 0.
- Left out: sending and receiving voices over MIDI (sysex), learning MIDI controllers, and tuning by MTS-ESP.
- Songs that were made with the original on another system do not bring their Dexed settings. Save the voice as .syx there.

## Notes

The original draws with JUCE in an X11 window. This one does not: `src/DexedView.cpp` draws with the Interface Kit. The FM engines, the filter and the voices are the original's, unchanged. `src/Synth.cpp` handles notes and controllers as the original does, and `src/shim` stands in for the few parts of JUCE that the engines name.

These are different on purpose:

- A mixdown sounds the same each time. The original starts from whatever is in memory, so voices with feedback differ from run to run.
- In mono mode a higher key takes over again, as up to version 1.0.1. In 1.1 it stays silent.
- The chosen engine and the portamento are always the ones that sound. In the original the window can say Modern while Mark I plays.
- Storing a voice with an operator off mutes that operator. The original mutes its mirror image, 6 for 1.
- MPE is a setting, and off at first.
- All notes off also ends notes that were transposed.

These parts of the plug-in SDK are off because the plug-in does not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there.
