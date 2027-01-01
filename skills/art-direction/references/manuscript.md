# Illuminated manuscript

The game happens on a page, and mostly in its margins; it feels learned, holy and very silly at once.

## Look at

- **Book of Hours leaf, about 1415**: a picture in the upper half, a gold initial three lines high, and vines with small gold leaves on all sides. In a Bible of 1230, a small man holds up the long tail of a letter.
- **Inkulinati**: thin lines of 1.5 units and flat colour on a bare page; animals fight on platforms, with a label under each one. Water is blue hills, as it was then.
- **Pentiment**: speech on scrolls with a line of 4 units, in letters that change with who speaks.
- **Scriptorium**: also a dark blue page with gold letters.

## Rules that make it

- Bare parchment: 60 to 75 % of the page.
- Text block: 55 % of the width. Margins grow in this order: inside, top, outside, bottom.
- One big initial on each page, 3 lines high, in a square of gold.
- Small initials: blue, red, blue, red.
- Line of 1.5 to 2 units, brown-black, nearly even. Light is thin white lines over the colour, not a lighter colour.
- No perspective: who matters is bigger, and all stand on one line.
- Gold only for the holy, the important and the chosen: under 5 %.
- Everything in the margins is doing something.

## Colours

Few pigments, pure and flat. Example, **a puncture repair kit in its tin**:

| Hex | Role |
|---|---|
| `#EDE3CC` | instructions: parchment |
| `#2B211C` | rubber: line, letters (12.3:1) |
| `#2E4F8F` | blue tin: first player, letters (6.3:1) |
| `#B8392B` | red patch: second player, titles (4.5:1) |
| `#C79A2E` | brass valve: gold, always with a line (2:1 alone) |
| `#5E7A4A` | tube of glue: plants |

## Light and depth

Only the gold has light. Depth is order: what is in front covers what is behind. The page can lie on a table, with one soft shadow of 12 units.

## Letters and menus

**UnifrakturCook** only for titles of one or two words; **Almendra** to read, at 26 or more (OFL). Menus are pages, warnings are loose strips. The chosen option has a small hand or a gold leaf beside it. Ruled lines, in red at .5, stay visible: they were part of the page.

## How it moves

Like paper puppets: 4 to 8 drawings a second, turning at shoulder and hip. Things appear drawn: line first in .3 s, then colour in .2. Pages turn in .5 s. With less motion, pages fade.

## How to draw it

Steps 1 to 3 were tried.
1. **Gold:** a white square in a layer, with `EFFECT_FOIL`, `color` `#C79A2E`, `amount` .8, and `tilt_x` of `.15 * sin(time)`. Under it, a dark square 4 units bigger on each side.
2. **Initial:** the letter in lines of 20 units in ink, the same ones of 15 in blue, and white dots of 2 every 15.
3. **Vine:** 40 points down the margin, `x + 14 * sin(k * .45)`, with `draw_stroke` of 2. Every 3 points, a leaf: an ellipse 9 × 6 in ink, and 7.5 × 4.5 in gold or red, at 13 units, once on each side.
4. **Page:** all of it once, `layer_keep()`; only the living are drawn each time.

## Goes well / badly with

Well: strategy by turns, mysteries, cards, bestiaries, jokes. Badly: speed, guns, long corridors, dark places.

## What gives it away

- *Brown paper and a fantasy typeface:* without a layout of columns and margins it is only a menu.
- *Knights and dragons:* the real ones have hares, snails and monks; look at one.
- *Gold as yellow:* it needs a dark line and something that moves on it.

From: [Inkulinati, its makers](https://gamedeveloper.com/design/thrills-and-quills-the-ink-based-combat-and-magical-manuscripts-of-inkulinati); [Getty, the making of a medieval book](https://www.getty.edu/art/exhibitions/making/): ruling, then line, gold and colour; Cleveland Museum of Art, public domain: [leaf of 1415](https://www.clevelandart.org/art/1953.366.1), [Bible of 1230](https://www.clevelandart.org/art/2011.53); Steam pictures: [Inkulinati](https://store.steampowered.com/app/957960), [Pentiment](https://store.steampowered.com/app/1205520), [Scriptorium](https://store.steampowered.com/app/3119540). The numbers that do not say that they are measured are ours, to start from.
