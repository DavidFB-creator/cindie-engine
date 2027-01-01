# Art Deco

Ruler, compass and metal on a dark ground, the same on both sides; it feels rich, proud and modern for 1930.

## Look at

- **Muse with Violin, a screen of 1930**: 56 % dark and 26 % bright metal (measured). It is a mirror, except for the figure: posts, steps, and half circles piled up.
- **Glass Masquerade**: double copper lines that go up in steps to a diamond.
- **Skullgirls**: a round portrait in a grey metal ring, tall narrow letters, and numbers inside diamonds.
- **A Case of Distrust**: no ornament at all: two dark tones and one ochre make 93 % of a picture, with thin rules around the text (measured).

## Rules that make it

- Both sides are the same, to the unit. Only the figure breaks it.
- Four shapes: ray, step, half circle, diamond. Two in each screen, three at most.
- Repeat in odd numbers: 3, 5, 7.
- Vertical wins: things are 2 to 4 times as high as wide.
- Lines go in pairs: 6 units and 2, with 6 between them.
- 55 to 65 % dark, 20 to 25 % metal, one colour under 10 %.
- People are long: 8 to 9 heads, with one clean curve from neck to foot.
- Ornament stays in the frame; the middle is empty.

## Colours

Black and gold is what everybody does: take another dark and another metal. Example, **an open tin of sardines**:

| Hex | Role |
|---|---|
| `#0F2A33` | shadow in the tin: ground |
| `#D9DEDC` | fish: silver lines, player (11:1) |
| `#E0A93B` | oil: second metal, chosen (7.1:1) |
| `#C8452F` | tomato: danger, big shapes only (3.1:1) |
| `#6F8C93` | back of the fish: planes behind (4.2:1) |
| `#F3EEDF` | label: letters (12.9:1) |

## Light and depth

Light comes from below, as on a façade at night, in hard triangles. Depth is flat planes like stage scenery: each one behind is half way to the ground colour. Metal is the only thing that shines, and the shine moves when the screen does.

## Letters and menus

**Limelight** for a title of one to three words; **Poiret One** only at 40 or more, as it is very thin; **Marcellus** to read (OFL). All capitals, 4 to 8 units apart. Menu: one centred column between two posts. The chosen option gets a diamond on each side and turns gold.

## How it moves

Like lifts and doors: straight, both halves at once, .35 s, with a soft stop. Rays turn 2° a second or not at all. Nothing bounces. With less motion, doors only fade.

## How to draw it

Steps 1 to 5 were tried.
1. **Rays:** from 640, 560, half a circle in 24 slices; draw 12, one yes and one no, as triangles 900 long, in `#1C4450`.
2. **Mirror:** draw the left half, then `transform_mirror(640)` inside a `transform_push()`, and draw it again.
3. **Steps:** posts of 20 wide every 44; each one begins 70 lower than the last, with a line of 3 at 10 from it.
4. **Metal:** posts and lines in a layer in grey `#9A9A9A`, then `EFFECT_FOIL`, `color` gold, `amount` .9. In white it burns out.
5. **Scales:** `curve_arc` of half a turn, radii 50, 36 and 22, lines of 3; rows every 50, each one moved 50 to the side.
6. **Light from below:** triangles of `#E0A93B` at .12 in a layer, drawn with `.light = true`.

## Goes well / badly with

Well: cards, casinos, detectives, puzzles, big bosses, cities. Badly: nature, farms, children, mess.

## What gives it away

- *Gold frame and sunburst on black:* choose another metal, and hide one of the two.
- *Curly corners:* that is Art Nouveau. Here a curve is a piece of a circle.
- *Almost the same on both sides:* draw half and mirror it.
- *Ornament behind text:* leave it plain, 40 units around.

From: [V&A, an introduction to Art Deco](https://www.vam.ac.uk/articles/an-introduction-to-art-deco); Cleveland Museum of Art: [Muse with Violin, Paul Fehér](https://www.clevelandart.org/art/2020.216); Steam pictures: [Glass Masquerade](https://store.steampowered.com/app/511470), [Skullgirls](https://store.steampowered.com/app/245170), [A Case of Distrust](https://store.steampowered.com/app/717610). The numbers that do not say that they are measured are ours, to start from.
