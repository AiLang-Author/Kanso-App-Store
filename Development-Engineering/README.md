# Development & Engineering — Quality, Asset Setup & Packaging Policy

**Quality, reliability, and usability are publication gates, not feature requests.**

Every app in `Development-Engineering` must meet the store-wide standards in [APP_POLICY.md](../APP_POLICY.md) and [AGENT/UI_STANDARDS.md](../AGENT/UI_STANDARDS.md):

- **Actually works end-to-end:** Launches cleanly, builds/edits/runs projects reliably without crashes or broken rendering.
- **No mystery-meat UI:** GUI tools must have clear, labeled controls and discoverable settings without guessing hidden shortcuts.
- **Code quality & packaging:** Follow [AGENT/ENGINEERING_STANDARD.md](../AGENT/ENGINEERING_STANDARD.md), [AGENT/CODE_HYGIENE.md](../AGENT/CODE_HYGIENE.md), and [App-Store-Scripts-Tools-Packager/README.md](../App-Store-Scripts-Tools-Packager/README.md).
- **Easy-to-locate assets & point-and-click setup:** External toolchains, SDKs, firmware, or runtime data (such as Wine prefixes or CAD libraries) must be easy to locate and set up through a graphical point-and-click UI where applicable.
- **Documented testing:** Verify core workflows and UI behavior in `docs/test-record.txt`.
