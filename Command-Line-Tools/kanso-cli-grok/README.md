# kanso-cli-grok

The Grok CLI command-line agent from xAI, as a Kanso store package of kind
`cli`.

- Upstream: https://x.ai
- Licence: xAI's own terms. The package holds no xAI code: kpac
  downloads the vendor's binary at install time from the address in
  `kanso-cli-grok.meta` and checks its SHA-256 and size.
- Store category: Command-Line Tools
- Status: packed and installed on the Kanso PC (R4)

## Build

Nothing is compiled. `kanso-cli-grok.meta` is the package: name, version, the
pinned vendor checksum and the fetch line. Pack it with kpac and sign it
with `App-Store-Scripts-Tools-Packager/kpac-sign.sh`.

## Test

Install it, then run the agent's `--version` in a Terminal. It runs in the
Kanso CLI jail.

## What does not work

- The auto-updater is off; a new version is a new pinned package.
- No API login or OAuth data is in the package, and none may be added.
