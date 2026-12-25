# Media

Audio, video and picture libraries.

- Upstream: https://ffmpeg.org, version 6.1.2
- Licence: LGPL v2.1 or later (FFmpeg), BSD for the others
- Store category: System-Libraries
- Status: works with gaps

## Build

```sh
KPAC=/path/to/kpac ./build.sh              # every package below
KPAC=/path/to/kpac ./build.sh ffmpeg6     # one of them
```

`packages.json` lists the packages, their versions and where each file comes from. The packages install under `/usr/lib/kanso/lib/<package>/`, and apps name them in `requires`.

| Package | Version | What it is |
|---|---|---|
| `ffmpeg6` | 6.1.2 | FFmpeg 6 libraries |
| `opus` | 1.4 | Opus audio codec |
| `openh264-7` | 2.4.1 | OpenH264 video codec |
| `libsamplerate` | 0.2.2 | Sample rate conversion |
| `libwebp` | 1.3.2 | WebP mux and demux |

## Dependencies

`kanso_base >= 2026.4`.

## Test

Play a video in Telegram.

## What does not work

**Not built from source yet:** `opus`, `openh264-7`, `libsamplerate`, `libwebp`. The packer copies them from the machine it runs on (Ubuntu 24.04), so they were not built with the SDK compiler. Each needs a recipe here before it can be signed for R4.

**Taken out of the Telegram package:** `ffmpeg6`. They need a build of their own here.

## Notes

Nothing to add.
