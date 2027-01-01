# Art Nouveau, the posters of Mucha

One long living curve that frames everything; it feels elegant, drowsy and slightly enchanted.

## Look at

- **Mucha, Lorenzaccio**: a tall narrow panel; the title has its own box, and words bend around the head in a band.
- **Mucha, plate of poppies**: each flower has a dark line, and outside it a second one, cream, that lifts it from the dark ground.
- **Songs of Silence**: the whole style goes to portraits, cards and menus; the small 3D armies are simplified. The chosen lord is in a gold disc.
- **Transistor**: curling ironwork in black in front of a teal city, and one red head of hair.

## Rules that make it

- Three widths of line: 5 to 6 units around the figure, 3 for big folds, 1.5 inside.
- Curves are long, and turn back at the end like a whip: one big bend and one small one, never a wave that repeats.
- A disc behind the head, 1.5 to 2 times as wide as the head and its hair.
- Hair, smoke, stems and cloth all flow the same way.
- Flat colours, each with one darker tint at most.
- Ornament only in the frame and the disc; the inside is calm.
- One plant for each character or place, and all its ornament comes from it.
- **Art Deco is the other one:** it took its plants from here, and made them with ruler and compass. If it repeats, shines or has steps, it is Deco.

## Colours

Dusty middle tones; dark and light only in the line and the paper. Example, **a red onion cut in half on a board**:

| Hex | Role |
|---|---|
| `#F4E8CF` | cut flesh: paper, light line |
| `#C98A4B` | dry skin: wood, hair, cloth |
| `#8E3B5E` | purple layer: what matters (5.9:1 on paper) |
| `#7F9468` | green shoot: stems, ground |
| `#D9B45B` | roots: disc, chosen; always with a line (1.6:1 alone) |
| `#3A2230` | dark skin: line, letters (11.9:1) |

## Light and depth

Nearly none: a lit side is a thinner line. Depth is three flat layers: pattern, disc, figure; a hem or a lock of hair comes out *over* the frame.

## Letters and menus

**Amarante** for titles, **Gabriela** for text (OFL). Words in a closed box at the top or bottom of the panel. Menu: a tall panel, 1 to 2.5, with arched top. The chosen option opens a flower at its side.

## How it moves

Slowly: hair and cloth go .3 s behind the body, in curves of 3 to 5 s. Frames grow: the stem is drawn in .8 s, leaves open after it. With less motion, frames are already grown.

## How to draw it

Steps 1 to 4 were tried.
1. **Whip:** 40 points of `curve_cubic`; between each two, `draw_line` as wide as `1.5 + 7 * sin(pi * t)`.
2. **Mirror:** draw the left half of the frame, then, inside `transform_push()`, `transform_mirror(640)` and draw it again. Never the figure.
3. **Disc:** a gold circle of 230, one of paper of 190 over it, lines of 4 and 2, and 24 small flowers at 210, each with `transform_rotate(i * PI / 12)`.
4. **Two lines:** the figure's layer with `EFFECT_OUTLINE`, `size` 5, in ink; that, in a second layer, with `size` 3 in paper colour.
5. **Out of the frame:** draw the frame, then the figure, then the bottom bar of the frame again.

## Goes well / badly with

Well: cards, tarot, romance, magic, gardens, visual novels. Badly: fast action, straight science fiction.

## What gives it away

- *Swirls in the corners of a normal box:* the frame must grow from a plant.
- *The same width of line everywhere:* thick outside first.
- *A woman with flowers and nothing else:* give the disc to a baker, a diver, a dog.

From: [Songs of Silence, its art team](https://creativebloq.com/features/song-of-silence-artist-interview); [V&A, where Art Deco comes from](https://www.vam.ac.uk/articles/an-introduction-to-art-deco); Cleveland Museum of Art, public domain: [Lorenzaccio](https://www.clevelandart.org/art/1973.1018), [poppies](https://www.clevelandart.org/art/1969.237); Steam pictures: [Songs of Silence](https://store.steampowered.com/app/2195410), [Transistor](https://store.steampowered.com/app/237930). The numbers that do not say that they are measured are ours, to start from.
