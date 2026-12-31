# Files & Backup — Quality, Asset Setup & Packaging Policy

**Quality, reliability, and usability are publication gates, not feature requests.**

Every app in `Files-Backup` must meet the store-wide standards in [APP_POLICY.md](../APP_POLICY.md) and [AGENT/UI_STANDARDS.md](../AGENT/UI_STANDARDS.md):

- **Actually works end-to-end:** Launches cleanly and performs file, archive, search, or backup operations reliably without crashes or data loss.
- **No mystery-meat UI:** Actions, destructive confirmations, menus, and settings must be clearly labeled and discoverable.
- **Code quality & packaging:** Follow [AGENT/ENGINEERING_STANDARD.md](../AGENT/ENGINEERING_STANDARD.md), [AGENT/CODE_HYGIENE.md](../AGENT/CODE_HYGIENE.md), and [App-Store-Scripts-Tools-Packager/README.md](../App-Store-Scripts-Tools-Packager/README.md).
- **Easy-to-locate assets & point-and-click setup:** GUI tools must configure targets, archives, or plugins through a graphical point-and-click UI—never terminal-only setup.
- **Documented testing:** Verify file operations and UI behavior in `docs/test-record.txt`.
