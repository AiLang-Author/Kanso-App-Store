# Neural Amp Modeler

Plays guitar through real amps, as a VST3 plug-in with a native window. A neural network has learned how one amp sounds with one setting, and the result is a `.nam` file, a capture. Players share thousands of them.

- Upstream: https://github.com/sdatkinson/NeuralAmpModelerPlugin, version 0.8.2, at the commit in `SOURCES`
- Licence: MIT, file `LICENSE`. `pack-kpac.sh` adds the texts of the libraries.
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/neural-amp-modeler
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/neural-amp-modeler/build.sh
KPAC=/path/to/kpac Multimedia-Audio/neural-amp-modeler/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13 and CMake.

## Dependencies

`kanso_base >= 2026.4`. These are linked in: NeuralAmpModelerCore, AudioDSPTools and nlohmann/json (MIT), Eigen (MPL 2), parts of iPlug2 and WDL (their own licence), and the plug-in SDK (MIT).

## Test

Open MediaWerks, import a dry guitar, add Neural Amp Modeler from FX, and double-click it. Open an amp with the folder button, or drop a `.nam` file on the window. Play: the meters move and the guitar sounds like that amp.

- No amps come with it. There are many at https://www.tone3000.com. `MediaWerks/Presets/Neural Amp Modeler` in the home folder is the place it looks at first.
- The arrows go to the next file in the same folder. A click on the name shows them all.
- A capture of an amp alone needs a cab after it, or it sounds harsh. The cab row opens `.wav` files, and cabs that are `.nam` files. Captures of an amp with its cab need none, so switch the cab off there.
- Settings has the level of the output, the calibration for an interface, and the size of the newer captures (A2), which begin at the smallest one: 1 sounds closest to the amp, 0 needs the least power.
- Double-click a knob for its normal value. Shift turns it slowly. The wheel, Tab and the arrow keys work too.

NAMp Rations uses the same captures with several pedals and amps in a row. This one is a single amp and cab on one page. It also plays LSTM captures, captures with two channels, and `.nam` files as cabs, and it can set the size of a capture.

## What does not work

- Not tried yet: a guitar at the input, and a track with one channel.
- Kanso gives no program real-time priority yet (F-034 in its fix list). With large captures and a small buffer, the sound may drop out while other programs are busy.
- The setup of the original is not read from presets of other systems, though what it saves has the same form. The two count as different plug-ins.

## Notes

The original draws with iPlug2. Only two of its headers are used here, for a few types. `src/Rig.cpp` does what `NeuralAmpModeler.cpp` does: the same parts of the original in the same order. `src/AmpView.cpp` is the window, drawn with the Interface Kit.

- Files are opened in a thread of their own, so the window and the sound go on.
- An empty name in a saved state takes the amp out. The original keeps the one from before, so its test for changing cabs during playback needs the name of the amp in its states.
- A mixdown makes the plug-in forget what it heard before. So two mixdowns of a song are the same.
- `host/CMakeLists.txt` with `NAM_NO_WINDOW=ON` builds it for the build machine, where `test_stereo_plugin` of the original can load it.

These parts of the plug-in SDK are off because the plug-in does not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there.
