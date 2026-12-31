# Graphics & Design — Quality, Asset Setup & Packaging Policy

**Quality, reliability, and usability are publication gates, not feature requests.**

Every app in `Graphics-Design` must meet the store-wide standards in [APP_POLICY.md](../APP_POLICY.md) and [AGENT/UI_STANDARDS.md](../AGENT/UI_STANDARDS.md):

- **Actually works end-to-end:** Launches cleanly, renders accurately without visual corruption or crashes, and saves/exports reliably.
- **No mystery-meat UI:** Tools, brushes, palettes, menus, and settings must be clearly labeled and discoverable without guessing hidden shortcuts.
- **Code quality & packaging:** Follow [AGENT/ENGINEERING_STANDARD.md](../AGENT/ENGINEERING_STANDARD.md), [AGENT/CODE_HYGIENE.md](../AGENT/CODE_HYGIENE.md), and [App-Store-Scripts-Tools-Packager/README.md](../App-Store-Scripts-Tools-Packager/README.md).
- **Easy-to-locate assets & point-and-click setup:** External fonts, brushes, palettes, templates, or plugin packs must be easy to locate and import through a graphical point-and-click UI into the app's packaged data folder—never terminal-only setup.
- **Documented testing:** Verify rendering, file I/O, and UI behavior in `docs/test-record.txt`.
