# Early 3D

A world of few triangles and tiny textures that ends in fog; it feels like a dream that one half remembers.

## Look at

- **Crow Country**: people like wooden dolls, limb by limb; one near-black is 35 to 79 % of the scenes (measured). A filter on the camera lowers the resolution, and everything was modelled while looking through it.
- **Dread Delusion**: the squares of the grass are seen, and the sky is crimson and magenta.
- **Lunacid**: each room has one colour of light: pink, blue or violet.
- **The machine itself**: 320 × 240; corners jump from pixel to pixel; textures up to 256 × 256; one heroine of Final Fantasy VIII has 128.

## Rules that make it

- The scene has 320 × 180 pixels. Menus too, or all of them sharp: decide once.
- A person: 150 to 400 triangles. A house: under 100. A tree: under 40.
- Textures of 32 × 32 or 64 × 64, 16 colours, never smoothed.
- The same size of square everywhere: 16 in a metre. Repeat, do not stretch.
- Shadows and dirt are painted in the texture. A dark disc under each person.
- Fog starts at a fifth of what can be seen, and ends before the world does.
- One strange colour in each place: the sky, the fog or the light.

## Colours

First the fog, for everything ends in it. Not grey-brown. Example, **frozen peas and carrots in a steel tray**:

| Hex | Role |
|---|---|
| `#8E9EB3` | fog and sky |
| `#6F964C`, `#527530` | ground: two tones of peas |
| `#747773` | stone |
| `#13151A` | doors, holes, feet, the disc |
| `#D07537` | carrot: the player, what can be used |
| `#F2EBDD` | frost: faces, letters (15.4:1 on dark) |

Carrot on light peas is 1:1: only the hue tells them apart. So the player has a pale head (4.5:1 on dark peas) and dark feet (5.3:1 on light peas).

## Light and depth

One weak sun, and what comes from the sky. Inside, one or two lamps of one colour. Depth is fog, not blur. Always something big, half seen in it.

## Letters and menus

**Jersey 10** or **Handjet** (OFL), pale, with a dark edge. Crow Country writes what people say low on the screen, without a panel, and keeps its things in thin frames over black.

## How it moves

Poses at 15 a second, rigid limbs. The camera stays still, or turns in steps of 45° in .3 s. Walking: 2.5 metres a second. Doors open onto black, .4 s. With less motion, it cuts.

## How to draw it

Drawn with it, and looked at, 1280 and 1920 wide.
1. **Few pixels:** `space_begin(&view, &light, 320 / pixels_per_unit, 180 / pixels_per_unit)`. In the image of `space_end()`, set `width` 320, `height` 180 and `pixelated` true. Draw it on `(Rect){0, 0, 1280, 720}`.
2. **Fog:** `fog` the same colour as the rectangle behind; `fog_from` 6, `fog_to` 26.
3. **Textures:** `image_load(name, true)`. To repeat one, cut the ground in squares of 2 metres with `mesh_from`, each with the whole image.
4. **People:** boxes and cones of 6 sides, each limb its own mesh with its own `SpacePlace`.
5. **Jumping corners:** the module does not do it, nor textures that warp. Do not promise it.
6. **Fewer colours:** own effect: `floor(c * 31.0 + t) / 31.0`, with `t` from a 2 × 2 pattern.

## Goes well / badly with

Well: horror, exploring, strange role-playing, collecting, short games. Badly: precise aiming at what is far, crowds, realism, maps with lots of text.

## What gives it away

- *Sharp modern shadows over tiny textures:* `shadows` 0, and the disc.
- *Wobble so strong that it makes one sick:* leave it out.
- *Models with thousands of faces and a filter:* take faces away.
- *Empty fields:* fog nearer, and something every 10 metres.

From: [A renderer in the PS1 style, David Colson](https://www.david-colson.com/2021/11/30/ps1-style-renderer.html); [Adam Vian on the filter of Crow Country](https://kakuchopurei.com/2024/06/crow-country-exclusive-interview-adam-vian-indie-sfb); [Peas and carrots](https://commons.wikimedia.org/wiki/File:Washing_peas_and_carrots.jpg); frost, chosen by eye; Steam screenshots: [Crow Country](https://store.steampowered.com/app/1996010), [Dread Delusion](https://store.steampowered.com/app/1574240), [Lunacid](https://store.steampowered.com/app/1745510). The numbers that do not say that they are measured are ours, to start from.
