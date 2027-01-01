# Anime cel, and big portraits that talk

Flat colours with one hard shadow, and a face as big as a wall; it feels close, young and dramatic.

## Look at

- **Ace Attorney Trilogy**: lit skin is `#FDB666` and its shadow `#975A2E`: 60 % as bright, and redder (measured). The head is about a third of the height, and the box is over the chest.
- **Steins;Gate**: a face over half the height; the text has a dark band on the lower 31 %.
- **Tales of Vesperia**: thin dark lines on people; behind, soft painted hills without any line.
- **Guilty Gear**: 3D, but body and hair are nudged in each picture, to wobble as if drawn by hand.

## Rules that make it

- Two colours for each material: lit and shadow, with a hard edge. A third one only in hair and eyes.
- Shadow: 60 to 70 % as bright, its hue moved 10 to 20° to red or violet. Never grey.
- It covers 25 to 35 % of the figure, and always on the same side.
- Line: 3 units outside, 2 inside, in the darkest tint; never pure black.
- Talking head: 30 to 35 % of the height.
- An eye is a sixth of the head high, and has one white dot on the light side.
- Behind: painted, no lines, a third less colour than people.

## Colours

One chart for each person; for the night, one filter over the whole chart, as in real anime. Example, **a launderette on a Sunday**:

| Hex | Role |
|---|---|
| `#F7F3EA` | enamel drum: whites, letters |
| `#8FC7C4` | wall tiles: behind |
| `#F2A65A` | orange towel: second person |
| `#D9466B` | pink towel: who speaks, chosen |
| `#3A3F73` | jeans: hair, clothes |
| `#241C33` | inside of the drum: line, text box (14.7:1 with enamel) |

Enamel on pink is only 3.8:1: for letters of 28 or more.

## Light and depth

One light, from above and one side. Shadow falls under the fringe, the chin and the arms. Three planes: painted place, person, box. No soft shading on people.

## Letters and menus

**RocknRoll One** for names, **Kiwi Maru** for speech at 28 to 32 (OFL). Box: the lower 30 %, three lines at most, with the name on a tab. Choices: 2 to 4 wide bars, the chosen one pink. A shout fills the screen with one word in a burst.

## How it moves

A new pose appears at once, with a push of 12 units that settles in .15 s. Blink: .1 s, every 3 to 5 s. Mouth: three drawings, .1 s each, while letters come out. Action at 8 to 12 drawings a second. With less motion, no shaking and no lines of speed.

## How to draw it

Steps 1 to 4 were tried.
1. **Flats:** the person in a layer of 560 × 620, each material one colour.
2. **Shadow:** on another layer of the same size, shapes in `#B39AC8`. Inside the first one, before `layer_end()`, draw it with `.multiply = true`: it only darkens what is there, so it never goes out of the figure.
3. **Line:** the finished layer with `EFFECT_OUTLINE`, `size` 3. Inside lines, `draw_stroke` of 2.
4. **Eye:** white ellipse 24 × 32, iris 19 × 28 dark, light ellipse 14 × 14 low in it, white dot of 6, and a lash that swells from 3 to 8.
5. **Place:** painted once, `layer_keep()`.
6. **Night:** the person with `tint` `#9FA8E0`.

## Goes well / badly with

Well: visual novels, JRPGs, courts, school, duels. Badly: tiny figures, crowds, games without faces.

## What gives it away

- *Airbrushed shine everywhere:* two colours, hard edge.
- *Every face is the same one with other hair:* change jaw, brows, eye shape and height.
- *Shadow as black at 30 %:* tint it.

From: [Arc System Works on Guilty Gear Xrd](https://www.famitsu.com/news/201508/27087024.html) (Japanese); [A colour designer of anime](https://www.animenewsnetwork.com/interview/2024-11-15/the-complicated-process-of-color-design-in-anime-an-with-nokotan-arisa-komatsu/.216975); Steam pictures: [Ace Attorney](https://store.steampowered.com/app/787480), [Steins;Gate](https://store.steampowered.com/app/412830), [Vesperia](https://store.steampowered.com/app/738540), [Guilty Gear Strive](https://store.steampowered.com/app/1384160). The numbers that do not say that they are measured are ours, to start from.
