# New art: what changed and how to wire it

Goes with `ASSET_PROMPTS.md`. Everything here follows its format rules. `tools/ref_player.py` draws all of it, so copy its numbers.

## Install

1. Back up `assets/` and `assets_tvg/`. If you repaired any `k*-strip.svg` by hand, keep that file: this set replaces it.
2. Copy both folders over the old ones. Same names, sizes, crops and foot points. `strips.csv`, `band.csv` and the timeline do not change.
3. Restart the cabinet. The lead and the band change at once. Stage and light sheets wait for step "Wiring".

Still do not run `build.mjs`. These tools are safe and only write their own files: `draw_band.mjs`, `draw_stage.mjs`, `to_tvg.mjs`. `repaint_lead.mjs` has already been run on this set; it is for original, unpainted sheets and skips any strip it does not recognise.

## Lead

- 3,612 colours became 18, all from the palette. Three steps per material.
- Touching faces of one colour are one polygon: 949,567 paths became 705,439, so strips rasterize faster and seams have nothing to crawl on.
- Outlines, eyes, core and position are untouched.

## Band

Same 72 poses, same hits (0, 9, 18 ... 63), same cells. The player uses the blue byte, so there are now four amounts of light instead of two:

| Hex | Blue | Use |
| --- | ---: | --- |
| `#05060a` | 10 | body |
| `#10151e` | 30 | planes that just catch the light |
| `#4a5d6c` | 108 | seams, frets, inner detail |
| `#9fb4c4` | 196 | lit edge |

Eyes light for four poses each: bass 22-25, keys 31-34, guitar 49-52, drums 67-70. The kick drum carries the lead's scope line.

## Wiring the lights

Light sheets are grey masks. For each pixel: `screen += mask * tint * amount`, clamped at 255. If the blit has no additive mode, add that first; everything below depends on it.

Stage 960 x 540. A and B are `col_a` and `col_b`. `beat = (ms - 420) / 600`. `p2 = beat / 2 mod 1`.

| Light | Sheet, drawn size | Where | Tint | Amount |
| --- | --- | --- | --- | --- |
| Haze x5 | `light-glow` 720 x 720 | centre y 400, x 154, 317, 480, 643, 806, clipped above y 400 | A B B A A | haze x (0.30 + 0.08 x e^(-3.2 p2)) |
| Beams x6 | `light-beam` 128 wide | top (80 + 160i, 2), foot (x1, 435 or 505) | A B A B A B | al x 1.5 |
| Beam pools x6 | `light-pool` 150 x 36 | (x1, 435 or 505) | same as beam | al x 1.6 |
| Key cone | `light-key` | top (480, -54), foot (his x, 484) | 255 232 195 | 0.16 x spot x (1 - 0.55 wash) |
| Key pool | `light-pool` | his feet | same | 0.20 x spot |
| Body pool | `light-pool` | 180 px above his feet | same | 0.05 x spot |

`al = beams x (0.15 + 0.06 x e^(-4 p2))`. `x1 = 960 x (0.75u + 0.125) + 125 x sin(beat x pi / 8 + 1.1i)`, with `u = (i + 0.5) / 6`. Beam feet are y 435 for even i, 505 for odd i.

**Leaning a cone:** no rotation needed. Blit it one row at a time and slide each row sideways: `shift = (x1 - x0) x row / height`.

**Order:** darkness, haze, curtain pictures, riser and band, beams, key, lead, mouth, leaves, truss.

## Wiring the curtain pictures

All drawn at 960 x 400 from y 0, additive, clipped at the hem, multiplied by their timeline column.

| Column | Sheet | Motion | Extra amount |
| --- | --- | --- | --- |
| `stars` | `stage-stars` | slide right 2 px/s, wrap at 960 | 0.85 |
| `rain` | `stage-rain-panes`, then `stage-rain-drops` | drops tile is 130 x 240 and wraps; scroll down 75 px/s inside each pane | 1.5, then 0.75 |
| `sea` | `stage-sea-moon`, then `stage-sea-waves` | waves slide 14 px/s and wrap at 960; moon stays | 0.85, then 0.7 |
| `doors` | `stage-doors` | five 192 px columns; door i opens by `clamp(doors x 2.2 - 0.28i)`, growing from its centre | 0.8 |
| `leaves` | `stage-leaf`, `-1`, `-2`, `-3` | 46 normal blits in front of him | 0.95 |

Rain clip boxes, 130 x 104: (125, 54), (266, 54), (125, 185), (266, 185).

`stage-truss` is a normal blit at 960 x 12. Colour its six lenses with the beam colours.

## Where I left your sheet, and why

- **Light masks have 12 steps, not 4** (the glow has 24). Four steps showed as visible rings.
- **Rain and sea come split as well as whole.** Scrolling the whole rain sheet would slide the window away with it, and scrolling the sea would carry off the moon. `stage-rain` and `stage-sea` are still there for a still picture.
- **Door spill is dark brown, not `#ffd696`.** At full brightness it swallowed the doors.
- **`light-glow` is new.** The haze had no mask in your list.
- **The band prompts say eight files.** It is nine per player, 0 to 8.

## Checked

- All 656 sheets pass the converter rules: paths only, `M L Z`, six-digit colours, one subpath per fill.
- Every band, stage and light sheet, and 25 random lead strips, match between SVG and TVG in TinyVG's own renderer.
- Not checked: your cabinet. None of this has been drawn by the arcade engine yet.
