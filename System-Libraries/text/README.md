# Text

Unicode and text shaping libraries.

- Upstream: https://icu.unicode.org, https://harfbuzz.github.io
- Licence: Unicode licence (ICU), MIT (HarfBuzz), LGPL v2.1 or later (Graphite2)
- Store category: System-Libraries
- Status: works with gaps

## Build

```sh
KPAC=/path/to/kpac ./build.sh              # every package below
KPAC=/path/to/kpac ./build.sh icu74     # one of them
```

`packages.json` lists the packages, their versions and where each file comes from. The packages install under `/usr/lib/kanso/lib/<package>/`, and apps name them in `requires`.

| Package | Version | What it is |
|---|---|---|
| `icu74` | 74.2 | ICU 74 Unicode libraries |
| `graphite2` | 1.3.14 | Graphite2 font rendering |
| `harfbuzz` | 8.3.0 | HarfBuzz text shaping |

## Dependencies

`kanso_base >= 2026.4`.

## Test

Open a Qt app with text in several scripts.

## What does not work

**Not built from source yet:** `icu74`, `graphite2`, `harfbuzz`. The packer copies them from the machine it runs on (Ubuntu 24.04), so they were not built with the SDK compiler. Each needs a recipe here before it can be signed for R4.

`harfbuzz` does not pack at the moment: the copied library needs GLib, which the base image does not have. Build it without GLib.

## Notes

Nothing to add.
