# Oil paint, with the brush seen

Everything is made of strokes, big where nothing happens and small where you must look; it feels heavy, human and true.

## Look at

- **Disco Elysium**: designed as one flat painting: some parts clean and some full of texture, to lead the eye. Ochre ground with violet and blue in it; what can be used gets a thin green line or a ring.
- **11-11: Memories Retold**: each stroke has size, direction and time of its own; what matters gets smaller ones.
- **CUCCCHI**: tulips are single dabs of red.
- **Monet, Low Tide at Pourville**: four fifths of it lie between 42 and 53 % of light: colour does the work (measured).

## Rules that make it

- Three sizes of stroke: 150 units for big areas, 80 for things, 34 for what matters. Each is four times as long as wide.
- Small strokes cover 15 % of the picture at most, in one place.
- A stroke follows the form: flat on a table, upright on a wall, around an arm.
- No lines. An edge is where two colours meet; one in three is lost.
- Under it all, one warm colour that shows through in 5 to 10 %.
- Each stroke moves up to 9 % from its colour, to light or to dark.
- Shadows have a colour of their own: cool if the light is warm.
- Figures: 11 to 14 % of the height, with the cleanest edge.

## Colours

Mix them all from five. Example, **a mechanic's bench**:

| Hex | Role |
|---|---|
| `#D9CDB4` | clean rag: light |
| `#7C8C86` | old wall: middle |
| `#3F4A52` | overalls: cool shadow |
| `#A65A34` | rust: the colour under everything |
| `#E3B23C` | grease tin: player, what can be used (4.6:1 on overalls) |
| `#1E1B1F` | old oil: darkest, panels (10.8:1 with rag) |

The yellow on the rag is 1.2:1: put it always against shadow.

## Light and depth

Decide light and dark first, in three greys. Far: bigger strokes, less contrast, more blue. Near: dark and thick. Shadow is thin, and shows the rust.

## Letters and menus

Text goes on flat dark panels. **Vollkorn** to read, **Spectral** for titles (OFL). Portraits: few wild strokes, and a flat bright shape behind the head, as in Disco Elysium.

## How it moves

The world is still; people, smoke and cloth move over it. Figures at 12 drawings a second. Strokes do not boil: change only those of what moved. A blow: 6 to 10 huge strokes for .2 s. Places change by strokes that cover the screen in .5 s; with less motion, a fade.

## How to draw it

Steps 1 to 3 were tried.
1. **Three brushes:** `image_from_pixels` of 128 × 32, white. Each row is a hair, with its own grey from .9 to 1 and its own end, between 72 and 100 % of the length.
2. **Colour plan:** a function that says the colour of each place.
3. **Strokes:** fill with rust; then 300 of 150 units, 900 of 80, and 400 of 34 only where it matters. Each at a place by chance, turned with the form and ±10°, with `tint` from the plan, at .9. Fixed seed.
4. **Once:** all that in a layer, and `layer_keep()`.
5. **Figures:** the same with 40 to 80 strokes of 12 to 30 units; 4 poses kept as images.
6. **Light:** `lights_add` with `reach` 400 and `size` 24, over the paint.

## Goes well / badly with

Well: stories, detectives, exploring, war, sad places. Badly: precise jumps, many enemies, clean interfaces.

## What gives it away

- *An oil filter over a photo:* strokes of one size. Decide where the small ones go.
- *Brown soup:* keep one cool and one clean colour.
- *Nobody knows what can be touched:* smaller strokes, a clean edge, and a ring.

From: [Rostov on designing it as a painting](https://www.pcgamer.com/games/rpg/why-does-isometric-perspective-suit-disco-elysium-you-can-design-the-entire-game-as-if-it-was-a-painting); [How 11-11 was painted](https://www.engadget.com/2018-11-15-11-11-memories-retold-paint-art-aardman.html); Cleveland Museum of Art, public domain: [Monet](https://www.clevelandart.org/art/1947.196); Steam pictures: [Disco Elysium](https://store.steampowered.com/app/632470), [11-11](https://store.steampowered.com/app/735580), [CUCCCHI](https://store.steampowered.com/app/1677140). The numbers that do not say that they are measured are ours, to start from.
