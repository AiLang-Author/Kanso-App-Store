# Character map

See `reference/character_turnaround.png`. Full geometry (34 fixed parts, vertices, faces, colours, joints, rest pose) is in `data/character_map.json`.
You do not need the geometry to play the show; the sheets have it baked in. Use it to make new poses or check a drawing.

## Space

- Rig units: x right, y down, z toward the viewer. He is about 300 tall. Body centre line x = 160, floor y = 327.
- Left and right mean the viewer's left and right.
- Rotations are yaw (+ turns his face to screen right), pitch (+ nods down), roll (+ clockwise).
- Perspective: k = 720 / (720 - z), then x = 160 + (x - 160)k, y = 190 + (y - 190)k.

## Skeleton

| Bone | Pivot (x, y, z) | Parent | Carries |
| --- | --- | --- | --- |
| pelvis | 160, 250, 0 | root | skirt-left, skirt-right, belt |
| chest | 160, 240, -2 | pelvis | torso, chest-plate, core, backpack, neck |
| head | 160, 172, -6 | chest | skull, visor, jaw, mouth-plate, ears, horns, crest |
| katana | 222, 212, -48 | chest | scabbard, grip, guard (sways on a spring) |
| shoulder L / R | 98 / 222, 192, 0 | chest | pauldron, upperarm |
| elbow L / R | 90 / 230, 233, 0 | shoulder | forearm |
| wrist L / R | 86 / 234, 258, 0 | elbow | hand, fingers |
| hip L / R | 137 / 185, 254, 0 | pelvis | thigh |
| knee L / R | 135 / 187, 286, 0 | hip | shin |
| ankle L / R | 133 / 189, 316, 0 | knee | foot |

Hands and feet are placed by target point and the elbows and knees are solved. Hand targets move with the chest; foot targets are fixed to the stage.

## Colours

| Use | Hex |
| --- | --- |
| Outline, 3.5 units, round joins | `#111b25` |
| White shell | `#edf2ef` |
| Light shell | `#d7e1e4` `#c6d1d5` `#b9c7cd` |
| Mid shell | `#aebdc5` `#8b9da8` |
| Slate | `#687e8c` `#637987` `#566b78` |
| Dark joints | `#344452` `#293945` `#263744` |
| Visor | `#192936`, rim `#22343f` |
| Gold (horns, belt, guard) | `#e6ad47`, shaded `#c98f33` |
| Light (eyes, core, crest, mouth) | `#63e3d5` |

Sheets contain shaded variants of these: each face is lightened or darkened by its angle to a lamp at the upper left front.

## Face

- **Eyes**: two six-point shapes on the visor. Channels: open (0.05 shut, 1 normal, 1.25 wide), happy (arches), sad (droops), look x/y.
- **Mouth**: an oscilloscope line, 17 points across x 145 to 175 at y 160, 2 units thick, `#63e3d5`. It is the real vocal waveform. It is never baked into a cell.
- **Core**: chest pentagon. It may brighten with `voice`.

## Personality in motion

Curious, gentle, a little surprised by his own body. He settles after each move instead of stopping dead. Early gestures are small; he only dances big once the band appears.
