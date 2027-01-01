# Cut paper and collage

Somebody has made this on a kitchen table with scissors. It feels close, patient and playful.

## Look at

- **Tengami**: a forest of stacked sheets; each has fibre, a pale cut edge and a soft shadow on the one behind.
- **Lumino City**: real models of paper, card and glue, filmed; the city stood about three metres high. See how the background is out of focus.
- **Tearaway Unfolded**: its makers say that everything could be built with real paper, and that they added thick edges to the sheets that are not torn.

## Rules that make it

1. Everything is a sheet. If it cannot be cut and glued, it does not exist: no glows, no smoke; use cotton or paper curls.
2. Two kinds of edge, never mixed on one piece: cut (clean, with a light rim of 1-1.5 units) or torn (a white band 3-6 wide, with bumps every 5-12).
3. Shadow for each height: on the table, 2 units away; one sheet up, 5; loose, 10-14, and paler.
4. 6-8 colours of card, each with at most one darker version, for folds.
5. Nothing is straight: turn each piece between -2° and 2°, always the same for the same piece.
6. Joints are seen: paper fasteners, tape, a fold line.
7. Detail is drawn in pencil or glued, never both.

## Colours

Buy the card, do not mix it: no tint in between. Example, from **the counter of a stationer's: parcel paper, notebook covers, a pencil**:

| Role | Hex |
|---|---|
| Table, parcel paper | `#C9A277` |
| Paths and panels | `#F4EBDD` |
| Player, notebook blue | `#33658A` |
| Danger, carmine cover | `#A32C40` |
| Plants | `#5E7D3F` |
| Pencil and letters | `#3A322E` |

Player and plants give under 3: 1 on the table: cut them with a cream border of 3 units.

## Light and depth

One desk lamp, top left. Shadows are the colour of the sheet below, multiplied, not black. Far sheets are a bit blurred; near ones sharp.

## Letters and menus

Letters cut with scissors for titles: **Londrina Solid**; handwriting for the rest: **Patrick Hand** (OFL, checked). Panels are sheets held with tape; buttons are labels that lift: shadow from 3 to 8 units.

## How it moves

Tearaway's director wanted the stop-frame look: paper that fights with what it is, and not silky. We found no frame rate published; use 12 poses per second for characters, while position and input stay at full speed. Walk of 4-6 poses. Pages turn in 0.5 s. Never: squash and stretch. Paper folds and bends; its area does not change.

## How to draw it

1. **Piece with shadow**: draw it in a layer; put it first with `tint` dark brown, `opacity = .25f`, moved (4, 6), and then normal.
2. **Rim**: the same shape 1.2 units up and left, in a lighter tone, under the piece.
3. **Fibre**: one 512 x 512 noise made with `image_from_pixels()`, values from 235 to 255, over everything with `multiply = true`.
4. **Torn edge**: the outline as short `draw_stroke()` pieces, each corner moved up to 3 units with a fixed seed.
5. **Turn a card**: `tilt_x` from 0 to π/2, change the drawing, and back; 0.3 s.
6. **Steps**: `floorf(time * 12) / 12` only for poses.

## Goes well / badly with

Well: puzzles, stories, children, theatre, calm tower defence. Badly: fast shooters, fine aiming, hundreds of things at once.

## What gives it away

- The same shadow under all → three heights, three shadows.
- Paper texture pasted over the whole screen → one for each piece.
- Smooth movement at 60 → steps.
- Perfect curves → cut them in short straight pieces, as scissors do.

From: [MCV](https://mcvuk.com/development-news/crafting-the-lumino-city); [The AU Review](https://www.theaureview.com/games/video-games-interview-media-molecules-rex-crowle-talks-tearaway-unfolded/); [PlayStation Blog](https://blog.playstation.com/archive/2015/10/06/17-amazing-things-you-probably-didnt-know-about-tearaway-unfolded); pictures of [Tengami](https://store.steampowered.com/app/299680/), [Lumino City](https://store.steampowered.com/app/205020/), [Paper Trail](https://store.steampowered.com/app/1889740/). The numbers that do not say that they are measured are ours, to start from.
