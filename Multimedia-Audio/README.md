# Multimedia & Audio — Quality, Asset Setup & Packaging Policy

**Quality, reliability, and usability are publication gates, not feature requests.**

Every app in `Multimedia-Audio` must meet the store-wide standards in [APP_POLICY.md](../APP_POLICY.md) and [AGENT/UI_STANDARDS.md](../AGENT/UI_STANDARDS.md):

- **Actually works end-to-end:** Launches cleanly, plays/records/processes media reliably without crashes, and has working audio/video output and input.
- **No mystery-meat UI:** Controls, transport buttons, menus, and settings must be clearly labeled and discoverable without guessing hidden shortcuts or reading source code.
- **Code quality & packaging:** Follow [AGENT/ENGINEERING_STANDARD.md](../AGENT/ENGINEERING_STANDARD.md), [AGENT/CODE_HYGIENE.md](../AGENT/CODE_HYGIENE.md), and [App-Store-Scripts-Tools-Packager/README.md](../App-Store-Scripts-Tools-Packager/README.md). No hacky workarounds or silently disabled features.
- **Easy-to-locate assets & point-and-click setup:** Apps that use external soundfonts, sample libraries, codecs, plugins, presets, or disc/ISO media must keep packaged assets easy to locate and provide a graphical point-and-click import/setup flow into the app's own packaged data folder—never terminal-only setup or manual file hunting.
- **Documented testing:** Verify audio, playback/processing, and UI behavior in `docs/test-record.txt`.
