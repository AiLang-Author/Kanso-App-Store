# Command-Line Tools — Quality & Packaging Policy

**Quality, reliability, and clean packaging are publication gates, not feature requests.**

Every tool in `Command-Line-Tools` must meet the store-wide standards in [APP_POLICY.md](../APP_POLICY.md):

- **Actually works end-to-end:** Runs reliably on Kanso OS without crashes, missing libraries, or silently disabled features.
- **Code quality & packaging:** Follow [AGENT/ENGINEERING_STANDARD.md](../AGENT/ENGINEERING_STANDARD.md), [AGENT/CODE_HYGIENE.md](../AGENT/CODE_HYGIENE.md), and [App-Store-Scripts-Tools-Packager/README.md](../App-Store-Scripts-Tools-Packager/README.md).
- **Easy-to-locate assets & clear usage:** Packaged data, manpages, and configuration expectations must be straightforward and documented in the tool's `README.md`.
- **Documented testing:** Verify execution (such as `--version` and core behavior) in `docs/test-record.txt`.
