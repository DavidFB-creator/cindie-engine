# Clear line: the European comic

An album read on the carpet: everything is explained by one thin line, and there is a whole world to walk through. Curious, sunny, exact.

## Look at

- **Sable**, desert: orange sand, cream cliffs and turquoise sky make two thirds of the picture, each flat.
- **Sable**, lines: about 1 to 1.5 units, also inside the rocks, as layers of stone. They fade with distance, which adds depth and hides things that appear.
- **Tintin**: simple faces in places drawn with care.

## Rules that make it

1. One line of 1.5 units for all: people, houses and mountains. 2 at the most for who is played.
2. No hatching, and little contrast: that is how the style is described. The name was given in 1977.
3. One flat colour per surface. If there is shadow, one tone, with a hard edge.
4. Places have more detail than faces: a face is two dots, a nose and eyebrows.
5. Real things: this door, this van, this tap. Look at a photograph before drawing it.
6. People of 5 to 6 heads; round head, clear clothes of one colour each.
7. Detail in groups: full houses, empty sky. 50 % with nothing.
8. Every line closes.

## Colours

Light, a bit chalky colours, and white is used. The sky does not need to be blue. Example, from **bathing huts on a northern beach**:

| Role | Hex |
|---|---|
| Sand, streets | `#F1DEB4` |
| Sky, far | `#BFE3E0` |
| Player, red hut | `#C94A32` |
| Second hut, water | `#5D9BB8` |
| Plants, doors | `#47725A` |
| Line and letters | `#2A2A33` |

Sand and sky have the same lightness (1.0: 1): only the line separates them. That is the style, but never leave it to colour alone.

## Light and depth

Midday. Short shadows of one tone. Sable builds its scenes with flat colour first, then light, fog and lines, and its director calls fog key for middle and long distances. Here: far things lose line before colour.

## Letters and menus

Neat hand capitals: **Patrick Hand**, or **Mali** for a rounder one (OFL, checked). Panels are white boxes with a line of 1.5 and corners of 4; narration in pale yellow. The menu can be a page of 4-6 pictures of different sizes.

## How it moves

Calm and exact. Walks of 8 poses, at 12 per second. Gestures are small: an eyebrow, a hat that jumps, drops of sweat. Dust as three little closed clouds, 0.4 s. Camera at a steady speed. Never: squash, shake, glow.

## How to draw it

1. **Line and fill**: one function that takes points, and does `draw_polygon()` and then a closed `draw_stroke()` of 1.5.
2. **Line that fades**: `color_mix(line, colour of the thing, distance * .8f)`. At the end, no line.
3. **Group**: for an outline around several pieces, a layer with `EFFECT_OUTLINE`, `size = 1.5f`.
4. **Rock and sand**: 3-7 open strokes that follow the shape, with gaps; never in a regular grid.
5. **Shadow**: the same shape in colour `color_mix(base, sky, .3f)`, darker, without line.
6. **Camera zoom**: divide the line by the zoom, so that it is always 1.5.

## Goes well / badly with

Well: exploring, graphic adventures, mystery, building, calm tower defence. Badly: fast action, horror, tiny enemies on busy ground.

## What gives it away

- Generic houses → copy a real street, with its pipes and awnings.
- Lines of several widths after scaling → see 6.
- All equally detailed → empty the sky.
- Faces with too much → take away until two dots are left.

From: [Game Developer](https://gamedeveloper.com/gdc2022/how-shedworks-refined-the-art-of-sable-in-pursuit-of-readability); [Wikipedia](https://en.wikipedia.org/wiki/Ligne_claire); pictures of [Sable](https://store.steampowered.com/app/757310/). The numbers that do not say that they are measured are ours, to start from.
