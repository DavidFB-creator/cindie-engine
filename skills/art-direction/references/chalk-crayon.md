# Chalk, crayon and a child's drawing

Somebody drew this with what was at hand, and believed in it; it feels warm, funny and free.

## Look at

- **Crayon Physics Deluxe**: 70 to 90 % is creased paper; wide grainy lines, hardly any filling (measured). It comes from a picture book about a boy and his crayon.
- **RPG Time**: pencil on a ruled notebook, and bits of coloured paper for the places that matter. Its maker never bent a line on purpose, and avoided copy and paste.
- **Genesis Noir**: a blackboard: white lines of 2 to 3 units with dust around them, gold for very few things, and three pictures of four over 80 % dark blue (measured).
- **Crayon Chronicles**: people cut out with a white border; the chosen square is a yellow crayon line.

## Rules that make it

- Choose one: **wax on paper**, or **chalk on dark**. Never both.
- One width, that of the tool: 8 units for wax, 3 or 7 for chalk. To make it thicker, go over it again.
- The paper shows inside every line: 20 to 40 % of it.
- Filling is scribble: lines every 5 units, all one way, that go out up to 8 on two sides.
- Corners do not close: 3 to 6 units too long or too short.
- Size says what matters: the head is a third of a person.
- All stand on one line of ground; the sky is a strip at the top.
- No two trees are equal.

## Colours

A box of six, and no mixing. Example, **the wet rubber floor of a playground, with its painted games**:

| Hex | Role |
|---|---|
| `#2F4A43` | wet rubber: ground |
| `#F1EEE2` | white paint: lines, letters, player (8.3:1) |
| `#F0C64A` | yellow: what is collected (5.9:1) |
| `#7FB7DE` | blue: water, doors (4.5:1) |
| `#E98FA0` | pink: enemies, hearts (4.1:1) |
| `#1B2B28` | puddle: dark panels (12.7:1 with white) |

For wax on paper: ground `#F3E7C6`, and lines in `#2F4A43` (7.8:1).

## Light and depth

None. Night is paper of another colour. A lamp is a yellow scribble around it. Depth is higher on the page, or smaller.

## Letters and menus

**Gochi Hand** to read, at 28 or more; **Fredericka the Great** only for titles, as it is full of holes (OFL). Buttons: a wobbly loop around the word; the chosen one is scribbled inside. No clean rectangles.

## How it moves

Three drawings of each thing, 6 times a second, each point up to 3 units away: only what is alive. Things are drawn when they appear, .4 s, and rubbed out when they go. With less motion, nothing trembles.

## How to draw it

Steps 1 to 3 were tried.
1. **Tooth of the paper:** own effect, on the layer with all the drawing: `float t = cloud(at * SIZE / 2.2) * .65 + cloud(at * SIZE / 5.0) * .35; return picture(at) * smoothstep(.30, .54, t);`
2. **Line:** `draw_stroke` of 8, twice, with each point moved by chance up to 3.
3. **Scribble:** lines of 7 every 5 units, with their ends moved up to 8.
4. **Trembling:** seed `2 + (int)(time * 6) % 3`.
5. **Rubbed out:** `EFFECT_DISSOLVE` in .3 s, in the colour of the chalk; then an ellipse of it at .08.

## Goes well / badly with

Well: physics, puzzles, playgrounds, humour, memories, jams. Badly: numbers, long texts, realistic fear.

## What gives it away

- *Childish letters over clean shapes:* change the lines first.
- *Ugly on purpose:* draw as well as you can, quickly; the charm is in what it cares about.
- *The same grain sliding with each thing:* one effect over the whole layer, so that it stays with the paper.

From: [RPG Time, its maker](https://www.gamedeveloper.com/road-to-igf-2023/creating-the-look-of-a-child-s-hand-crafted-games-in-rpg-time-the-legend-of-wright); [Petri Purho on Crayon Physics](https://binaryjoy.co.uk/games/features/crayon-physics-deluxe-interview); [Genesis Noir, the "living blackboard"](https://inverse.com/gaming/genesis-noir-developer-interview-art); Steam pictures: [Crayon Physics](https://store.steampowered.com/app/26900), [RPG Time](https://store.steampowered.com/app/1839510), [Genesis Noir](https://store.steampowered.com/app/735290), [Crayon Chronicles](https://store.steampowered.com/app/341510). The numbers that do not say that they are measured are ours, to start from.
