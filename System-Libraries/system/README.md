# System

Small system libraries that other library packages need: compression, encryption, D-Bus, OpenMP.

- Upstream: https://www.freedesktop.org, https://gnupg.org
- Licence: GPL v3 with the GCC exception (libgomp), LGPL v2.1 or later (libsystemd, libgcrypt, libgpg-error), AFL v2.1 or GPL v2 (D-Bus), BSD and MIT for the others
- Store category: System-Libraries
- Status: works with gaps

## Build

```sh
KPAC=/path/to/kpac ./build.sh              # every package below
KPAC=/path/to/kpac ./build.sh libgomp     # one of them
```

`packages.json` lists the packages, their versions and where each file comes from. The packages install under `/usr/lib/kanso/lib/<package>/`, and apps name them in `requires`.

| Package | Version | What it is |
|---|---|---|
| `libgomp` | 16 | GCC OpenMP runtime |
| `dbus` | 1.14.10 | D-Bus message bus library |
| `libsystemd` | 255.4 | systemd shared library |
| `libcap` | 2.66 | POSIX capability library |
| `libgcrypt20` | 1.10.3 | Cryptographic library |
| `libgpg-error` | 1.47 | GnuPG error codes |
| `brotli` | 1.1.0 | Brotli compression |
| `liblz4` | 1.9.4 | LZ4 compression |
| `liblzma` | 5.4.5 | XZ compression |

## Dependencies

`kanso_base >= 2026.4`.

## Test

Open a Qt app.

## What does not work

**Not built from source yet:** `libgomp`, `dbus`, `libsystemd`, `libcap`, `libgcrypt20`, `libgpg-error`, `brotli`, `liblz4`, `liblzma`. The packer copies them from the machine it runs on (Ubuntu 24.04), so they were not built with the SDK compiler. Each needs a recipe here before it can be signed for R4.

## Notes

`libgomp` is here because the system image has none (`BR2_GCC_ENABLE_OPENMP` is off).
