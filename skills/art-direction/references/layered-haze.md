# Soft flat landscapes with layers of haze

Hills cut out of air, each one closer to the colour of the sky. It makes people breathe slower and want to go there.

## Look at

- **The Alto Collection**, day: nearly everything is one green family; only the small flags and the lights leave it.
- **The Alto Collection**, dunes: a pale sun disc, four or five bands of brown, and palms nearly black in front.
- **Firewatch**, burnt forest: yellow in the middle, purple at the bottom, trunks as plain silhouettes.
- **Firewatch**, Olly Moss's poster: it was the key art that carried the mood of the game from the start.

## Rules that make it

1. Five to seven layers. Each is **one** colour, with no lines and no texture.
2. The far layer is nearly the sky; the front one is the darkest. Equal steps between them.
3. One family of hue for each hour of the day, plus one small foreign colour.
4. The sky takes 40-60 % of the height. In Firewatch it decides most of the colour, and sometimes fills half the screen.
5. Far edges are simple and long: one bump every 200-400 units. Near ones have detail every 20-60.
6. The player is small, 30-50 units high, and always stands against a light layer.
7. One light source, visible, 60-120 units wide, off centre.
8. Its artist explains that taking things away invites the player to fill the gaps.

## Colours

Pick the sky and the front colour. The rest are `color_mix()` between them, turned a bit towards the sun in the middle steps. Example, from **a ripe peach cut in half**:

| Role | Hex |
|---|---|
| Sky | `#F6D9B0` |
| Far | `#E9B892` |
| Middle | `#CF8A6C` |
| Near | `#9A4F4B` |
| Front and player | `#4A2531` |
| Sun and what is collected | `#FFF6E3` |

Front on sky gives 9.7: 1.

## Light and depth

Depth is only haze. Inside each layer, the bottom is lighter than the top, as if fog slept in the valley. Firewatch plans a colour script: mood by mood, in step with the story.

## Letters and menus

Thin to medium geometric letters with air between them: **Josefin Sans** or **Jost** (OFL, checked). No boxes: text straight on the sky, 28 units or more, spacing of 2-4.

## How it moves

Camera slow and without jolts. Layers move at .05, .12, .25, .5 and 1 times the camera. Hour of the day: 60-120 s from one to the next. Scarf and grass sway every 2-3 s. Never: shake, hard flashes, poses that jump.

## How to draw it

1. **Hills**: one height function (two sines and a seed), drawn in columns 8-16 units wide as four-cornered polygons, because `draw_polygon()` takes no dents.
2. **Haze in a layer**: over each band, a tall strip of the next colour behind it, from opacity 0 to .5, in 12 steps or in a small effect of your own.
3. **Sun**: a disc, and three bigger ones added with `light = true` at .10, .06 and .03; then `bloom = .25f`.
4. **Hours**: palettes of six colours, mixed with one number. Nothing else knows the hour.
5. **Banding**: `grain = .04f` hides the steps of soft skies.

## Goes well / badly with

Well: endless runners, walking, gliding, sad or quiet stories. Badly: tower defence and anything seen from above; many enemies; games that need to read ten things at once.

## What gives it away

- All hills with the same sine → change the wave of each layer, and add one odd thing: a mill, a broken bridge.
- Purple to orange by habit → take it from the object of the palette.
- Middle layers of equal value → look at it in grey: each step must be seen.

From: [Thumbsticks](https://www.thumbsticks.com/gdc-2015-the-art-of-firewatch); [CGMagazine](https://www.cgmagonline.com/interviews/interview-with-the-team-behind-altos-odyssey); pictures of [The Alto Collection](https://store.steampowered.com/app/2837600/), [Firewatch](https://store.steampowered.com/app/383870/). The numbers that do not say that they are measured are ours, to start from.
