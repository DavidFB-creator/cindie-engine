# Shadow theatre

Jointed figures of card or leather, pressed against a lit cloth; it feels like a story told at night to a few people.

## Look at

- **Prince Achmed, Lotte Reiniger, 1926**: nearly half of a still is black, the rest one flat colour with a paler pattern. Fingers apart, lace cut out, faces from the side (measured).
- **How she did it**: black card and thin lead, limbs joined with wire, on a glass table lit from under.
- **Wayang kulit**: leather, pierced and painted; thin sticks move the arms, and the light is behind.
- **Projection: First Light**: the cloth is seen, clouds hang from sticks, and far things are paler and more blurred. A master of shadow puppets helped.
- **A Juggler's Tale**: the strings are always seen.

## Rules that make it

- Heads from the side; hands from where they are best read.
- 7 to 11 pieces in a person, with round overlaps, and a pin of 2 to 3 units.
- Holes do the drawing: eyes, buttons, lace. 15 to 25 % of a figure is light, in holes of 4 units or more.
- Sharp is on the cloth; blurred and grey, away from it.
- The light is round, and darker at the edges.
- Sticks or strings are seen: 2 units, at .5.
- The ground is a black strip, 130 high.

## Colours

The cloth, its light, and one black. Not orange. Example, **a slice of red kiwi against the window**:

| Hex | Role |
|---|---|
| `#EDD58B` | middle of the light: the heart of the fruit |
| `#C0B732` | light through the holes of far things |
| `#B3AA4D` | cloth |
| `#1C1108` | figures: the seeds (12.8:1 in the light, 7.7:1 on cloth) |
| `#B36625` | painted leather: only magic and danger (4.3:1 on black) |

The red ring is used *inside* a figure, as coloured paper behind a hole. On the cloth it is only 1.8:1.

## Light and depth

One lamp behind. Three distances: on the cloth, sharp and whole; near it, blurred 9 units; far, the same at a quarter. Each figure has a faint second edge, 7 units away.

## Letters and menus

**Almendra SC** for titles, **Fondamento** for what the narrator says (OFL). Titles are holes in a black board. Menus are puppets hanging in a row; the chosen one comes to the cloth, and gets sharp.

## How it moves

Poses at 12 a second; the place, at full speed. First the stick, then the body, then the arms, .08 s late. A figure turns by turning over, in .15 s, like a card. Scenes change when the lamp goes down, .5 s. The lamp trembles 3 %, slowly; with less motion, it does not.

## How to draw it

Steps 1 to 5: drawn with it, and looked at.
1. **Limb:** `transform_move` to the pin, `transform_rotate`, `draw_round_polygon`; move to its end, and the next one, inside `transform_push()` and `transform_pop()`.
2. **Holes:** circles in the colour of the light, on top of the black.
3. **Light:** 14 ellipses, one inside another, at .11.
4. **Second edge:** the figure in a layer: first at .18, moved (7, 8), and then whole.
5. **Blurred scenery:** a layer made under `transform_scale(.25f, .25f)`, drawn 8 times around a circle of 9 units, at .07.
6. **Turning over:** `tilt_x` from 0 to π/2, mirror it, and back from -π/2.
7. **Cloth:** a thin line each 4 units, at .03 to .06; `corners` .6, `grain` .08.

## Goes well / badly with

Well: tales, puzzles with light, slow platforms, two players. Badly: shooting, reading by colour, big maps.

## What gives it away

- *Black figures without holes:* then it is a silhouette. Pierce them.
- *Limbs that bend like rubber:* straight pieces, and pins.
- *Costumes of five cultures mixed:* choose one, and ask somebody from there.
- *Blur everywhere:* the one who acts is always sharp.

From: [Lotte Reiniger tells how, 1936](https://www.bfi.org.uk/news-opinion/sight-sound-magazine/archives/lotte-reiniger-scissors-make-films-cut-out-animation-process-description-1936) · [a still](https://commons.wikimedia.org/wiki/File:Lotte_Reiniger_Prinz_Achmed_001.jpg); Wayang: [UNESCO](https://ich.unesco.org/en/RL/wayang-puppet-theatre-00063), [ACMI](https://www.acmi.net.au/stories-and-ideas/influence-wayang-puppet-theatre-moving-image/); [Kiwi](https://commons.wikimedia.org/wiki/File:Kiwifruit_%27Red_Passion%27_cross_section_-_Italy.jpg); seeds, by eye; Steam screenshots: [Projection](https://store.steampowered.com/app/726490), [A Juggler's Tale](https://store.steampowered.com/app/1252830). The numbers that do not say that they are measured are ours, to start from.
