# Constructivist, Bauhaus, and letters as the picture

A poster that shouts at you and lets you play inside; it feels bold, rebellious and sure.

## Look at

- **Persona 5**: one main colour, red, and nearly no second colour except for life and magic numbers; a white line across the menu leads the eye, and each level down changes the angle. Speech boxes are crooked black shapes with a thick white edge; the date is cut like a ransom note.
- **Ape Out**: inspired by Saul Bass. The ape is one flat shape; walls are blocks that rise towards the eye in perspective; each level has its few colours.
- **Hi-Fi Rush**: blows become words, stars and dots bigger than the hero.
- **Lissitzky, *Beat the Whites with the Red Wedge***: a red triangle enters a white circle: the whole story with two shapes.

## Rules that make it

- Three colours: one strong, one dark, one light. Areas 60, 30, 10.
- One leading angle for each screen, 8 to 15°, and its right angle. Nothing else is tilted.
- Sizes jump: letters of 20, 60 and 180. Nothing in between.
- One thing leaves the screen, cut by its edge.
- Bars of 4, 12 and 36 units tie things together and point at what matters.
- Corners are sharp: radius 0.
- Circle, triangle, square: each has one meaning in the whole game.
- A quarter of the screen stays empty.

## Colours

Red, black and white belong to others by now. Take another strong one that exists with black letters on it. Example, **a life jacket**:

| Hex | Role |
|---|---|
| `#F05A1A` | nylon: ground, big shapes |
| `#15130F` | stencil: letters, enemies (5.5:1) |
| `#EFE9DA` | strap: letters on black (15:1), player |
| `#A9ADA6` | reflecting tape: what cannot be used |
| `#00A07A` | the whistle: only "go" and saved, on black (5.6:1) |

Bone on orange is only 2.8:1: for shapes and giant letters, not for reading.

## Light and depth

None. Depth is overlap, size and cut-outs. A shadow, if any, is a solid copy 8 units away, in black.

## Letters and menus

**Anton** or **League Gothic** for shouting, **Archivo Black** for short words, **Archivo Narrow** to read (OFL). Words are buttons: the chosen one grows to 1.4, gets a black slab behind and moves 24 units out of line. What is read for long is straight: Persona 5's boxes needed many rounds until they could be read.

## How it moves

Like a slap: in .12 to .18 s, starting at full speed, stopping dead, with 1 copy left behind for .05 s. Pieces come one after the other, .03 s. Then **stillness**; only one thing keeps moving. To the beat, if there is one. Never: fading, floating, bouncing softly.

## How to draw it

1. **Slanted world:** one `transform_rotate(-.17f)` for each screen; the text to read, outside of it.
2. **Slabs:** `draw_polygon` of 4 corners, each moved by up to 10 units with a fixed seed: crooked, but always the same.
3. **White edge:** the layer of the figure with `EFFECT_OUTLINE`, `size` 6, bone; again with `size` 10, black, under it.
4. **Ransom letters:** each letter on its own slab, sizes × .8 to 1.2, turned up to 8°, one in three with colours swapped. Titles only.
5. **Wipe:** a bar of 400 at the leading angle crosses in .25 s; the screen changes behind it.
6. **Walls as in Ape Out:** each upper corner = centre + (corner - centre) × 1.25, sides filled black.

## Goes well / badly with

Well: action, rhythm, heists, sport, menus of anything loud. Badly: calm, farming, long lists, small phones with much text.

## What gives it away

- *Everything tilted, each by its own angle:* one angle.
- *Three sizes nearly the same:* make the big one three times bigger.
- *Fake Russian letters, fists and stars:* use the grammar, not the costume.
- *Loud all the time:* quiet screens between shouts.

From: [Persona 5's menus, talk of Atlus, in Japanese](https://www.famitsu.com/news/201711/13145540.html); [Their director on reading them](https://kotaku.com/metaphor-refantazio-persona-5-menu-ui-hashino-1851667088); [Ape Out, its author](https://gamedeveloper.com/design/road-to-the-student-igf-gabe-cuzzillo-s-i-ape-out-i-); Steam screenshots, seen: [Persona 5 Royal](https://store.steampowered.com/app/1687950), [Ape Out](https://store.steampowered.com/app/447150), [Hi-Fi Rush](https://store.steampowered.com/app/1817230). The numbers that do not say that they are measured are ours, to start from.
