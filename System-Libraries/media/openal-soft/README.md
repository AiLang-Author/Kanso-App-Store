# OpenAL Soft — Kanso Media Kit backend

OpenAL Soft 1.25.2 with a native BSoundPlayer backend for Kanso OS.

All Linux audio backends (ALSA, PulseAudio, PipeWire, JACK) are disabled.
Audio goes through the Kanso Media Kit, which provides mixing, routing and
hardware abstraction.

## Files

- `haiku.cpp` — the backend: creates a BSoundPlayer, feeds it from OpenAL's
  mixer via the buffer callback
- `0001-kanso-haiku-media-backend.patch` — wires the backend into CMake and
  the backend registry (4 files patched)
- `build.sh` — cross-builds against the Kanso toolchain
- `COPYING` — LGPL-2.0+

## Building

```
KANSO_OS_DIR=~/kanso-wt/main ./build.sh
```

Output: `$KANSO_SOURCES_DIR/openal-soft-build/libopenal.so.1.25.2`

## Capture

Playback only for now. Capture (recording) can be added by implementing a
`HaikuCapture` class that uses `BMediaRecorder` or a similar input node.
