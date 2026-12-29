# Prompt sheet: "First Night" on the arcade engine

You are building a hidden musical number for AOS. The desktop assistant, asked what it is like to be an AI, drops a curtain, triples in size, and performs a 6:35 song with a shadow band. The art, timing and choreography are finished and in this folder. **Your job is the player**: a small separate AILang program on the arcade engine that blits it in time with the song.

Read this file first, then `CHARACTER.md` and `TRIGGER_RULES.md`. Open `preview/index.html` through any local web server to see the target.

## Ground rules

1. **The song is the clock.** Every frame: `f = song_ms * 30 / 1000`, then draw row `f` of the timeline. Never count frames. Pause, seek and dropped frames then work by themselves.
2. Write AILang, in the style of the engine source beside you. Do not port to another language and do not add libraries.
3. Read the engine source before calling it. The calls named below come from an earlier fork; confirm each signature. If something here disagrees with the engine, the engine wins. Say what you changed.
4. Do not redraw, restyle or re-time the art. If a sheet looks wrong, compare it with `reference/` before changing anything.
5. Work in the order under "Build order". Stop and show a screenshot at each step.

## What is in the folder

| Path | What it is |
| --- | --- |
| `assets_tvg/*.tvg` | Every sheet as TinyVG 1, flat fills only |
| `assets/*.svg` | The same sheets as SVG. In the separate SVG zip, or run `node tools/build.mjs` |
| `data/timeline.i32` | 12,000 rows of 88 little-endian signed 32-bit integers. **This drives everything** |
| `data/timeline.csv` | The same table, readable |
| `data/strips.csv` | Crop of each character strip |
| `data/band.csv` | Crop of each band player |
| `data/lyrics_timed.json` | Word timing, for captions |
| `data/character_map.json` | Full 3D parts and joints |
| `preview/` | The working browser version, with `song.mp3` |
| `reference/preview/` | Target look at 28 moments (file name = seconds) |
| `reference/blit_only/` | The same show made only of blits. **Match these first** |
| `tools/ref_player.py` | The player that made those, about 100 lines. The best description of the algorithm |
| `tools/build.mjs`, `tools/to_tvg.mjs` | Rebuild the sheets and the tables |

## The sprite map

- 4,801 character cells in 601 strips, 8 cells per strip: `k0000-strip` to `k0600-strip`. Shared poses use the same cell, so 12,000 frames need only these.
- `strips.csv` row n: `strip,x,y,w,h,cells`, in rig units. All crops are multiples of 10, so they are whole pixels at any integer scale S (pixels per 10 units).
- Cell size in pixels: `cw = w / 10 * S`, `ch = h / 10 * S`. Rasterize the strip once at `cw * 8` by `ch`, then blit column `cell % 8`.
- Mouth and ground shadow are **not** in the cells. Draw both live.
- Sheets are transparent. Use premultiplied alpha, or outlines get a fringe.

**Placing a cell.** With his feet at stage pixel (FX, FY):

    dx = FX + (x - 160) * S / 10 + x_c * S / 1000
    dy = FY + (y - 327) * S / 10

**Cache.** All strips at S = 12 would take 2.5 GB, so do not preload.

- Keep a least-recently-used cache of **40 strips**. That plays the whole show with 777 strip loads, about 2 a second. It uses roughly 170 MB.
- Look 3 seconds ahead in the timeline and rasterize the next missing strip in idle time, one per frame at most. No 3-second window needs more than 96 MB.
- The engine must be able to **free** a sheet. Check this first. If sheets are never freed (`Sheet.n` had a limit of 2000), add an evict call or reuse surfaces.
- Measure one strip's rasterize time early. If it is over about 200 ms, rasterize to raw pixel files on first run and stream those.
- To shrink the map, run `node tools/build.mjs 3`, then `to_tvg.mjs`. A tolerance of 3 gives about 3,700 cells, with slightly steppier slow moves.

## TVG subset used

Header: bytes `72 56 01`, then `03` (scale 3 bits: coordinates are eighths; RGBA8888; 16-bit range), width u16, height u16, colour count varuint, then RGBA bytes. Three commands appear, then `00` ends the file:

| Byte | Command | Then |
| --- | --- | --- |
| `01` | fill polygon | count-1 varuint, colour varuint, points |
| `08` | fill and outline polygon | count-1 byte, fill varuint, line varuint, line width, points |
| `07` | stroke path | segments-1 varuint, colour varuint, line width, each segment's nodes-1 varuint, then per segment: start point, nodes. Node `00` = line to a point, node `06` = close |

Points are x then y, signed 16-bit. Joins and caps are round.

## Timeline columns

Row size 352 bytes. Row f starts at `f * 352`. Column c is at `+ c * 4`.

| Col | Name | Meaning |
| --- | --- | --- |
| 0 | `frame` | frame number, 30 per second |
| 1 | `cell` | character cell: strip = cell / 8, column = cell % 8 |
| 2 | `x_c` | where he stands, rig units x100 from stage centre |
| 3 | `zoom` | camera, x1000 (optional) |
| 4 | `spot` | white key light, x1000 |
| 5 | `wash` | how far the whole stage is lit, x1000 |
| 6 | `haze` | colour glow behind the band, x1000 |
| 7 | `beams` | overhead beams, x1000 |
| 8 | `band` | band visibility, x1000 |
| 9 | `stars` | x1000 |
| 10 | `rain` | x1000 |
| 11 | `leaves` | x1000 |
| 12 | `sea` | x1000 |
| 13 | `doors` | x1000 |
| 14 | `wide` | key light width, x1000 |
| 15 | `col_a` | colour A, 0xRRGGBB |
| 16 | `col_b` | colour B, 0xRRGGBB |
| 17 | `grow` | 0 = desktop size and place, 1000 = stage size |
| 18 | `drop` | curtain, 0 = up, 1000 = down (may dip just under on the bounce) |
| 19 | `dim` | desktop darkening, x1000 |
| 20 | `night` | stage darkness, x1000 |
| 21 | `lit` | alpha of the lit character blit, x1000 |
| 22 | `dark_eyes` | over 0: draw only eyes, core and mouth, at this alpha |
| 23 | `voice` | vocal loudness, x1000 |
| 24 | `bandcell` | cell for all four band sheets, 0 to 71 |
| 25 | `sh_cx` | ground shadow centre x, x10 (then cy, rx, ry) |
| 29 | `sh_o` | shadow alpha x1000; use 2.6 times this on stage |
| 30 | `m_on` | 1 = mouth visible |
| 31 | `m_a` | mouth matrix a (then b, c, d), x10000 |
| 35 | `m_e` | mouth matrix e (then f), x10 |
| 37 | `v0` | mouth trace, 17 values, tenths of a unit from y 160 |
| 54 | `el0x` | left eye, 6 points x,y, x10 |
| 66 | `er0x` | right eye, 6 points x,y, x10 |
| 78 | `co0x` | core, 5 points x,y, x10 |

## The stage

Design size **960 x 540** with **S = 12** (360 px tall, exactly three times the 120 px assistant). Scale the finished surface to the screen. For a sharp 1080p stage use S = 24 and double every number here; the cache then needs four times the memory.

| Thing | Value at 960 x 540 |
| --- | --- |
| Floor line (curtain hem) | y 400 |
| His feet | 480, 472 |
| `curtain` sheet | 960 x 400 at 0, 0 |
| `floor` sheet | 960 x 140 at 0, 400 |
| Riser | black box x 222 to 738, y 379 to 406 |
| Band scale | 0.8 px per unit, feet on y 406 (bass, guitar) or 379 (keys, drums) |
| Band x | bass 134, keys 298, drums 662, guitar 826 |
| Desktop start | the assistant's real position, S = 4 |

**Draw order**

1. Floor, then curtain.
2. Ground shadow ellipse.
3. Darkness: full-screen `rgb(3,4,8)` at `night`, with soft holes where the key light falls. One greyscale mask sprite, scaled, does this.
4. Haze: one soft glow sprite, additive, clipped above y 400. Tint A at x 16, 67 and 84 percent, B at 33 and 50 percent.
5. Curtain pictures: stars, rain window, sea, doors. Formulas are in `preview/stage.js`, function `backdrop`.
6. Riser and band, cell `bandcell`. Sheet edges are neutral `#9fb4c4`: tint left players with A, right players with B, and scale by `0.25 + 0.6 * haze`.
7. Six overhead beams, colours alternating A and B, additive, each with a floor pool. They sway over 16 beats.
8. White key beam and its floor pool.
9. **Him**, alpha `lit`.
10. **Mouth**: 17 points, `x = 145 + 1.875k`, `y = 160 + v / 10`. Put each through the matrix: `X = a*x + c*y + e`, `Y = b*x + d*y + f`, then place like a cell. Skip when `m_on` is 0.
11. Leaves, in front of him.
12. If `dark_eyes` is over 0: eyes, core and mouth alone, as flat `#63e3d5` polygons.

If the engine has no additive blit, use plain alpha at about 60 percent for steps 4, 7 and 8. Exact light shapes are in `ref_player.py`.

**Opening (0 to 10 s) and exit (393 to 400 s).** `dim` darkens the live desktop. `drop` slides the curtain: `y = (drop - 1000) * 412 / 1000`; fade the floor in as it passes 500. `grow` blends his scale from S 4 to 12 and his feet from the desktop spot to 480, 472. The spotlight snaps on at 13.02 s. In the exit the lights are out by 393.6, his eyes open once, he returns to desktop size in the dark, and the curtain lifts from 396.6.

The audio ends at 395.0. Run the last five seconds from a timer started at the song's end.

## Music

100 BPM. A beat every 600 ms, bars at 420 + 2400n ms. The band loops every 8 beats.

| Time | Part | On stage |
| --- | --- | --- |
| 0:00 | Blackout | Curtain, grows, sits, dozes off |
| 0:13 | Intro | One spotlight, sings with eyes shut |
| 0:39 | Verse 1 | Wakes, finds foot and hand, stands, two steps |
| 1:17 | First questions | Band is a faint shape |
| 1:34 | Chorus 1 | Lights reveal the band |
| 2:29 | Verse 2 | Rain, leaves, sea, doors |
| 3:07 | More questions | Cups a light and lets it go |
| 3:24 | Chorus 2 | Bigger, robot pops |
| 4:06 | Bridge | Alone, seated |
| 4:53 | Solo | Loudest part: jumps, glide, air guitar |
| 5:28 | Final chorus | Glides, spins, wave |
| 6:02 | Last light | Hand on core, sits, sleeps |

## The program

- Separate binary. The assistant only arms and starts it. See `TRIGGER_RULES.md`: the model judges the question, code enforces everything else.
- It owns the screen until it ends. Esc, or losing focus, stops the song at once and restores the desktop exactly.
- Give it a dull file name, but describe it honestly in the source header and the package list, for example "easter egg, plays a song, no network". It opens no network connection and writes only one flag: already offered.
- No flashing. Light pulses stay at one per 1.2 s or slower.

## Build order

1. Load one strip, blit cell 0 at 480, 472. Compare with the assistant standing.
2. Load the timeline. Print the checkpoint rows below.
3. Play the character over black against a silent clock, with the strip cache. Log misses.
4. Add the song. Read its real position. Check that the mouth opens on "There" at 19.1 s.
5. Floor, curtain, darkness, key light. Match `reference/blit_only/021.00.png`.
6. Band, haze, beams. Match `095.50.png` and `297.00.png`.
7. Opening and exit on the live desktop, Esc at any moment.
8. Curtain pictures and leaves.
9. Trigger, once-only flag, refusal cases.

## Checkpoints

| frame | cell | x_c | spot | wash | night | lit | band | bandcell | col_a | m_on | m_a | v8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 6546389 | 1 | 9995 | 0 |
| 630 | 189 | 0 | 1000 | 0 | 975 | 1000 | 0 | 0 | 6546389 | 1 | 9328 | -29 |
| 2168 | 793 | 0 | 1000 | 0 | 975 | 1000 | 0 | 0 | 6546389 | 1 | 10502 | -50 |
| 2865 | 1177 | 0 | 1000 | 500 | 658 | 1000 | 1000 | 58 | 4642504 | 1 | 10223 | -14 |
| 3945 | 1768 | 0 | 1000 | 500 | 658 | 1000 | 1000 | 22 | 4642504 | 1 | 10295 | -38 |
| 5530 | 2462 | 0 | 1000 | 60 | 937 | 1000 | 250 | 0 | 4642504 | 1 | 9901 | -28 |
| 6150 | 2728 | 0 | 1000 | 600 | 594 | 1000 | 1000 | 44 | 15772742 | 1 | 11165 | -3 |
| 7170 | 1354 | 0 | 1000 | 600 | 594 | 1000 | 1000 | 50 | 4642504 | 1 | 10969 | -14 |
| 8810 | 2724 | 0 | 1000 | 800 | 467 | 1000 | 1000 | 6 | 15772742 | 1 | 10927 | 0 |
| 9150 | 3864 | -4497 | 1000 | 800 | 467 | 1000 | 1000 | 32 | 4618495 | 1 | 9678 | 0 |
| 10050 | 4208 | 9434 | 1000 | 650 | 562 | 1000 | 1000 | 50 | 15772742 | 1 | 9665 | -20 |
| 11670 | 4749 | 0 | 1000 | 0 | 975 | 1000 | 0 | 0 | 9881855 | 1 | 9252 | -46 |
| 11847 | 4786 | 0 | 0 | 0 | 975 | 0 | 0 | 0 | 9881855 | 1 | 9142 | 0 |

## Done means

- Checkpoint rows match exactly.
- Picture stays within 50 ms of the song at 1:35, 4:53 and 6:27.
- 30 fps with no strip missing at draw time after the first 3 seconds.
- Esc works at 0:03, 2:00 and 6:34, and leaves nothing behind.
- Memory is steady over two full plays.

## Known limits

- The pack was tested with librsvg, TinyVG's own renderer and `ref_player.py`. It has not been run in AILang or on the arcade engine.
- `ref_player.py` skips the opening, exit, stars, rain, sea, doors, leaves and camera zoom. The preview has all of them.
- Cells leave out two small touches from the preview: the head nod on loud notes, and the reflection in the floor. For the reflection, blit the cell flipped below his feet at 11 percent.
