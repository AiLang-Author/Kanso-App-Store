# kanso-cli-claude

The Claude Code command-line agent from Anthropic, as a Kanso store package of kind
`cli`.

- Upstream: https://claude.com/claude-code
- Licence: Anthropic's own terms. The package holds no Anthropic code: kpac
  downloads the vendor's binary at install time from the address in
  `kanso-cli-claude.meta` and checks its SHA-256 and size.
- Store category: Command-Line Tools
- Status: packed and installed on the Kanso PC (R4)

## Build

Nothing is compiled. `kanso-cli-claude.meta` is the package: name, version, the
pinned vendor checksum and the fetch line. Pack it with kpac and sign it
with `App-Store-Scripts-Tools-Packager/kpac-sign.sh`.

## Test

Install it, then run the agent's `--version` in a Terminal. It runs in the
Kanso CLI jail.

## What does not work

- The auto-updater is off; a new version is a new pinned package.
- No API login or OAuth data is in the package, and none may be added.
