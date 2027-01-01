# Folk art: tiles, cut-outs and cloth

A feast day in a place with grandmothers: everything is decorated, in order, and by hand. Warm, proud, generous.

## Look at

- **Talavera plate**, 17th century: blue, manganese, honey and green on white, with a lion among plants.
- **Seville tiles**: a dark greasy line, or a raised edge, keeps the glazes apart. That border is the whole drawing.
- **Łowicz cut-outs**: layers of coloured paper, each a bit smaller than the one below, and symmetrical birds. In Kurpie, one colour and one folded sheet.
- **Papel picado**: 40 to 50 sheets of tissue cut at once with chisels, and hung in strings.
- **Mulaka**: simple faceted places, and a hero covered in white dots on red.

## Rules that make it

1. Pick **one** craft and one region, and look at real pieces. Mixing five is a souvenir shop.
2. Five colours, flat. In tiles they never touch: a line of 2-3 units between them.
3. Mirror symmetry for what is still; what is played breaks it.
4. A repeated unit: tiles of 64 or 80 units, with borders of 16-20.
5. Empty places are filled with small things: dots, leaves, drops, every 12-20 units.
6. Animals in profile, eye from the front, plants on their backs.
7. Three sizes of pattern, and calm ground where one plays: 60 % without pattern.
8. In a papel picado all pieces hold together: no islands.

## Colours

Those of the craft, because they were the pigments there were. Example, from **a Talavera plate hung in a kitchen**:

| Role | Hex |
|---|---|
| Glaze, ground | `#F7F1E1` |
| Cobalt, player and letters | `#1F4E9E` |
| Honey, prizes | `#E0A126` |
| Green, plants | `#2F7A48` |
| Manganese, line and danger | `#5A2E4A` |
| Orange, accents | `#C9601F` |

Cobalt on glaze 7.0: 1. Honey, 2.0: always inside a manganese line.

## Light and depth

None: it is a surface. Depth comes from frames inside frames, and from layers that get smaller. Glaze may have one soft shine; tissue lets the light through.

## Letters and menus

**Macondo**, or **Grenze Gotisch** for a more solemn one (OFL, checked); only in titles. Panels are a tile frieze around a plain centre. Buttons are single tiles; the chosen one shows its pattern in colour and the rest only in cobalt.

## How it moves

In mirror and in turn: a border lights up tile by tile, 0.04 s each. Flowers open in 0.5 s from the centre. Banners wave slowly, 2-3 s. Characters turn like puppets, 4-6 poses. Never: physics of rubber, shake, smoke.

## How to draw it

1. **Mirror**: draw a quarter, and repeat it with `transform_scale(-1, 1)` and `(1, -1)`. Rosettes: one petal turned `n` times.
2. **Tile once**: draw it in a layer and repeat its image; four turns of the same tile make a new pattern.
3. **Glaze**: each tile with its tone changed up to 3 %, and a white strip at .15 on its top edge.
4. **Hand**: move each point up to 1 unit with a seed per tile. Never the same error in all.
5. **Nested layers**: the same shape at 100, 82, 64 and 46 %, each in one colour.
6. **Tissue**: the banner in a layer, `multiply = true`, `EFFECT_WAVE` at .3; its coloured shadow on the ground at .25.

## Goes well / badly with

Well: puzzles, cards, legends, feasts, village games. Badly: science fiction, realism, scenes with enemies on patterned ground.

## What gives it away

- "Ethnic" shapes from nowhere → name the village and the piece, and credit it.
- Sacred symbols as decoration → ask, or leave them out.
- Pattern everywhere → keep it for borders, walls and clothes.
- Perfect repetition → change one tile in twenty.

From: [Google Arts & Culture](https://artsandculture.google.com/asset/talavera-plate/FAFY4r6TnIs8yA); [Carol Ventura](https://carolventura.com/Seville.htm); [University of Kansas](https://crees.ku.edu/wycinanki); [Joyce, on wycinanki](https://www.sheldonbrown.com/org/joyce/wyc-abc.html); [Wikipedia](https://en.wikipedia.org/wiki/Papel_picado); pictures of [Mulaka](https://store.steampowered.com/app/623640/). The numbers that do not say that they are measured are ours, to start from.
