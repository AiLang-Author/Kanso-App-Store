# Iceweasel

The web browser, from Firefox.

- Upstream: https://www.mozilla.org/firefox, 153.5 ESR and 161.0
- Licence: MPL v2, the text comes with the upstream source
- Store category: Internet-Networking; Deskbar section: Internet & Networking
- Status: works. It is in the store and the system image.

## Build

The Kanso build (patch series, `mozconfig` and script) is in the Kanso OS repository, `src/kanso/apps/iceweasel`. This folder has the source addresses, checksums and the older HaikuPorts patches.

## Dependencies

`kanso_base >= 2026.4`.

## Test

Open a page with video and one with a sign-in form.

## What does not work

See the notes in the Kanso OS folder.

## Notes

**Read `WIDEVINE_LOCKED.md` before changing anything**: protected video works and is easy to break.
