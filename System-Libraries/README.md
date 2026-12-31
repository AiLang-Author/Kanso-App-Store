# System Libraries — Policy & Packaging Standard

**Shared libraries are foundational infrastructure: do not send half-finished, untested, or duplicate libraries to this repo.**

Libraries that more than one app uses live here **once**, in one folder per group. An app never carries its own private copy of a shared library. Because every app in the store depends on these packages, a broken or sloppy library breaks the entire ecosystem.

| Folder | What is in it |
|---|---|
| `qt/` | Qt 6, Kanso's Qt plug-ins, and what Qt needs |
| `x11/` | X11 client libraries, and `kanso_x11` |
| `text/` | ICU, HarfBuzz, Graphite2 |
| `media/` | FFmpeg 6 and codecs |
| `system/` | Compression, encryption, D-Bus, OpenMP |
| `audio-plugins/` | VST3 and LV2 headers and the patches for them. Source only, no packages |

## Publication Gates for `System-Libraries/`

Every library or update submitted to `System-Libraries/` must meet all of the following:

1. **Actually works on Kanso OS:** It must build cleanly with the Kanso SDK compiler (GCC 13.2, or clang only when GCC cannot build upstream), link without missing symbols, and be verified at runtime by at least one real consuming app on Kanso OS—not merely "it compiled".
2. **No broken or stubbed backends:** Do not ship libraries with silently disabled core features, stubbed-out audio/video/rendering paths, or Linux-only runtime assumptions (such as stray PulseAudio, ALSA, or D-Bus requirements where native Kanso kits apply).
3. **Anti-bloat & code quality:** Follow [AGENT/ENGINEERING_STANDARD.md](../AGENT/ENGINEERING_STANDARD.md) and [AGENT/CODE_HYGIENE.md](../AGENT/CODE_HYGIENE.md). Do not add heavy transitive dependency trees without clear justification.
4. **Clean, explained patches:** Keep patches minimal and self-contained; every patch must state at the top what it changes and why.
5. **Exact layout & metadata:**
   - Packages install under `/usr/lib/kanso/lib/<package>/` as packages of kind `lib`, packed from each group's `packages.json` using [App-Store-Scripts-Tools-Packager/kpac-pack-lib.py](../App-Store-Scripts-Tools-Packager/kpac-pack-lib.py).
   - Declare exact `requires` and `provides` (`so:<library>`) and clean `RUNPATH`s so consuming apps resolve libraries predictably.
   - Include exact upstream versions, SHA-256 checksums, licences (installed to `/usr/share/kanso/<package>/licenses`), and an entry in [THIRD_PARTY.md](../THIRD_PARTY.md).
6. **Passes every packager check:** Must pass `kpac-self-contained.py`, `kpac-deps-check.sh`, `kpac-needed-check.sh`, and `kpac-install-check.py` (see [App-Store-Scripts-Tools-Packager/README.md](../App-Store-Scripts-Tools-Packager/README.md)).
7. **Nothing generated or machine-specific in git:** Never commit `.kpac` files, build artifacts, source archives, or machine-specific paths (`/home/<name>`, `/tmp`, etc.).

See also [APP_POLICY.md](../APP_POLICY.md).
