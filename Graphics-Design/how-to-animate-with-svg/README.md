# How to Animate with SVG

How the First Night music video was made: the guide, all SVG drawings, the tools and the source.

- Upstream: none. Written for Kanso OS.
- Licence: Sean Collins Software License (SCSL v1.0), file `LICENSE`
- Store category: Graphics-Design; Deskbar section: Development
- Status: works

The guide is `HOWTO.md`. The package installs to `/usr/share/kanso/how-to-animate-with-svg`, and the menu entry opens that folder and the guide.

## Build

```sh
KPAC=/path/to/kpac Graphics-Design/how-to-animate-with-svg/build.sh
```

Only the small program behind the menu entry is compiled, with the Kanso GCC 13. The player's source, the converted sheets and the song are taken from `Multimedia-Audio/first-night`.

## Dependencies

`kanso_base >= 2026.4`. The film itself is the package `first-night`. The film and the guide need nothing else. Only the scripts in `tools/`, for changing the drawings, run in Node.js or Python, which the package does not install.

## Test

Choose How to Animate with SVG in the Development menu. The folder and the guide open.

## What does not work

`preview/index.html` needs a web server. Opened as a file, a browser refuses to load its parts.

## Notes

Do not run `tools/build.mjs` on sheets that were repaired by hand. It deletes `assets/`.
