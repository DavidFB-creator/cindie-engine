# Modern pixel art with lights

Old, careful pixels under light that no old machine had; it feels nostalgic and alive.

## Look at

- **Celeste**: 320 × 180, so a pixel is 4 units. Night shots are 46 to 55 % one near-black, and snow and hair are the brightest things (measured).
- **Hyper Light Drifter**: large areas with no texture at all, a few hard lines, and cyan or magenta as signals.
- **Eastward**: wet, dirty greens and ochres; each asset is cut in parts and has a painted relief so that lamps work on it.

## Rules that make it

- One size of pixel for all: 4 units (320 × 180) or 2.67 (480 × 270). Nothing turned, nothing scaled by halves.
- 24 to 32 colours in total, in ramps of 4 or 5 that share their darkest one.
- Figures of 16 to 32 pixels; head a third of the height.
- Clusters, not noise: no lone pixels except sparks and eyes.
- Two thirds of each surface is flat; detail at edges and joints.
- What is played has a dark outline or a light rim of 1 pixel; the background, neither.
- Light is smooth *or* in steps of the same pixel: decide once. In steps is safer.

## Colours

Draw everything as at midday, in middle tones; light and dark come later. Example, **a fishmonger's stall at closing time**:

| Hex | Role |
|---|---|
| `#16221F` | wet floor: darkest of all ramps |
| `#23463F` | shade under the awning: background |
| `#3F7F68` | awning: second plane, plants |
| `#8FB3AE` | tiles: stone, metal |
| `#CFE6E1` | ice: player, edges (8:1 on shade) |
| `#E8846B` | salmon: enemies, life |
| `#FFD9A0` | the bulb: light, doors, prizes |
| `#8A3F2E` | rust: earth, wood |

## Light and depth

Darkness multiplies at 35 to 50 %, tinted green, never black. Two to five lights in each screen: one warm and big (reach 200), the others small. Behind, three planes with fewer colours and less contrast each.

## Letters and menus

**Pixelify Sans** for titles, **Silkscreen** or **Tiny5** for small (OFL), at whole multiples of their grid. Panels: 1-pixel border, corners cut by 1 pixel, dark fill at .9. Celeste puts smooth letters and big painted portraits over its pixels: also good, if all letters are so.

## How it moves

Runs of 6 to 8 drawings at 10 to 12 a second; idle, 4 at 6. The hit: 1 white drawing, .05 s. Places move in whole pixels; cameras too. Light flickers 4 % at 8 times a second. Never: smooth turning, stretching in between pixels.

## How to draw it

1. **True grid:** draw the world in a small layer, or images with `pixelated = true`, at whole multiples; round places to 4 units.
2. **Lights:** `lights_begin(color_hex(0x5C7A70))`, lamp with `reach` 200, `size` 6, `glow` .2; what shines goes after `lights_end()`.
3. **Light in steps:** own effect on a layer of light: `floor(c * 5) / 5`, with `at` rounded to the pixel.
4. **Rim:** the sprite tinted `#FFD9A0`, moved 1 pixel towards the lamp, drawn under the sprite itself.
5. **Dust:** 20 particles of one pixel, lamp colour at .3, 8 units a second, only inside beams.
6. **Screen:** `bloom` .2 from .8. No scan lines.

## Goes well / badly with

Well: adventures, platforms, role-playing, farms. Badly: big crowds seen small, long texts, huge zooms.

## What gives it away

- *Pixels of three sizes:* the surest sign. One grid, letters and particles too.
- *Blurred light over crisp pixels, everywhere:* fewer lights, in steps.
- *Every tile full of speckles:* erase half.
- *Made-up sprites that change between drawings:* lock palette and volumes, and look at the drawings one over another.

From: [Celeste's lights, Noel Berry](https://noelberry.ca/posts/celeste_lighting/): 320 × 180, lights that walls cut; [Eastward's creators](https://www.gamedeveloper.com/art/eastward-s-creators-share-insights-on-making-pixel-art-adventures); Steam screenshots, measured: [Celeste](https://store.steampowered.com/app/504230), [Hyper Light Drifter](https://store.steampowered.com/app/257850), [Eastward](https://store.steampowered.com/app/977880), [Sea of Stars](https://store.steampowered.com/app/1244090). The numbers that do not say that they are measured are ours, to start from.
