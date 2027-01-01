# Street art

Paint, stencils and posters over a wall that was there before; it feels free, quick and a bit forbidden.

## Look at

- **Bomb Rush Cyberfunk**: the city is flat, in faded greens and ochres; paint is yellow, cyan and white, in large torn shapes.
- **Vandals**: streets in night blue, and one yellow for all that can be used. You paint on a wall with nine colours, and the help is a stencil.
- **Stencils by Tona, in Laos**: a child in two or three blues and black, without outlines.
- **Blek le Rat**: cuts by day, sprays by night; life-size people since 1983; after some uses a stencil clogs, and he cuts another.

## Rules that make it

- The wall comes first, with its joints and its age: 60 % of the picture, in dull colours.
- Four techniques, each with its edge: spray, soft and speckled; stencil, hard with mist around it; poster, straight and torn; roller, flat with dry ends. Two for each scene.
- A stencil has 2 or 3 tones, and bridges of 4 to 6 units between its holes.
- Under any bright paint, a pale patch.
- Layers of time: an old painted-over rectangle, a torn poster, and on top, the new.
- Drips: one for each 300 units of edge, 30 to 90 long, 4 wide, always straight down.

## Colours

Dull wall, living paint. Not pink and turquoise on red brick. Example, **a peacock butterfly on a spruce**:

| Hex | Role |
|---|---|
| `#C39971`, `#866340` | wall, and its joints: the dusty edge of the wing |
| `#57381D` | pavement |
| `#1E1C16` | stencil, letters, outlines (6.6:1 on wall) |
| `#D9E7CE` | pale patch, posters (13.2:1 with black) |
| `#D34716` | the gang's paint: on pale, 3.5:1 |
| `#74BFE9` | what can be used: on black, 8.4:1 |

On the bare wall, red gives 1.7:1 and blue 1.3:1: never without the pale patch or a black edge.

## Light and depth

One lamp, or noon. Paint has no light or shadow of its own; only a poster that comes off casts one, 3 units.

## Letters and menus

**Sedgwick Ave Display** for signatures, **Stardos Stencil** for orders, **Rubik Wet Paint** for one title (OFL). Over four words, a plain letter on a poster. Menus are posters pasted on one wall; the chosen one, freshly sprayed around.

## How it moves

Spraying is a gesture of .3 to .6 s; the drip comes after, 40 units a second. A stencil: paper on, two passes, paper off. Figures: 12 poses a second, and position at full speed.

## How to draw it

Steps 1 to 4: drawn with it, and looked at.
1. **Stencil:** each tone, a layer with only its shape. Own effect: full inside; outside, up to 7 units, a dot where `chance()` of a square of 1.5 is under .45 × how much paint there is around.
2. **Worn paint:** inside, leave out 3 to 6 % of those squares.
3. **Second tone:** the next layer moved 9 and 6 units: nobody places it exactly.
4. **Torn poster:** `draw_polygon` with five corners, and a darker triangle for the corner that hangs.
5. **Wall with what is painted:** one layer with `layer_keep()`, drawn again only when somebody paints.
6. **Spray in the hand:** `particles_throw`, 6 each picture, `size_from` 3, `size_to` 9, life .2 s.

## Goes well / badly with

Well: skating, gangs, sneaking, music, drawing with the mouse, party games. Badly: medieval worlds, long texts, quiet.

## What gives it away

- *Splashes of colour everywhere:* paint has a hand and a reason; say who did it.
- *A graffiti letter for the whole menu:* only in titles.
- *Clean stencil, as a sticker:* mist, wear, and the joint of the bricks through it.
- *Copies of a famous rat or girl:* draw your neighbours.

From: [Manifesto of Blek le Rat](https://blekleratoriginal.com/en?p=10101); [Jet Set Radio, BFI](https://www.bfi.org.uk/jet-set-radio-grinding-cutting-edge-cool-25-years): its graffiti was made by real writers; game not seen; [Stencil by Tona](https://commons.wikimedia.org/wiki/File:Street_art_stencil_painting_of_a_standing_boy_with_crossed_arms_on_a_wall_by_German_artist_Tona_in_Vang_Vieng_Laos.jpg) · [Butterfly](https://commons.wikimedia.org/wiki/File:Peacock_butterfly_(Inachis_io)_-_geograph.org.uk_-_1407393.jpg), its black by eye; Steam screenshots: [Bomb Rush](https://store.steampowered.com/app/1353230), [Vandals](https://store.steampowered.com/app/809240). The numbers that do not say that they are measured are ours, to start from.
