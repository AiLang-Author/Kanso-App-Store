# Voice Noise Suppression

Takes background noise out of a voice, as a VST3 plug-in with a native window. A network that was trained on speech decides what is voice and what is noise, such as fans, traffic or a room full of people.

- Upstream: https://github.com/werman/noise-suppression-for-voice, version 1.22, at the commit in `SOURCES`
- Licence: GPL 3, file `LICENSE`. RNNoise by Xiph is BSD 3-Clause, and `pack-kpac.sh` adds its text to the package.
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/noise-suppression
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/noise-suppression/build.sh
KPAC=/path/to/kpac Multimedia-Audio/noise-suppression/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13 and CMake.

## Dependencies

`kanso_base >= 2026.4`. RNNoise (BSD) and the plug-in SDK (MIT) are linked in.

## Test

Open MediaWerks, import a recording of a voice, add Voice Noise Suppression from FX, and double-click it. Play: the bar shows how sure it is that it hears a voice. It is green while the sound is let through, and the noise between the words is gone.

- Voice threshold: the line in the bar. Below it the sound is shut off. 85 to 95 % is good for most voices.
- Stay open: more, if the ends of words are cut off.
- Open early: more, if the starts of words are cut off. It makes the sound later by as much. MediaWerks evens that out in a song, but someone who sings and listens to themselves will notice.
- Mix: less brings back some of the sound as it was.
- Double-click a slider for its normal value. The wheel and the arrow keys work too.

## What does not work

- It is for voices only. A guitar, drums or other music are noise to it, and it takes them away.
- It works in songs with 48000 Hz only, as the network was made for that. In other songs the sound goes through unchanged, and the window says so.
- Not tried yet: a microphone.
- It cannot clean the microphone for other programs yet.
- Settings saved by the original plug-in on another system are not read. The two count as different plug-ins.

## Notes

The original draws with JUCE in an X11 window. This one has no JUCE in it. `src/PanelView.cpp` is made of the sliders of the Interface Kit. The bar is new, the original shows numbers for debugging. The engine and RNNoise are unchanged.

- The engine does not say how sure RNNoise is. So `host/CMakeLists.txt` lets the engine call RNNoise through a function in `src/Plugin.cpp` that takes note of it.
- A mixdown starts the network anew. So two mixdowns of a song are the same.
- `src/Atomic.cpp` has two functions of libatomic, which Kanso does not have.
- The original holds for 200 ms at least, whatever is set. Here the slider starts there.

These parts of the plug-in SDK are off because the plug-in does not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there.
