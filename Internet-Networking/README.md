# Internet & Networking — Quality, Asset Setup & Packaging Policy

**Quality, reliability, and usability are publication gates, not feature requests.**

Every app in `Internet-Networking` must meet the store-wide standards in [APP_POLICY.md](../APP_POLICY.md) and [AGENT/UI_STANDARDS.md](../AGENT/UI_STANDARDS.md):

- **Actually works end-to-end:** Launches cleanly, connects and transfers reliably without crashes or silent failures.
- **No mystery-meat UI:** Connection settings, status indicators, menus, and controls must be clearly labeled and discoverable.
- **Code quality & packaging:** Follow [AGENT/ENGINEERING_STANDARD.md](../AGENT/ENGINEERING_STANDARD.md), [AGENT/CODE_HYGIENE.md](../AGENT/CODE_HYGIENE.md), and [App-Store-Scripts-Tools-Packager/README.md](../App-Store-Scripts-Tools-Packager/README.md).
- **Easy-to-locate assets & point-and-click setup:** Profiles, certificates, or external data must be configured through a graphical point-and-click UI—never terminal-only setup for GUI apps.
- **Documented testing:** Verify core networking and UI behavior in `docs/test-record.txt`.
