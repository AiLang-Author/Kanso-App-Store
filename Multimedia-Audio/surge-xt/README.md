# Surge XT

A synthesizer as a VST3 instrument with a native window, by the Surge Synth Team. Two scenes with three oscillators each, twelve LFOs, 16 effects, and 3500 sounds.

- Upstream: https://github.com/surge-synthesizer/surge, version 1.4.2, at the commit in `SOURCES`
- Licence: GPL 3, file `LICENSE`. Most libraries are GPL 3 or MIT, and `pack-kpac.sh` adds their texts to the package. The Voxengo impulses may only be passed on complete, unaltered and free of charge.
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/surge-xt
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/surge-xt/build.sh
KPAC=/path/to/kpac Multimedia-Audio/surge-xt/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13 and CMake. The sources need 1.5 GB of disk space, because the sounds are in them.

## Dependencies

`kanso_base >= 2026.4` and `mediawerks >= 9.11.0.9`. In an older MediaWerks it stays silent. The plug-in SDK (MIT) is linked in.

## Test

Open MediaWerks, add a MIDI track with the instrument Surge XT, and double-click it in the track. Click the keyboard in the window, or play a MIDI clip.

- The name at the top opens the menu of sounds, and the arrows beside it go to the next one. Save keeps a sound under My sounds, in `MediaWerks/Presets/Surge XT` in the home folder.
- Drag a slider, with Shift for fine steps, or use the wheel. Double-click for the normal value. The right button has more: follow the tempo, a larger range, off.
- Click a source such as LFO 1 twice, or Route, and drag sliders to say how much it changes them. Double-click takes that away.
- The menu beside the LFO picture sets its shape. Step Sequencer: draw the steps, the right button sets the loop. MSEG and Formula: Edit opens the editor.
- In the MSEG editor a double-click makes or removes a point, and the right button changes the line between two.
- A formula is used after Apply. One with a mistake, or one that never ends, is refused with the reason.
- Standard tuning opens the menu of scales, and .scl and .kbm files. The tuning belongs to the song.
- The boxes A1 to G4 are the effects. The right button turns one on or off.
- The line at the bottom says what the control under the mouse does.

For the vocoder and other sounds that listen: click the plug-in in the track with the right button and choose a track under Side input.

## What does not work

- Not tried yet: a real sound card, a MIDI keyboard and an MPE controller.
- MPE cannot be turned on. A few sounds need the pressure of an MPE keyboard and stay silent without it.
- Some sounds have random parts, so two mixdowns differ a little. Most are the same to the bit.
- The side input is 32 samples late, less than a thousandth of a second.
- Left out: other looks (skins), search and favourites for sounds, learning MIDI controllers, the editor for scripts that make wavetables, control over the network (OSC), and tuning by MTS-ESP.
- There is no undo inside the window. Undo in MediaWerks covers adding and removing the plug-in.
- Songs that were made with the original on another system do not bring their settings. Save the sound as .fxp there.

## Notes

The original draws with JUCE in an X11 window. This one does not: `src/SurgeView.cpp` draws with the Interface Kit. It takes the places of the controls from the engine, which has them for the original window. The engine is unchanged. `host/engine.cmake` only gives it `src/Paths.cpp`, which says where the user's files are.

- The formulas of LFOs and wavetables are in Lua, so its interpreter is linked in. Many of the sounds need it.
- A mixdown starts the sound and its random numbers anew. The original goes on from what played before.
- Numbers close to zero are taken as zero while it runs. Without that, sounds that fade out take eight times as long.
- Its side input always has two channels. MediaWerks asks for none while nothing is connected.

These parts of the plug-in SDK are off because the plug-in does not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there.
