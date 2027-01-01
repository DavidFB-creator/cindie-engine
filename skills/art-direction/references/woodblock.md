# Japanese woodblock print

Flat colours cut in wood, a dark line, and a sky that fades in one band; it feels calm, wide and a little cold.

## Look at

- **Hiroshige, Sudden Shower**: a black band at the top is gone within a tenth of the height; rain is thin straight lines over everything.
- **Hokusai, South Wind**: a mountain as one red shape, blue that fades down from the top, and no cast shadow.
- **GetsuFumaDen: Undying Moon**: hell in far, middle and near planes; colour and light were tried many times, so that the hero does not melt into them.
- **Worlds Upon The Wind**: real old prints, recoloured to one palette.

## Rules that make it

- 6 to 8 flat colours in a picture. Good prints of the 1850s had about a dozen.
- Two fades (*bokashi*) at most: one from the top edge, 10 to 20 % of the height; one at the horizon or the bottom.
- No shadow on the ground, no shading on bodies, no shine.
- Key line of 2 to 3 units, one dark for all.
- 40 % of the picture is plain: sky, water, mist or snow.
- Something near is cut by the edge: a post, a branch, a roof.
- Waves, rain, grass and cloth are patterns of line, never textures.
- One red label, 44 × 120, with the title, near a corner.

## Colours

Each colour has its own block of wood: no mixtures. Example, **a chipped enamel coffee pot on a camping stove**:

| Hex | Role |
|---|---|
| `#EFE6D2` | enamel inside: paper, sky |
| `#2F5D62` | enamel outside: fades, deep water |
| `#8DB0A4` | worn enamel: water, hills |
| `#D98E5F` | rust: fade at the horizon, earth |
| `#B5392F` | red handle: label, danger (4.7:1 on paper) |
| `#22262B` | iron: line, letters, player (12.3:1) |

Red on the dark green is 1.3:1: never together.

## Light and depth

Hour and weather are told by the fade: dark blue night, rust evening, black storm. Far things lose the line, then the colour. Bands of paper-coloured mist cut one plane from the next. Parallax: 1, .5, .15.

## Letters and menus

**Zen Antique** for titles, **Shippori Antique** for text (OFL). Menus are a strip of paper with a line of 2.5 units and square corners. The chosen option has the red label behind, in paper colour.

## How it moves

Figures at 8 drawings a second. A blow ends in a held pose of .3 s, as in kabuki. Waves: 3 drawings, .25 s each. Rain: 3 sets of lines, changed 8 times a second; one still set with less motion.

## How to draw it

Steps 1, 2, 4 and 5 were tried.
1. **Fade:** `image_from_pixels` of 1 × 64, white, covering from 1 to 0, smoothed. Stretch it to 1280 × 130 with `tint`; for the bottom edge, give it a negative height.
2. **Flat with grain:** a layer for each colour. Grain is an image of 4 × 240 where each row is one grey from .86 to 1; draw it with `.multiply = true` inside that layer, and it only marks the colour.
3. **Badly fitted blocks:** move one colour 1 unit, always the same one.
4. **Key line:** last, `draw_stroke` of 2.5.
5. **Rain:** 90 lines of 1 unit, all with the same slope, at .6.
6. Do not stretch `cloud()` for the grain: a vertical seam is seen.

## Goes well / badly with

Well: travel, duels, weather, gardens, cards, strategy on a map. Badly: neon, machines full of detail, soft cute things.

## What gives it away

- *The Great Wave, again:* choose another place and another weather.
- *Brush splashes and torii:* that is ink painting, not print; here edges are cut.
- *Paper texture over everything:* grain only in large colours.

From: [British Museum, how a print is made](https://www.britishmuseum.org/blog/how-make-woodblock-print-hiroshige); [JAANUS, straight bokashi](https://projects.mcah.columbia.edu/jaanus/node/3857); [GetsuFumaDen, its director](https://www.gamespark.jp/article/2022/03/31/117360.html) (Japanese); [Worlds Upon The Wind](https://80.lv/articles/crafting-a-non-violent-post-apocalyptic-deckbuilder-inspired-by-japanese-woodblock-prints); Cleveland Museum of Art, public domain: [Shower](https://www.clevelandart.org/art/1921.318), [South Wind](https://www.clevelandart.org/art/1930.189); Steam pictures: [GetsuFumaDen](https://store.steampowered.com/app/1323470), [Worlds](https://store.steampowered.com/app/3640430). The numbers that do not say that they are measured are ours, to start from.
