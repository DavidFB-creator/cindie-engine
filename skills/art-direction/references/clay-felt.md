# Clay, felt and toys

Somebody made it with their hands and is moving it when you blink; it feels clumsy, tender and funny.

## Look at

- **The Neverhood** and its sequel **Skullmonkeys**: puppets of clay, latex and wire. Moves were first tried as pencil drawings inside the game, and only then shot.
- **Harold Halibut**: real puppets and sets, scanned. Warm lamp light, brown shade, blurred backs, true cloth on the clothes.

## Rules that make it

- Two or three materials in all, and each always means the same: people clay, ground felt, houses card.
- No straight side and no perfect circle: 1 to 3 units of wobble in each outline.
- Corners of 8 to 14; limbs at least 10 thick, as if they had to stand up.
- Figures are 3 heads tall, with big hands and feet.
- Show how it is joined: a stitch each 9 units, tape, a thumb print on big pieces.
- Everything has thickness: a side of 4 to 8 units, darker.
- One big scale clue in each scene: a button, a match, a pencil.

## Colours

Colours of materials sold in packs: strong but dirty, 50 to 65 % saturation, no pure white. Example, **a school tray of used plasticine on cardboard**:

| Hex | Role |
|---|---|
| `#C9A57B` | cardboard: ground |
| `#9DBFC4` | felt: sky, water |
| `#3F6B4F` | bottle green: grass, trees |
| `#F2E6CF` | wool: player, letters over dark |
| `#C4533A` | brick: enemies |
| `#3A2A24` | pencil: letters, eyes (6:1 on card) |

Brick on card is only 2:1: figures need their dark side and their shadow.

## Light and depth

One table lamp, upper left, warm. Soft shadows, 10 units right and 14 down for what stands, 3 and 4 for what lies. Clay has a small dull shine; felt has none. Backs out of focus: it makes the world small.

## Letters and menus

**Londrina Solid** as if cut with scissors, or **Gochi Hand** as marker (OFL); each letter turned up to 3°. Buttons: lumps that stay dented when pressed. Panels: card with tape at two corners, or a felt patch with stitches.

## How it moves

**12 poses a second, held, with no blending**; the camera and menus stay smooth. Walk: 6 to 8 poses. Each new pose changes the wobble a bit (1 unit), so it seems touched again. Faces change by swapping mouths: 5 are enough. Fast blows can go at 24. Never: floating, soft easing, pieces that stretch like rubber.

## How to draw it

1. **Clock of poses:** `float posed = floorf(time * 12) / 12;` and every figure takes `posed`.
2. **Wobble:** each corner moves by noise of `(corner, pose % 3)`, 1 unit; still things keep number 0.
3. **Clay:** shape in dark tone; the same, 3 up and left and 6 smaller, in its colour; an ellipse of white at .18 up left; 3 arcs of 1 unit at .08 as a thumb print.
4. **Felt:** edge with 1 hair (stroke of 1 × 4) each 3 units, random angles, in a layer kept between poses.
5. **Stitches:** strokes of 5 × 2 each 9 units, 5 inside the edge, with a dark one 1 lower.
6. **Soft shadow:** the layer in black, drawn 6 times within 4 units, at .05.

## Goes well / badly with

Well: comedy, adventures, puzzles, children, slow tower defense. Badly: exact bullets, realistic war, big crowds.

## What gives it away

- *Plastic instead of clay:* too much shine, too smooth. Less light, more dents.
- *Texture of felt over a perfect circle:* break the outline first.
- *Smooth movement:* hold the poses.
- *Ten materials:* keep three.

From: [Mike Dietz, animating puppets for a game](https://www.awn.com/mag/issue2.9/2.9pages/2.9dietz.html); [Making Harold Halibut](https://www.creativebloq.com/features/making-harold-halibut), and its [screenshots](https://store.steampowered.com/app/924750); [Twos and threes](https://cursa.app/en/article/frame-rates-in-animation-why-12-24-and-30-fps-look-different): 12 drawings a second, fast blows on ones. The numbers that do not say that they are measured are ours, to start from.
