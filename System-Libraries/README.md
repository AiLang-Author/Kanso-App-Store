# System libraries

Libraries that more than one app uses, once, in one folder per group. An app never carries its own copy.

| Folder | What is in it |
|---|---|
| `qt/` | Qt 6, Kanso's Qt plug-ins, and what Qt needs |
| `x11/` | X11 client libraries, and `kanso_x11` |
| `text/` | ICU, HarfBuzz, Graphite2 |
| `media/` | FFmpeg 6 and codecs |
| `system/` | Compression, encryption, D-Bus, OpenMP |
| `audio-plugins/` | VST3 and LV2 headers and the patches for them. Source only, no packages |

They install under `/usr/lib/kanso/lib/<package>/`, as packages of kind `lib`. `App-Store-Scripts-Tools-Packager/kpac-pack-lib.py` packs them from each group's `packages.json`.
