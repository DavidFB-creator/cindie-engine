# Ink, brush and irregular line

You can see the hand that drew it. It feels alive, intimate, and sometimes solemn.

## Look at

- **Chicory**: a very thick line, about 3 to 7 units, and grounds filled with diagonal hatching. The world is black and white so that the player gives it colour; the team leaned on silhouettes to keep it clear.
- **Hollow Knight**: simple white faces on dark, nearly one-colour places. Light is made with soft see-through shapes, not with a complex system.
- **Okami HD**: rocks with broken black strokes, thick on the shadow side.
- **Pentiment**: line of 2 to 3 units, thinner inside than outside.

## Rules that make it

1. Choose **one tool**: brush (from 1 to 9 units in the same stroke), marker (4-6, nearly even) or nib (1-3).
2. Thick at the bottom and on the shadow side; thin where the light comes in.
3. Lines do not close. Leave gaps of 4-10 units where the light hits.
4. One colour of ink, never pure black, and never a second one.
5. The colour does not follow the line: it is moved 2-4 units, or missing in part.
6. Texture only in shadow: hatching, dry brush, dots. Never everywhere.
7. Large areas of bare paper: 40 % or more.

## Colours

Paper, ink, one grey wash, and one or two strong colours used as stains. Example, from **a plate of black rice with lemon and red pepper**:

| Role | Hex |
|---|---|
| Paper | `#F3ECDD` |
| Ink, line and letters | `#1D1B1E` |
| Wash, shadow | `#B9B2A6` |
| Danger | `#C8382C` |
| What is collected (always with line) | `#E6C229` |
| Plants, paths | `#5F7A3A` |

Ink on paper: 14.5: 1. Lemon alone is only 1.5: it needs its line.

## Light and depth

Near is thick and dark; far is thin and watered. Three steps: ink at 100, 55 and 25 %. Light is paper left alone.

## Letters and menus

Written by hand, but easy to read: **Caveat Brush** for titles, **Patrick Hand** for text (OFL, checked). Frames are one stroke that does not quite meet itself. The chosen option has a brush stain behind, drawn in 0.15 s from left to right.

## How it moves

The line breathes: 3 versions of each drawing, changed 6-8 times per second, moving each point 0.5-1.2 units. Only what is alive does it; the ground is still. With less motion, none does. Attacks: one huge stroke that appears complete in 0.05 s and dries in 0.3. Never: smooth vector curves that slide.

## How to draw it

1. **Brush**: points from `curve_cubic()`, and between each two a four-cornered polygon; half width = `w * sinf(pi * t)`, plus noise of 10 %. Round ends with circles.
2. **Dry end**: in the last 30 %, split it into 4-6 thin strokes of 1 unit with gaps.
3. **Breathing**: noise with the seed `(int)(time * 7) % 3`.
4. **Wash**: a layer with two or three big soft ellipses, put with `multiply = true`, `opacity = .35f`.
5. **Hatching**: lines of 1.5 units every 6, at 45°, inside the shape with an effect of your own, or cut by hand for rectangles.
6. **Drawing itself**: draw only the first `n` points of each stroke; 0.4 s.

## Goes well / badly with

Well: adventures, platforms, painting, myths, sad jokes. Badly: many small units; clean interfaces full of numbers.

## What gives it away

- The same thickness everywhere with a "hand" font → vary the width first.
- Everything trembles → only the living.
- Random noise at each picture → three fixed versions.
- Black blots as decoration → each one must be something's shadow.

From: [Game Developer](https://gamedeveloper.com/game-platforms/bringing-out-players-creativity-in-the-wondrous-i-chicory-a-colorful-tale-i-); [Unity](https://unity.com/madewith/hollow-knight); [PC Gamer](https://www.pcgamer.com/uk/hollow-knights-charming-art-sets-the-bar-for-hand-drawn-games); pictures of [Chicory](https://store.steampowered.com/app/1123450/), [Hollow Knight](https://store.steampowered.com/app/367520/), [Okami HD](https://store.steampowered.com/app/587620/), [Pentiment](https://store.steampowered.com/app/1205520/). The numbers that do not say that they are measured are ours, to start from.
