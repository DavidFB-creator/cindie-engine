# Isometric toy, diorama

A little world on a table, seen from above its corner; it makes people want to touch it.

## Look at

- **Monument Valley**: each side of a thing has its own flat colour, not a shade of one: green top, blue left, lilac right. Paths rise at 30° (measured). No true lighting: shaders give colour straight away.
- **Townscaper**: dark line of 1 to 1.5 units, roof tiles made by small changes of tone, walls that change colour from house to house. Its author calls it a rainbow plus greys and white.
- **Bad North**: land nearly grey and light (in five of six shots, half of the picture is over 69 % of light), so small troops with saturated flags stand out.

## Rules that make it

- One angle for everything: 30°, or 2:1 (26.6°) if it is pixels.
- Three tones: top 100 %, left 80, right 60. The light never changes side.
- One unit of size: tile 64 × 37 (30°), floor 32 high, person 30.
- The world ends: a cut edge of 20 to 40 showing earth, and air around, 30 % of the picture or more.
- Edges rounded 2 to 4, with a lighter line of 1 on the upper ones.
- Chunky: doors half as tall as a floor, roofs 30 % too big, nothing thinner than 3.
- Detail on one wall in four; the rest plain.

## Colours

Write each material as three colours, turning the hue: tops warmer, right sides colder. Example, **an ice-cream counter**:

| Top / left / right | Role |
|---|---|
| `#CFE0A8` `#A3BC7C` `#7C9862` | pistachio: ground |
| `#F4B3AC` `#DD8A86` `#B5666A` | strawberry: roofs |
| `#E9B872` `#C98F4C` `#9C6A3A` | wafer: paths, wood |
| `#F7F0DE` | cream: air behind, walls |
| `#14707F` | the plastic spoon: player, what is chosen (5.1:1 on cream) |
| `#4A3530` | chocolate: letters, line |

## Light and depth

Sun from the upper left, all day. Shadow on the ground to the right: a skewed copy of the base, half as long as the thing is high, multiplied at .25, with a hard edge. Where a thing meets the ground, 4 units of darker tone.

## Letters and menus

Rounded and sturdy: **Fredoka** or **Nunito** bold (OFL). Menus are objects of the table: a wooden sign, a tray with the pieces to place. Buttons are low blocks with a side of 5 that sinks when pressed. Panels stay flat to the screen: do not skew text to read.

## How it moves

Pieces drop from 24 units in .18 s, squash 12 %, settle in .25; neighbours hop 3 units, .03 s later each. People go in little hops. Turning is in steps of 90°, .35 s. Buildings never sway.

## How to draw it

1. **One function:** `iso(x, y, z)` gives `((x - y) * 32, (x + y) * 18.5 - z * 32)`; everything goes through it.
2. **Block:** three `draw_polygon` of 4 corners, then strokes of 1 on the upper edges, white at .35.
3. **Order:** draw by `x + y`, then `z`. Long things are cut into tiles.
4. **Shadows first:** all in one layer in solid colour, then once with `multiply`, so that they do not add up.
5. **Textures by hint:** 3 to 5 little bricks of 8 × 4, tone × .92, in a corner, fixed seed by tile.
6. **Hidden figures:** draw them again over everything in spoon colour at .35.

## Goes well / badly with

Well: building, tactics, tower defense, puzzles, management. Badly: precise jumps, fast shots, races.

## What gives it away

- *Each object with another angle or light:* all through the same function.
- *Sides that are the same colour with black on top:* choose three real colours.
- *A chessboard of bare tiles to the edges:* merge tiles, hide the grid, cut the island.
- *Tall things hiding enemies:* keep them behind paths, or 2 floors high at most.

From: [The making of Monument Valley](https://creativebloq.com/computer-arts/making-monument-valley-71412213); [When we made Townscaper](https://mcvuk.com/business-news/when-we-made-townscaper); [Isometric pixel art, Slynyrd](https://www.slynyrd.com/blog/2022/11/28/pixelblog-41-isometric-pixel-art): 2:1 against 30°; Steam screenshots, measured: [Monument Valley](https://store.steampowered.com/app/1927720), [Townscaper](https://store.steampowered.com/app/1291340), [Bad North](https://store.steampowered.com/app/688420). The numbers that do not say that they are measured are ours, to start from.
