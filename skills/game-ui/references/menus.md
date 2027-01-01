# The first screen

It is the cover of the game, and it is seen each time. A list of boxes over a picture says "I am any game". `examples/menus/main.c` has six that do not, for six games that do not exist: open it and go through them with Q and E. The same four things can be chosen in all of them.

## One idea, and only one

Look at what your game is about, and choose where the menu comes from:

| The menu is… | In the example | It is good when |
|---|---|---|
| **a place** of the game, and the choices are somewhere in it | a cable car that stops at each one | the world is what is best in it |
| **a poster**: letters, very big, and two colours | words cut in white, over black and red | it has attitude, or there is nobody to draw |
| **a thing** that whoever plays would use | the board of a station, with its letters that turn | it is about a job, a machine or a time |
| **a hand**: each choice is a piece that is played with | four cards | it is played with pieces: cards, dice, tiles, tools |
| **a gesture**: to choose is already to do something of the game | the dial of a safe | the game is one gesture that is done over and over |
| **a list, well made**, in the same style as everything else | the one of the engine, in pixels | it has to be quick, or there are more than six choices |

Say it in a line before drawing: "you choose by turning the dial of the safe". If you need two, there are two ideas: keep one.

Then:
- **Not the same one as the example, with another colour.** The dial is there because that game is about safes. What does yours have in its place? A game about moving house: boxes with what is inside written with a marker. One about bread: the shelves of the oven.
- **The game, darker, behind a title and a button, is not a first screen.** It is what comes out when nobody has decided anything, and agents do it nearly always: enemies and doors are half seen under the letters. Draw it for itself, over nothing else.
- **The title is part of it.** It is not a text on top: it is on the sign, on the box, on the wall. As big as a third of the screen.
- **Two or three colours**, those of the game, and one of them only for what is selected.
- **What is behind moves a little**, and never where it has to be read.
- **It changes with whoever plays**, if it is cheap: the place where they left it, the pieces that they have found, the hour of the day.

## And it has to work as the simplest one

What is drawn is free; what is under it is not. Put an `ui_area()` under each choice and `ui_name()` after it, and it works with the arrows, a gamepad, the mouse and a finger, and agents can read it:

```c
float hot, press;
if (ui_area(B_PLAY, area, &hot, &press)) { ... }  // pressed
ui_name(B_PLAY, text_get("play"));                // what it says, for whoever does not see it
// and here you draw it: hot goes from 0 to 1 when it is selected, and bounces a bit; press, when it is pushed in
```

- **What is selected is told apart with three things at once**: its place or its size, its colour, and something that goes to it (a cabin, a mark, an arrow).
- The areas do not turn: when what is drawn is tilted, make them a bit bigger, and with a gap between them.
- The arrows go to what is nearest that way. In a slope or in a circle, try all four from each one.
- The first one is what nearly everybody wants: go on, if there is a game to go on with; if not, a new one. "Go on" is not there if there is nothing to go on with; anything else that is closed is seen, and says why.
- Four choices, five at most. The rest goes inside another one.
- It comes in within half a second, and can already be pressed.
- "Press any key" is one more screen between them and the game. Leave it out.
- With `settings.calm` it stays still, and is still nice.
- Letters over a picture are not read. Give them a sign, a ribbon, or a part with nothing behind.
- In Spanish and Catalan it is longer: make it smaller if it does not fit, with `text_width()`, and look at all three.

## The other screens

They are from the same hand: if the first one is a board of trains, a pause is "delayed" on that same board, and losing is "cancelled". The options can be the ones of the engine, `ui_options()`, with your `ui_style`: nobody remembers a game for its options, but everybody notices if they are missing.

## Look at it

- [ ] A small picture of it, as in a shop: is it known which game it is, and could it be any other?
- [ ] With all of its texts taken away, does it still say something?
- [ ] From each choice, the four arrows: none gets lost.
- [ ] Half a second after opening it, and in the middle of a change: `film`.
- [ ] The three languages, and `1000x700` and `2560x1080`.
