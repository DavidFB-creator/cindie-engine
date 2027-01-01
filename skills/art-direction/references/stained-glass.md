# Stained glass

The light comes from behind, and black lead holds the colours; it feels holy, old and fragile.

## Look at

- **Two windows of about 1480**: 37 to 40 % of the glass is clear, only 17 % has strong colour, and 16 to 26 % is lead and dark paint (measured).
- **Little Briar Rose**: lead of about 2 units in the ground and 3.5 around people; each piece, 35 to 75 units wide, is lighter in its middle.
- **Saga of Sins**: about half of the picture is nearly black, and only figures and platforms are lit (measured). Bosch was behind it.
- **Glass Masquerade**: copper seams with a bright side, and milky streaks in the glass.

## Rules that make it

- Every line ends on another line. Lead is soldered into one net; a loose end looks like a pencil.
- Lead: 7 units around figures and frames, 4 inside.
- Pieces of 35 to 90 units. None with a deep dent.
- 40 % clear or pale glass, 20 % strong colour, the rest lead and dark.
- Faces and hands are one pale piece, painted with brown lines of 1.5 to 2.
- Each piece has one colour, uneven: up to 20 % lighter in places.
- A border of small pieces around, in two colours that take turns.
- What is in front of the glass is black.

## Colours

Deep, and brighter than any paint. Example, **the crate of empties behind a bar**:

| Hex | Role |
|---|---|
| `#FFF3CF` | clear glass: light, faces, player (16.4:1 on lead) |
| `#2F8F5B` | wine bottle: ground, plants |
| `#8A4B1E` | beer bottle: wood, earth |
| `#3E7FC1` | water bottle: sky, water |
| `#D8432F` | the plastic crate: danger, what matters |
| `#14161A` | lead, and the dark room |

Green, blue and red are equally bright (1.1:1 or less between them): tell things apart by shape and lead, never by colour alone.

## Light and depth

The sun is behind, and moves: a big soft white circle under the glass. Near things have thicker lead and bigger pieces. Colours also fall on the floor, as a pale, squashed copy of the window.

## Letters and menus

**Metamorphous** for titles, **Alegreya** for text (OFL), in clear glass colour on the dark frame; never over many pieces. Buttons are single panes with a lead of 7; the chosen one is lit from behind.

## How it moves

Glass does not bend: pieces turn and slide like a jointed puppet, at 12 drawings a second. Light moves instead, slowly. Breaking: pieces fly from the blow for .6 s, and the white behind is seen.

## How to draw it

All were tried, except the last.
1. **Sun:** in `layer_begin_light()`, the clear colour and 9 white circles, one inside another, at .12. Draw it only where there is a window.
2. **Glass:** the pieces, in a layer, as `draw_polygon` of 3 to 5 corners that share their points.
3. **Uneven glass:** own effect on that layer: `c.rgb = mix(c.rgb, vec3(c.a, c.a, c.a), .2 * clouds(at * SIZE / 70.0))`.
4. **Through it:** draw the glass over the sun with `.multiply = true`.
5. **Lead:** `draw_stroke` of 7 along the same points, last.
6. **Floor:** the glass again with `.light = true`, `opacity` .3, at a third of its height. `bloom` .25.
7. **Lamp in the room:** `lights_add` with the colour of the biggest piece.

## Goes well / badly with

Well: puzzles, legends, boss portraits, maps, turn by turn. Badly: fast aiming, text over the scene, many small units.

## What gives it away

- *A Voronoi net over a drawing:* lead must follow the shapes: along the arm, around the face.
- *All colours at full strength:* two fifths pale.
- *Lit from the front, with shine:* light is behind.

From: [V&A, how stained glass is made](https://www.vam.ac.uk/articles/stained-glass-an-introduction); [Saga of Sins, its author](https://shacknews.com/article/134187/saga-of-sins-stained-glass-window); Cleveland Museum of Art, public domain: [man](https://www.clevelandart.org/art/1919.1.1), [woman](https://www.clevelandart.org/art/1919.1.2); Steam pictures: [Little Briar Rose](https://store.steampowered.com/app/555290), [Saga of Sins](https://store.steampowered.com/app/2094550), [Glass Masquerade](https://store.steampowered.com/app/511470). The numbers that do not say that they are measured are ours, to start from.
