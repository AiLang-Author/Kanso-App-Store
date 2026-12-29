# Asset prompts

Paste one block at a time. The rules in each block are what the player and `tools/to_tvg.mjs` actually keep. A pretty SVG that breaks them will not show up on stage.

Two kinds of file:

- **Already on screen.** Replacing the SVG and running `node tools/to_tvg.mjs` changes the film. That is the lead strips `assets/k0000-strip.svg` … `assets/k0600-strip.svg`, and the band strips `assets/band-{bass,keys,drums,guitar}-{0..8}-strip.svg`.
- **Not on screen yet.** Stage pictures and light cones can be drawn now. The player does not load them. Landing the SVG does not turn the lights on.

Do not run `node tools/build.mjs`. It deletes `assets/` and writes the sheets again from the rig. Hand repairs die with it.

After a repair, run only:

```
node tools/to_tvg.mjs
```

The cabinet reads `assets_tvg/`, not the SVG. Restart the cabinet to pick up the new TVG. A running show keeps the old file until then.

## What the converter keeps

`tools/to_tvg.mjs` reads only self-closing `<path>` tags. Everything else is ignored, including groups, transforms, `<rect>`, `<circle>`, `<ellipse>`, gradients, filters, images, and `style=` blocks. A transform on a parent does not move the path.

Each path:

- `fill` is `#rrggbb` or `none`. Six digits. No `#rgb`, no `rgb()`, no opacity.
- `stroke` is `#rrggbb` when present. `stroke-width` is a plain number.
- `d` uses only absolute `M`, `L`, and a closing `Z`. No curves (`C`, `Q`, `A`), no relative commands (`m`, `l`).
- A filled path has one subpath. A hole or a second island is a second path. The converter throws on a compound fill.
- A filled path that also has a stroke keeps that stroke only when the polygon has 64 points or fewer. Longer fills lose the stroke. Put silhouettes on their own `fill="none"` path so they always survive.
- The colour table stores alpha 255 for every colour. A soft transparent glow becomes a solid chip. Build falloff as separate flat polygons in stepped greys, not as a gradient or a transparent blur.
- `width` and `height` are integers and match the `viewBox`. Coordinates stay inside the viewBox. Values are multiplied by 8 and stored as signed 16-bit, so keep them between -4000 and 4000.

Round joins are what the player draws. `stroke-linejoin="round"` is fine to write and is not read back.

## Band tint, read this before painting colour

The four band sheets are not coloured by their fill. On blit, the player throws away red and green and uses the **blue** byte as how much of the stage colour to apply. Left players (bass, keys) take `col_a`. Right players (drums, guitar) take `col_b`. Haze turns that edge up.

So:

- Body fill stays `#05060a` (blue 10). It stays nearly black on stage.
- Every line that should catch the light is `#9fb4c4` (blue 196), stroke width 2, on its own `fill="none"` path, and the matching fill underneath is `#05060a`.
- A red guitar, a gold horn, or a blue coat will not show as that colour. The hue is discarded. A brighter blue channel only means "more of tonight's stage colour."
- Unique hues are a later player change. Spend the drawing time on silhouette and on instruments that read as instruments.

The lead is a normal blit. His colours survive. The palette section below is for him, not for the band.

## Lead character: what is actually inconsistent

Measured on the current sheets (full file, eight cells):

| Strip | Paths | Distinct fill colours | 0.7 strokes | 3.5 outlines | Width-3 lines |
| --- | ---: | ---: | ---: | ---: | ---: |
| k0000 | 1435 | 507 | 1091 | 304 | 16 |
| k0173 | 1434 | 686 | 1092 | 304 | 16 |
| k0508 | 1615 | 602 | 1223 | 304 | 64 |

The outline count is stable: 38 strokes of width 3.5 per cell, colour `#111b25`. The flicker is the fills. The rig shades every face by its angle to a lamp, so one shell plate becomes a new hex in every cell. k0000 has 507 greys in eight poses. Neighbours of the real palette show up as `#eef3f0` beside `#edf2ef`, `#bbc9ce` beside `#b9c7cd`, `#536875` beside `#566b78`.

On top of each of those fills the builder adds a stroke of width 0.7 in the same drifted colour. That hairline is most of the paths. It was there to hide cracks between faces. It also crawls when the pose changes.

Eyes and the chest core are baked in the cell as flat `#63e3d5` with no stroke. When the lights go out, the player draws those same shapes again from the timeline, live. Repainting an eye in the SVG does not change the blackout eye.

The mouth is not in the cells. The ground shadow is not in the cells. Drawing either one will double it, because the player adds them after the blit.

### Registration, do not "tidy" this

`data/strips.csv` is `strip,x,y,w,h,cells`. The crop is in rig units. Body centre is x = 160. Floor is y = 327. The player places cell `j` of strip `n` with

```
dx = feet_x + (x - 160) * 12 / 10
dy = 472 + (y - 327) * 12 / 10
```

and cuts the cell at pixel column `j * w * 12 / 10`. Feet are **not** on the bottom of the cell. They sit at rig y = 327, which is svg y = `327 - y` inside the cell.

601 strips. Cell size is not shared: `w` runs 190–400, `h` runs 260–390, all multiples of 10. The biggest cell is strip 508, 400×350. Strip 600 has one real pose and seven empty cells; the file is still eight cells wide. 4,801 poses, 12,000 frames, shared cells. Fix a cell once and every frame that uses it changes.

A rig point `(rx, ry)` in cell `j` is the svg point `(rx - x + j * w, ry - y)`.

If a drawing moves inside the cell, or the viewBox changes, or `strips.csv` is edited to match a new bounding box, he jumps on the stage. Keep the file width, height, viewBox, and the csv row. Keep every path inside its cell. A limb that crosses into the next cell is clipped, or it paints on the neighbour.

### Palette to collapse to

Use these, from `CHARACTER.md`. Three steps per material is enough. One flat colour per part removes the form. A new hex per face is the bug.

| Material | Hex |
| --- | --- |
| Outline, width 3.5, round | `#111b25` |
| White shell | `#edf2ef` |
| Light shell | `#d7e1e4` `#c6d1d5` `#b9c7cd` |
| Mid shell | `#aebdc5` `#8b9da8` |
| Slate | `#687e8c` `#637987` `#566b78` |
| Joints, neck, torso, hands | `#344452` `#293945` `#263744` |
| Visor, visor rim | `#192936` `#22343f` |
| Gold horns, belt, guard | `#e6ad47` `#c98f33` |
| Eyes, core, crest light | `#63e3d5` |

He is about 300 rig units tall, centre line x = 160, feet on y = 327. Outline is 3.5 units. At the stage scale that is about 4 pixels. Panel lines (the width-3 strokes, and the pauldron and shin decals) stay thinner than the silhouette. Reference: `reference/character_turnaround.png`.

Parts that must stay recognisable: skull, visor, jaw, mouth plate (the dark plate only, no waveform), ears, two gold horns, crest, neck, torso, chest plate, pentagon core, backpack, skirt, belt, sheathed katana (scabbard, grip, guard), pauldrons, arms, hands, legs, feet. Left and right mean the viewer's left and right.

### Paste this to repair one cell

```
Repair one cell of an existing First Night lead sprite sheet. Do not redesign him.

File: assets/kNNNN-strip.svg. Eight cells in one row. Cell j is x = j*W .. (j+1)*W, y = 0 .. H, where W and H are the cell size already in the file (width/8 by height). Do not change width, height, or viewBox. Do not move the figure relative to the cell. Feet stay where they are. An empty cell stays empty.

Output one SVG. Paths only, each self-closing. fill="#rrggbb" or fill="none". stroke="#rrggbb" and stroke-width as a number. Path data is absolute M, L, Z only. One subpath per filled path. No groups that transform, no curves, no gradients, no filters, no opacity, no background rectangle.

Collapse fill colours onto this palette, keeping three shade steps per material so the form stays:
outline #111b25
white shell #edf2ef
light shell #d7e1e4 #c6d1d5 #b9c7cd
mid shell #aebdc5 #8b9da8
slate #687e8c #637987 #566b78
joints #344452 #293945 #263744
visor #192936 rim #22343f
gold #e6ad47 #c98f33
eyes, core, crest light #63e3d5

Delete the extra story. Keep the silhouette strokes at stroke="#111b25" stroke-width="3.5" as their own fill="none" paths. Keep the few width-3 detail lines. The width-0.7 stroke on each fill may stay only if it is the same hex as that fill, to close cracks. Do not invent a new hex for it.

Do not draw a mouth line. Do not draw a ground ellipse. Do not reshape the two visor eyes or the chest pentagon; they are #63e3d5 and the blackout redraws them from another file. Transparent background.
```

Work one strip, convert, look at it in the cabinet, then the next. A batch of 601 regenerated sheets will not share a skeleton and will pop on every pose change.

## Band players

Four players, one shared clock. 72 poses, 15 per second, 4.8 seconds, eight beats at 100 BPM. Pose `i` is beat `i / 9`. Poses 0, 9, 18, 27, 36, 45, 54, 63 are the hits. All four use the same pose index (`bandcell`). A new cycle that is not these 72 frames will miss the beat. Repaint the cells in place.

They stand in figure space with feet at (0, 0) and y growing downward. The SVG is that space, 1 unit = 1 px, eight cells in a row. The player then scales by 0.8. Feet sit 10 px above the bottom of the cell because the crop pads that far.

| Player | File | Cell | Strip | Foot in each cell | Stage foot |
| --- | --- | --- | --- | --- | --- |
| bass | `band-bass-0` … `band-bass-8` | 190 × 270 | 1520 × 270 | (130, 260) | (134, 406) |
| keys | `band-keys-0` … `band-keys-8` | 180 × 260 | 1440 × 260 | (90, 250) | (298, 379) |
| drums | `band-drums-0` … `band-drums-8` | 270 × 250 | 2160 × 250 | (130, 240) | (662, 379) |
| guitar | `band-guitar-0` … `band-guitar-8` | 180 × 280 | 1440 × 280 | (70, 270) | (826, 406) |

Strip `k` holds poses `8k` … `8k+7`. Cell `j` is x = `j * cell_w`. Do not change those sizes. `data/band.csv` and the player both hardcode them. A taller viewBox is cropped. A shorter one leaves a gap under the feet.

Draw order inside a cell, back to front: instrument body, legs, torso, head, arms, instrument neck and strings on top of the hands. Each filled polygon is `#05060a`. Each edge is a second path, `fill="none" stroke="#9fb4c4" stroke-width="2"`. Eyes, if any, are a fill of `#9fb4c4` with no stroke, and only on a few poses. The current sheets have no eyes (the builder turned them off). A glimpse on an off-beat is enough. Eyes on all 72 poses makes them stare.

Shared motion, already in the cells: on a hit the body bobs up about 5 units and settles. Between hits it leans about 5 units, side to side, one lean per beat. Keep that. Do not add a walk cycle. Bass and guitar stand on the floor. Keys and drums stand on the riser, so their stage foot is higher. Drums is seated (hips about 16 units lower) and has no walking legs.

Heads, keep them distinct:

- Bass: tall, asymmetric, a point on the upper left, chin to the right.
- Guitar: crest on the upper left, rounder right side.
- Keys: a flat-topped rectangle.
- Drums: wide and low, with a small chin.

### Paste this for the bass

```
Draw the bass player for First Night as eight SVG strip files, band-bass-0-strip.svg through band-bass-8-strip.svg. Each file is width 1520, height 270, viewBox 0 0 1520 270. Eight cells of 190 by 270. Cell j starts at x = j*190. The foot point of every cell is (130 + j*190, 260). Do not move it. Pose 8*k+j in file k continues the pose from the previous file. 72 poses, 15 per second, hits on poses 0,9,18,27,36,45,54,63: a 5 unit bob that settles, and a slow 5 unit lean.

He is a cousin of a small robot: black body, one light edge, not the white-and-gold lead. Taller than the guitar player. Long bass neck, about 118 units, angled up to his left (viewer left). Headstock with four tuner dots. Body with an upper bout and a deeper lower bout, a pickguard wedge, a bridge. Four string lines as thin fill="none" strokes over the neck. Left hand on the neck, right hand near the bridge, plucking on the hits.

Every filled polygon: fill="#05060a", one subpath, absolute M L Z only. Every edge: a copy of that polygon with fill="none" stroke="#9fb4c4" stroke-width="2" stroke-linejoin="round". No other colours. No curves, no gradients, no opacity, no background, no transforms. Stay inside the cell. Transparent ground.
```

### Paste this for the guitar

```
Draw the guitar player for First Night as band-guitar-0-strip.svg through band-guitar-8-strip.svg. Each file is width 1440, height 280, viewBox 0 0 1440 280. Eight cells of 180 by 280. Cell j starts at x = j*180. Foot point (70 + j*180, 270) in every cell. 72 poses, hits on 0,9,18,27,36,45,54,63, bob of 5 and lean of 5.

Black body, light edge. Rounder head than the bass, crest on the upper left. Guitar neck about 98 units, angled up to his right (viewer right). Headstock with six tuner dots. A real guitar body: waist, upper and lower bout, a round sound hole or two pickup bars, a bridge. Six string strokes. Strumming hand crosses the strings through each beat. Fretting hand stays on the neck and shifts a little every two beats.

Fills only #05060a. Edges only fill="none" stroke="#9fb4c4" stroke-width="2". Paths are absolute M, L, Z, one subpath each, self-closing path tags. No curves, gradients, opacity, background, or transforms. Stay inside the cell.
```

### Paste this for the keys

```
Draw the keys player for First Night as band-keys-0-strip.svg through band-keys-8-strip.svg. Each file is width 1440, height 260, viewBox 0 0 1440 260. Eight cells of 180 by 260. Cell j starts at x = j*180. Foot point (90 + j*180, 250). 72 poses, same hits, bob and lean as the others.

Black body, light edge. Head is a flat-topped rectangle, the plain cousin. He stands behind a keyboard, not a floating bar. The keyboard is a long thin slab about 160 wide and 14 tall, with a row of black keys as small trapezoids sitting on white keys. Two thin legs down to the floor of the cell. Both hands rest on the keys and alternate: left hand presses on the beat, right hand on the off-beat, a few units of travel, not a wave.

Fills only #05060a. Edges only fill="none" stroke="#9fb4c4" stroke-width="2". Absolute M, L, Z. One subpath per fill. No curves, gradients, opacity, background, or transforms. Stay inside the cell. The keyboard must not cross into the next cell.
```

### Paste this for the drums

```
Draw the drums player for First Night as band-drums-0-strip.svg through band-drums-8-strip.svg. Each file is width 2160, height 250, viewBox 0 0 2160 250. Eight cells of 270 by 250. Cell j starts at x = j*270. Foot point (130 + j*270, 240). He is seated, hips lower than the others, no walking legs. 72 poses, same hits.

Black body, light edge. Head is wide and low with a small chin. A kit that reads as drums, built from polygons (approximate every circle with a 12-point loop of L commands):
- a kick drum in front, large ellipse face plus a short body
- a snare between the knees
- two rack toms
- a hi-hat on the viewer's left, two thin ellipses
- a crash cymbal on the viewer's right, one thin ellipse, tilted
- two sticks in the hands
Hands trade. Viewer's left stick hits on the beat, right stick on the off-beat. Sticks travel about 40 units. Cymbals tilt a few degrees on the hit and settle. Feet stay planted.

Fills only #05060a. Edges only fill="none" stroke="#9fb4c4" stroke-width="2". Absolute M, L, Z. One subpath per fill. No curves, gradients, opacity, background, or transforms. The kit stays inside the 270-wide cell.
```

## Stages

The stage is 960×540. The curtain hangs from y = 0 to y = 400. The floor is y = 400 to y = 540. His feet are (480, 472). The riser is a black box from x = 222 to 738, y = 379 to 406, already drawn by the player. Do not redraw the riser into a backdrop.

Author stage sheets at **1920×800**, the same space as `assets/curtain.svg`, which the player scales to 960×400. Double the 960×400 numbers below. Transparent ground. These pictures are light thrown on the curtain, so they are bright shapes on nothing, not a new opaque room. They are clipped at the curtain hem. Do not paint the floor in them.

The curtain itself is vertical drape bands, dark, already shipped:

`#0c0d12` ground, then `#07080c #12131a #20222b #2d2f39 #1d1e26 #101117 #07080c`.

The floor is perspective boards, already shipped, 1920×280, shown at 960×140:

boards `#8a5630 #7c4b29 #935d35 #74452a #865231 #9a6339`, seams `#45281a`, base `#7a4a28`. Leave both files alone unless a drape or a board is actually wrong.

The player does not load the four files below yet.

### Stars

A still field. Drift is a later scroll, so paint the field, do not animate it in the file.

At 960×400: about 170 dots in the top 94 percent. Radius about 1 to 3. Colour `#e1eeff`. Every 17th dot also has a thin cross, about 12 long, in a pale grey `#c8d0dc` (the live show tints some crosses with the stage colour; a pale cross is the mask). No constellations, no moon in this sheet.

```
Draw assets/stage-stars.svg. width 1920, height 800, viewBox 0 0 1920 800. Transparent. About 170 small polygons (a dot is a 6-point ring), placed in the top 750 px, uneven, denser toward the middle, not on a grid. Fill #e1eeff. Every 17th dot also gets a horizontal and a vertical bar about 24 px long and 2 px thick, fill #c8d0dc. Absolute M, L, Z only. No glow filter, no gradient, no background rectangle.
```

### Rain window

Four panes thrown on the curtain. At 960×400 the window is about x = 125, y = 40, each pane about 130×119, two by two, each pane a slight parallelogram leaning 14 px. Rain is short streaks with a round drop at the lower end, colour `#d7ebff` and `#ebf5ff`. Streaks are separate paths. The builder cannot store a real circle.

```
Draw assets/stage-rain.svg at 1920 by 800, transparent. Four window panes in a 2 by 2 block on the left half of the curtain. At this double size the block starts near (250, 80), each pane about 260 by 238, a parallelogram with the top edge shifted 28 px. Pane fill is a flat #9fb4c4 at full opacity is too strong; use fill #1a2430 so the curtain still reads through a later tint. Inside each pane, about 15 rain streaks: a thin fill="none" stroke #d7ebff stroke-width="3", and a 6-point drop at the bottom in #ebf5ff. Absolute M, L, Z. No blur, no gradient.
```

The live rain runs downward. A still sheet is the pose at one moment. That is the right asset. Motion is a later scroll of this sheet.

### Doors of light

Five doors along the curtain, opening left to right over the song. Paint them open. The player can scale the width later. At 960×400 each door is about 108 wide and 208 to 228 tall, centred at x = 96, 288, 480, 672, 864, standing on y = 400. Warm light, not white: `#ffe6c8` at the top, `#ffd696` at the hem. A trapezoid of spill on the floor of the curtain, wider than the door.

```
Draw assets/stage-doors.svg at 1920 by 800, transparent. Five doors standing on the bottom edge. Centres at x = 192, 576, 960, 1344, 1728. Each door is a rectangle about 216 wide. Heights alternate 416 and 456. Fill the upper part #ffe6c8 and the lower part #ffd696 as two polygons, not a gradient. From each door, a trapezoid of #ffd696 spreading to about twice the width at the bottom edge. Absolute M, L, Z. No gradient, no blur, no background.
```

### Sea

Seven horizontal wave lines in the lower half of the curtain, plus one moon. At 960×400 the waves sit from about y = 232 down to y = 400, amplitude growing from 5 to about 22. Alternate two pale greys for the two stage colours. The moon is a disc near x = 710, y = 160, radius about 30, fill `#ffe2aa`.

```
Draw assets/stage-sea.svg at 1920 by 800, transparent. Seven wavy horizontal strokes in the lower half, y from about 464 to 800, amplitude from 10 to 44, each wave a polyline of L steps every 20 px, no curves. Odd waves stroke #c9b89a, even waves stroke #9fb4c4, stroke-width from 3 to 6, fill="none". One moon: a 24-point ring centred near (1420, 320), radius 60, fill #ffe2aa. No gradient, no background.
```

### Leaves, if you want them in the same pass

They fall in front of him, so they are not a stage sheet. One leaf in a small file is enough. The player would stamp it. Colours cycle `#e07a2e #c9482b #e6ad47 #a8512a`. A six-point leaf, longer than wide, with a centre vein stroke `#111b25` width 1. File `assets/stage-leaf.svg`, about 64×64, leaf pointing up, transparent ground. Same path rules.

## Light cones

These are masks. Paint them white and grey. The player will tint the overhead cones with `col_a` and `col_b`, and the key light with warm white `rgb(255, 232, 195)`. A cone baked in purple will not follow the song.

The converter stores every colour as opaque. A white polygon blitted normally is a solid wedge, not light. Build falloff as nested flat polygons, white in the core and darker grey outward. The light code will read the brightness. Until that code exists, these files sit in `assets/` and the show does not change.

Numbers are the 960×540 stage, from `preview/stage.js` and `tools/ref_player.py`.

Six overhead cones. Author **one** straight cone. The player shears it. Do not draw the sway into the file.

- Pivot at the top centre.
- Top half-width 7, bottom half-width 59, height about 515 (from y = -10 to a floor point around y = 435 or 505).
- They hang from a truss. Even cones land higher on the floor (about y = 435). Odd cones land lower (about y = 505). One sprite stretched to those two heights is enough.
- Sway is `sin(beat * pi / 8 + i * 1.1) * 125` pixels at the floor, over 16 beats. Not in the SVG.
- Each cone has a floor pool: an ellipse about 136 wide and 32 tall, centred on the landing point.

The key light is a second cone, warm, from above him onto his feet.

- Top at (480, -54), half-width 16.
- Bottom at his feet, y = 476, half-width about 285 when `wide` is 0, wider when `wide` rises. Author the wide = 0 shape. The player scales the bottom.
- Two pools: a flat ellipse on the floor under his feet, and a taller soft pool up his body. One pool sprite, scaled twice, matches the reference.

Truss, optional, one file: a bar 960×12 (or 1920×24) across the top, fill `#0a0b10`, a zigzag of `#2b2e39` width 1.5, and six lamp heads. Lamp lenses stay white so they can be tinted. This one is scenery, not a mask.

### Paste this for the overhead cone

```
Draw assets/light-beam.svg. A straight light-cone mask, width 128, height 520, viewBox 0 0 128 520. Transparent background. Four nested trapezoids, each a single path of absolute M L Z, no stroke:
outer, fill #404040, from (57,0)-(71,0) at the top to (5,519)-(123,519) at the bottom
next, fill #808080, inset about 20% of the width
next, fill #c0c0c0, inset about 45%
core, fill #ffffff, a thin trapezoid about 14 wide at the bottom and 4 wide at the top
No gradient, no blur, no opacity. The top edge is the pivot. The cone points straight down.
```

### Paste this for a floor pool

```
Draw assets/light-pool.svg. An ellipse mask, width 256, height 64, viewBox 0 0 256 64, centred. Three rings approximated with 16-point polygons of absolute M L Z, no curves and no strokes:
outer fill #404040, inner fill #808080, core fill #ffffff. Transparent corners. No blur, no gradient, no opacity.
```

### Paste this for the key light

```
Draw assets/light-key.svg. A key-light cone mask, width 600, height 540, viewBox 0 0 600 540. Transparent. The top edge is centred, 32 px wide, at y = 0. The bottom edge is centred, 570 px wide, at y = 530. Four nested trapezoids, same grey steps as a stage cone: #404040, #808080, #c0c0c0, #ffffff core. Absolute M, L, Z. No gradient, no blur, no opacity, no warm colour. Warm white is applied by the player.
```

### Paste this for the truss

```
Draw assets/stage-truss.svg. width 1920, height 24, viewBox 0 0 1920 24. A bar fill #0a0b10 across the top 24 px. A zigzag stroke #2b2e39 stroke-width="3" along the lower edge, one V every 48 px, fill="none". Six lamp housings centred at x = 160, 480, 800, 1120, 1440, 1760: a small rect fill #14161d, and a lens ellipse (12-point ring) fill #ffffff. Absolute M, L, Z. No gradients.
```

## After the files exist

1. Lead and band: drop the SVG on top of the old file, same name. Run `node tools/to_tvg.mjs`. Restart the cabinet. Look at a pose change and at a band entrance (about 1:17 and 1:34).
2. If he jumps, the drawing moved inside the cell or the viewBox changed. Put it back. Do not edit `strips.csv` to chase it.
3. If a band instrument shows up as a random stage colour, its fill was not `#05060a` or its edge was not `#9fb4c4`.
4. Stage files and light files can be converted in the same pass. They will not appear in the show. Wiring them is a separate change: haze, beams, the key cone, then the curtain pictures.
