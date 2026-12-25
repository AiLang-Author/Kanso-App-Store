# How the PC's Ardour engine was built

Unchanged copies from `/data/sandboxes/ardour/work` on the PC, saved 2026-12-25.
Kept as a record; not used by the current build.

- `build-deps.sh`: downloads and builds every library, then Ardour 9.11.
- `install-x11-shim.sh`, `gen-x11-stubs.py`: the X11 stand-in the GTK GUI needed.
- `native.ini`: Meson settings.
- `ardour-9.11.0-pc-edits.patch`: every difference between the PC's source and
  the upstream 9.11.0 release. Three engine files (two ALSA fixes and the
  generated `config_text.cc`) and three GTK files.

The result was compiled with GCC 12.3, so it can't be shipped under the
one-compiler rule.
