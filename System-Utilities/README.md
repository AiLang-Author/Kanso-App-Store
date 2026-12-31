# System Utilities — Quality, Asset Setup & Packaging Policy

**Quality, reliability, and usability are publication gates, not feature requests.**

Every app in `System-Utilities` must meet the store-wide standards in [APP_POLICY.md](../APP_POLICY.md) and [AGENT/UI_STANDARDS.md](../AGENT/UI_STANDARDS.md):

- **Actually works end-to-end:** Launches cleanly and reports or manages system state accurately without crashes or broken rendering.
- **No mystery-meat UI:** Controls, destructive action warnings, and settings must be clearly labeled and discoverable.
- **Code quality & packaging:** Follow [AGENT/ENGINEERING_STANDARD.md](../AGENT/ENGINEERING_STANDARD.md), [AGENT/CODE_HYGIENE.md](../AGENT/CODE_HYGIENE.md), and [App-Store-Scripts-Tools-Packager/README.md](../App-Store-Scripts-Tools-Packager/README.md).
- **Easy-to-locate assets & point-and-click setup:** GUI utilities must never require terminal setup or manual config editing to function.
- **Documented testing:** Verify utility behavior and UI in `docs/test-record.txt`.
