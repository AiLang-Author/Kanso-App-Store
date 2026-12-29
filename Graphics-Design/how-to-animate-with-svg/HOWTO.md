# How to animate with SVG files with low overhead

First Night is a 6 minute 35 second film. One lead, a shadow band, 12,000 frames at 30 pictures a second. The drawings start as SVG. While the song plays, the program does not parse SVG.

The rule is: draw the vectors once, and play back pixels.

A character sheet still takes about a fifth of a second to turn into pixels, after the scanline kernel. A frame is 33 ms. Rasterizing a pose on the frame that needs it would spend about 4 minutes inside a 6.5 minute song. The player never does that.

## What an SVG sheet is allowed to contain

`node tools/to_tvg.mjs` converts `assets/*.svg` into `assets_tvg/*.tvg`. Playback reads the TVG files. The converter accepts one kind of drawing, which is why the raster stays small:

- Paths only. Fills are flat six-digit hex. Alpha in the file is 255.
- Commands are absolute `M`, `L`, and `Z`.
- One subpath per fill.
- A stroke may sit on a fill only when that outline is 64 points or fewer.
- Few colours. The lead went from 3,612 colours to 18. Touching faces of one colour are one polygon, so seams have nothing to crawl on.

Gradients, curves, filters, images, and partial opacity are baked into those flat paths before this step. Straight alpha happens later, when a cell is blitted.

Do not run `tools/build.mjs` on sheets that were repaired by hand. It deletes `assets/`.

## What one frame does

The song is the clock. Frame `f` is `song_ms * 30 / 1000`. `data/timeline.i32` holds 12,000 rows. A row names the cell, the place on stage, the lights, and the band pose. The poses are already baked. There is no rig to evaluate at draw time.

A pose is a strip of eight cells on one sheet. The frame copies one cell with straight alpha. The mouth is seventeen live points drawn on top of the cell. It is not another SVG. The eyes and the core are in the sheet, and they are drawn again when the scene is dark.

Sheets that stay up for the whole film are rasterized once and pinned: the curtain, the floor, the light masks, the stage pictures, and the leaves. Light is an add, `pixel += mask * tint * amount`, not a new vector pass. Leaves are ordinary alpha blits. Rain and the sea are split into layers, so a scroll does not carry the window frame or the moon away with it.

## What stays in memory

All 600-odd sheets at once was about 2.5 GB, and it stayed resident for the whole song.

The player keeps the poses used in the next two seconds, which is 60 frames. Eight worker processes rasterize into one shared map of 192 MB. The parent is the only process that draws and watches Esc. A sheet that is not ready yet is skipped for that frame. The song does not wait. The workers are processes because the raster scratch is process-global. The shared map is created before they are forked.

On this machine a warm play sits near 200 MB. The opening holds only the pinned curtain and floor.

## Run the film

Start **First Night** from the Demos menu. It opens a 960×540 window, starts the player `note.x`, copies each finished frame, and plays the song once. Esc, or closing the window, stops the song and the workers.

## Try it yourself

This folder is read-only. Copy it to your home folder first, then change the copy.

| Folder | What is in it |
|---|---|
| `assets/` | The SVG sheets, 656 files. Edit these. |
| `assets_tvg/` | The same sheets, converted. The player reads these. |
| `tools/` | `to_tvg.mjs` converts the sheets. The others drew or repainted them. See below. |
| `data/` | The timeline, the strips and the character's geometry. |
| `player/` | Source of the player, in AILang. |
| `window/` | Source of the Kanso window that shows the frames and plays the song. |
| `reference/` | Pictures of the character, the lights and the stage to check a drawing against. |
| `preview/` | A sketch of the film for a web browser. |

The film does not need Node.js. It plays from plain data files: the converted sheets, the timeline and the song. Only the scripts in `tools/` need something extra, when you change a drawing: the `.mjs` files run in Node.js, and the `.py` files in Python with Pillow and NumPy. None of these are in this package.

`CHARACTER.md` has the skeleton and the colours. `ASSET_NOTES.md` covers the lights and the stage. `ASSET_PROMPTS.md` and `PROMPT.md` are the prompts the drawings and the film were made from.

`preview/index.html` is a browser sketch. It draws from JavaScript, not from these SVG sheets. The sheets are what First Night plays. A browser only loads it from a web server, not by opening the file.

Copyright © 2026 Sean Collins, 2 Paws Machine and Engineering. SCSL v1.0.
