# Photo collage

Old photos, prints and paintings, cut out and made to misbehave; it feels learned, absurd and a bit cruel.

## Look at

- **The Procession to Calvary**: whole scenes joined from Renaissance paintings; the lists are on torn parchment.
- **Death of the Reprobate**: what people say comes on torn strips of paper; two cherubs hold the title of a room.
- **Terry Gilliam**: bits of paper pushed under a camera; the jaw cut apart, to talk; edges darkened, to stand out. Sudden movements work, and elegant ones hardly do.
- **Grandville, 1844**: an iron bridge from planet to planet, all engraved with the same lines.

## Rules that make it

- Two kinds of source at most, such as engravings for people and photos for food.
- Only whole figures, with arms away from the body. An arm that covers the chest leaves a hole when it moves.
- Scale is the joke: one thing for each scene is 3 to 6 times too big.
- All the light comes from the same side. If not, mirror it.
- Each piece has an edge: 3 units of paper, or dark. Choose one for the whole game.
- 5 to 9 pieces in a scene; one of them takes a third of the height.
- Joints are rigid: neck, jaw, shoulder, hip. Nothing bends.
- Only works in the public domain, or your own photos. Write down where each one is from.

## Colours

Pieces come from everywhere, so one ink has to join them. Not sepia. Example, **a bread roll with mortadella and basil**:

| Hex | Role |
|---|---|
| `#F9F9FB` | paper: sky, edges |
| `#D4A763` | crust: ground |
| `#6E4C21` | dark crust: furniture (7.3:1 on paper) |
| `#1B3403` | basil in shade: the ink of all engravings (13:1) |
| `#E9916A` | mortadella: labels, skin, what can be used |
| `#416212` | basil: only what is dangerous (6.7:1) |

Ink on a mortadella label gives 5.7:1, and on crust, 6.2:1.

## Light and depth

Flat layers on a table: a shadow 4 to the right and 6 down, at .35, in ink. Far pieces are paler, not blurred.

## Letters and menus

Those of an old newspaper: **Old Standard TT** to read, **Playfair Display** Black for titles, **UnifrakturCook** for one pompous word (OFL). Each text is a cut strip, turned 1 or 2°. Buttons are labels; the chosen one comes 6 units nearer.

## How it moves

Poses at 12 a second, without steps in between; place and input stay at full speed. Things come in from outside at once, .1 s, and stop dead. Jaws: two places, 7 times a second. Then a second of nothing: it is half of the joke. With less motion, no big pieces falling.

## How to draw it

Steps 1 to 5: drawn with it, and looked at.
1. **Piece:** PNG already cut out, inside a layer 12 units bigger on each side.
2. **Edge:** that layer with `EFFECT_OUTLINE`, `size` 3, paper colour.
3. **Shadow:** first the same layer, `tint` ink, `opacity` .35, moved (4, 6).
4. **All in one ink:** own effect: take `brightness(c)`; compare it with a wave of lines every 5 units, `abs(fract(y / 5.0) - 0.5) * 2.0`; above it, ink, and below, paper. Any photo looks engraved.
5. **Joint:** `transform_move` to the pin, `transform_rotate`, and draw the part. Under it, paint the hole that it leaves.
6. **Jaw:** cut with `image_draw_part`, and moved 0 or 9 units down.

## Goes well / badly with

Well: adventures with a pointer, satire, quizzes, stories, cards. Badly: precise jumps, long runs, tenderness.

## What gives it away

- *Cut with a soft eraser:* hard edges, all alike.
- *Ten styles of photo together:* the same ink for all of them.
- *Everything crazy at once:* a calm scene, and one thing that does not belong.
- *Portraits from a generator, pretending to be old:* real ones have hands, and a name to cite.

From: [Joe Richardson on his process](https://gamedeveloper.com/design/q-a-remixing-renaissance-art-in-i-the-procession-to-calvary-i-); Gilliam: [his own guide of 1974](https://www.openculture.com/2020/11/terry-gilliam-reveals-the-secrets-of-monty-python-animations-a-1974-how-to-guide.html), [his materials](https://pixartprinting.co.uk/blog/terry-gilliams-unusual-animated-collages); [Grandville](https://commons.wikimedia.org/wiki/File:Grandville-large.gif) (its year,) · [Roll](https://commons.wikimedia.org/wiki/File:Mortadella_IMGP0978.jpg); Steam screenshots: [Procession](https://store.steampowered.com/app/1071130), [Reprobate](https://store.steampowered.com/app/1739900). The numbers that do not say that they are measured are ours, to start from.
