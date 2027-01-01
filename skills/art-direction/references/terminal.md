# Text terminal

The screen *is* the machine in the story, and the world is made of letters; it feels lonely, tense and clever.

## Look at

- **Duskers**: 72 to 86 % is one near-black. The console sits low on the right (measured). The interface is the player's own screen, one to one, and works with only the keyboard.
- **Stone Story RPG**: 96 to 99 % black. Outlines made of `/ \ _ ( )`; near things are white, far ones, two or three greys (measured). It began as black on white, and players asked to turn it over.
- **Cogmind**: map, log and lists in thin green frames; fire is cells filled with yellow and orange. Each cell has one colour in front and one behind.
- **Hacknet**: three columns, and another colour for each theme.

## Rules that make it

- One grid for all: cells of 16 × 24, so 80 × 30. Nothing between two cells, nothing turned.
- One letter for each cell, one colour in front, one behind.
- 75 to 90 % of the cells are empty.
- Each letter means one thing in the whole game: `#` wall, `+` door, `@` you.
- Four strengths: dead, old, normal, and swapped. Swapped, a dark letter on a full cell, is only for what is chosen or dangerous.
- At most three signal colours over that.
- Three zones that never move: world, log, line of orders.

## Colours

Phosphor green has been seen too often. Take a black with a tint, and a cold or dirty white. Example, **a pot of mussels with parsley**:

| Hex | Role |
|---|---|
| `#0F0D07` | glass: shell, wet |
| `#322E1D` | ground dots (1.4:1): only atmosphere |
| `#817A53` | old lines, far things (4.5:1) |
| `#C1C9CB` | normal text: the shine of the shell (11.5:1) |
| `#87AB3B` | you, and what you type (7.3:1) |
| `#D9874A` | danger, always in a filled cell (7:1) |

## Light and depth

No lamps: light is how strong a letter is. Near `#C1C9CB`, then `#817A53`, then `#322E1D`. What is out of sight stays drawn as it was last seen, in the old colour.

## Letters and menus

All letters equally wide: **IBM Plex Mono** to read a lot, **VT323** or **Share Tech Mono** for the world (OFL). Text at 20 units or more. Menus are lists with a number or a letter before each line; the chosen one, swapped. Typing is never needed: offer the orders ready made too.

## How it moves

Text comes out at 60 letters a second, and all at once if a key is pressed. Things jump from cell to cell, without sliding. The cursor blinks each .5 s; with less motion, it stays. Fire and water change letter 6 times a second. A blow: its cell swapped for .08 s.

## How to draw it

Steps 1 to 5: drawn with it, and looked at.
1. **Cell:** `text_draw` of one letter, size 22, `ALIGN_CENTER`, at x × 16 + 8, y × 24 + 12. So any typeface keeps the grid.
2. **Cell behind:** `draw_sharp_rect` of 16 × 24, before the letter.
3. **Frames:** `draw_sharp_rect`, 2 units thick, through the middle of the cell.
4. **Glass:** `curve` .25, `lines` .25, `corners` .25. With long texts, `lines` .1.
5. **Phosphor:** `bloom` .35 from .45.
6. **Trail:** keep the last letter of each cell, and draw it in the old colour for .3 s.

## Goes well / badly with

Well: horror, hacking, exploring, role-playing by turns, stories, one person alone. Badly: fast aiming, small children, phones, anything cute.

## What gives it away

- *Green rain of letters:* each letter on the screen has to be true in the game.
- *Smooth icons and soft shadows over the text:* make them with cells.
- *So much glass that nobody can read:* `lines` under .3, and let it be turned off.
- *A picture passed through an ASCII filter:* draw outlines by hand, with few letters.

From: [The artist of Duskers](https://bmauro.artstation.com/projects/NGaKWb), and [its designer](https://gamedeveloper.com/design/road-to-the-igf-misfits-attic-s-i-duskers-i-); [Stone Story, by its author](https://gamedeveloper.com/business/road-to-the-igf-martian-rex-standardcombo-s-i-stone-story-rpg-i-); [Cogmind, by Josh Ge](https://gamedeveloper.com/design/-play-87-interview-with-josh-ge-creator-of-cogmind); [Mussels](https://commons.wikimedia.org/wiki/File:Mussels_cooked_on_white_wine_and_cream_02.jpg), danger colour lightened; Steam screenshots, measured: [Duskers](https://store.steampowered.com/app/254320), [Stone Story](https://store.steampowered.com/app/603390), [Cogmind](https://store.steampowered.com/app/722730), [Hacknet](https://store.steampowered.com/app/365450). The numbers that do not say that they are measured are ours, to start from.
