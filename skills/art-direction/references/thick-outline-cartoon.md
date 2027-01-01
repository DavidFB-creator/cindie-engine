# Cartoon with a thick outline

Saturday morning: everybody is round, cross and funny, and is recognised at the size of a thumbnail.

## Look at

- **Kingdom Rush**: outlines near 2 units, on characters about as tall as a thumb; greyed grounds so that units and magic stand out.
- **Castle Crashers**: lines of 2 to 3.5 units, a head nearly as big as the body, a helmet with a cross for a face. Each player is one colour.
- **Bloons TD 6**, first meadow: bright flat grass, grey path with big stones, and enemies that are plain coloured balls.
- **Bloons TD 6**, late game: what happens when effects cover everything.

## Rules that make it

1. Outer line of 3-4 units for what is played, 2 inside, and **none or 1.5 in the same hue** on the ground.
2. The line is a very dark brown, green or purple, not black.
3. Head from 40 to 50 % of the height; hands and feet big; no neck.
4. One exaggerated thing in each character: a chin, a hat, a belly.
5. Two tones: base and shadow, with a hard edge; one highlight of white on round or metal things.
6. Round corners of 6-12 units; straight things bulge 2-4 %.
7. Ground with less colour and less contrast than units. The path is the lightest big shape.
8. Team or kind is told by silhouette first, and colour after.

## Colours

Full colours for units; the same ones with a third less colour for the ground. Example, from **a fruit stall in August: watermelon, aubergine and corn**:

| Role | Hex |
|---|---|
| Path | `#F0D9A0` |
| Grass | `#A9C45A` |
| Friends, rind green | `#2F6B3C` |
| Enemies, aubergine | `#5B2E5E` |
| Alarm, flesh | `#E0394F` |
| Line | `#2B1A22` |
| Lights, eyes | `#FFF3D9` |

Line on grass 8.4: 1; red on grass only 2.2, so the line does the work.

## Light and depth

Light from above and the left. A flat oval shadow under each one, 80 % of its width. Nearer means lower on the screen and drawn later.

## Letters and menus

Fat and round: **Lilita One** or **Titan One** (OFL, checked), in cream, with a dark line of 3. Buttons have a thick lower lip of 5-6 units that disappears when pressed. Wood, rope and stone are fine if drawn with the same line.

## How it moves

Anticipation 0.08-0.12 s, blow in 1-2 poses, recovery 0.2. Squash 15-25 %. Walks of 6-8 poses. Deaths are short and comic: 0.4 s. Never: slow starts, or bodies that slide without moving their feet.

## How to draw it

1. **Line around a group**: draw the character in a layer and use `EFFECT_OUTLINE`, `size = 3.5f`: one line around everything, without seams.
2. **Cheaper, for a hundred units**: each piece first in dark, 3.5 bigger; then all of them in colour.
3. **Shadow side**: the same shape smaller, moved (-3, -3), in the light tone, over the dark one.
4. **Eyes**: two white ovals that touch, pupils of a third, eyelids as half shapes; they alone give five moods.
5. **Hit**: `EFFECT_FLASH` in cream for 0.06 s, and squash.
6. **Grass and stones**: the same hue, 12 % darker, without line.

## Goes well / badly with

Well: tower defence, fights, platforms, party games. Badly: fear, melancholy, realistic simulation.

## What gives it away

- The same line on units and ground → remove it from the ground.
- Two dots and a smile on everybody → eyebrows, teeth, one asymmetry.
- Pure black lines → dark colour of the place.
- Line that grows when scaled → draw it at the final size.

From: [Kodeco](https://www.kodeco.com/?p=30636); pictures of [Kingdom Rush](https://store.steampowered.com/app/246420/), [Castle Crashers](https://store.steampowered.com/app/204360/), [Bloons TD 6](https://store.steampowered.com/app/960090/). The numbers that do not say that they are measured are ours, to start from.
