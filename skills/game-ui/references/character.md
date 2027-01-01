# Screens with character

For when the menus have to be remembered, as those of *Persona* or *Metaphor*. What makes them so is not that they lean: of four of those games, only one leans everywhere, and *Persona 4* hardly does.

## Before drawing

1. **One sentence that decides everything:** "this menu is ___, and moves like ___". A rope of a fishmonger that swings. A seal that comes down.
2. **One material of your world:** water, paint, rope, cloth, ice, wax. Shape, edge, sound and movement come out of it.
3. **One colour, a light one, a dark one and a warning.** 60, 30 and 10 %; the warning once in each screen.

## Ten rules

1. **What is chosen changes in three ways at once:** colour, shape, and size or place. In grey it has to be seen just the same.
2. **The frame may lean; what is read does not.** In *Persona 5* the box of the dialogue is crooked, and its text is straight.
3. **One law for angles:** always the same one, a fan from somebody, or none. Never by chance.
4. **One trick with letters, and only one:** a letter the other way round, an enormous first one, all leaning. In words of fewer than 12 letters, and never in what has to be read.
5. **Three sizes that do not look alike:** 1, 3 and 9. The edge of the screen cuts the biggest one.
6. **A line takes the eye** from who acts to what matters: a rope, a crack, a ray.
7. **Somebody lives in the menu:** a figure, a hand, whoever sells. A silhouette is enough.
8. **Each screen has its own place for things, with the same rules.**
9. **A blow, and then still.** Only one thing goes on moving, and slowly.
10. **The long show is a prize,** and not a toll.

## How long

Measured, picture by picture, in videos of those games:

| | Seconds |
|---|---|
| going from one choice to the next | 0.10 to 0.17 |
| from the turn to the orders | 0.37 |
| opening the pause | 0.25 to 0.65 |
| going into a choice | 0.4 to 0.65 |
| the blow of the whole group, which has to be earned | about 10 |

It does not tire because **the first picture already answers**, the screen is covered before anything is drawn, pieces overlap instead of queueing, and what was chosen does not move while all the rest changes.

To open: cover, from 0 to 0.10; the thing that stays, at 0.10; the figure, until 0.25; the words, 0.03 apart, until 0.40. A press during all that is obeyed, and the movement jumps to its end.

## With the engine

- **A crooked plate:** `draw_polygon()` with four corners, each one moved up to 7 units with a number that comes from its id, and not from chance at that moment: if not, it trembles.
- **A double edge:** the same plate bigger, in black, then in white, then in its colour.
- **Words letter by letter:** `text_width()` of each one, and `transform_rotate()` of up to 4 degrees around its middle. Not in Arabic, nor in others that join: there, the whole word on a plate.
- **A star:** it has dents, so triangles from its middle.
- **A rope:** `curve_quadratic()`, and a `Spring` for each label that hangs.
- **A figure with a shadow of colour:** on a layer, first with `tint`, 8 units away, and then as it is.
- Everything is `motion(EASE_OUT, since, delay, seconds)`: then it can be skipped.
- **With `settings.calm`:** a fade of 0.15 s, and all still, with the same shapes. If it loses its character when it is still, it was only noise. Do it the first day: whoever made those menus says that after it is hard.

## The music goes with it

- At night the song is **slower**, and not only lower: in *Persona 5*, from 129 to 75 beats.
- Surprising the enemy changes the song: a prize that costs one song.
- The menu does not change it: it makes it duller and lower, with `music_lower()`.

## So that it is not a copy

Red, black and white together; stars; letters cut from a newspaper; dots with silhouettes. **More than one of those, and change.** Then cover the name: can it be guessed in which world it happens?

## Look at it

- [ ] In grey, it is known what is chosen.
- [ ] At a quarter of its size, it is known what to do.
- [ ] `color_contrast()` of each pair, over the worst piece behind: 4.5, or 3 if it is big. The yellow lists of *Persona 4* have 2.3.
- [ ] Ten presses in a second are ten steps.
- [ ] Texts 40 % longer still fit.
- [ ] `flashes.py`, of `accessibility`: full red counts more.
- [ ] Open it 50 times in a row. If it bothers you at 20, cut it.

From: [the screens of Persona 5, by who made them, in Japanese](https://www.famitsu.com/news/201711/13145540.html); [those of Persona 3 Reload, in Japanese](https://www.famitsu.com/news/202311/29325647.html); [their director, on why it costs so much](https://kotaku.com/-metaphor-refantazio-persona-5-menu-ui-hashino-1851667088); [when it is too much for some people](https://www.pcgamer.com/games/rpg/persona-and-metaphor-refantazios-ui-designer-is-open-to-accessibility-options-for-players-who-find-the-stylish-menus-overstimulating-that-is-something-we-understand-well-need-to-work-on); [videos of them](https://www.gameuidatabase.com/gameData.php?id=618). Beats were written down by [people who like them](https://www.hooktheory.com). The ten rules are ours.
