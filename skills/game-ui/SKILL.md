---
name: game-ui
description: Screens that are read at once and look like the game - menus, points, bars, options, inventories, end screens, transitions, phones. Use it for any screen with text or buttons, or when something does not fit or cannot be read. Not for the words themselves (writing).
license: MIT
---

# The interface

It is not beside the game: it is the first thing that is seen, and what is touched between one game and the next. A good one is not noticed.

## The pieces

| For | Use |
|---|---|
| how it all looks | `ui_style`, once, in `start()`. `ui_style_from(panel, letters, accent, focus)` makes a whole one from four colours |
| buttons, switches, sliders, choices, bars, tips | `draw/widgets.h` |
| anything else that is pressed | `ui_area()`, and you draw it. Then `ui_name()`, so that agents and tests know what it is |
| the saved games | `ui_saves()`, with `base/save.h`: what each one says, when it was, and erasing it, which asks first |
| the screen of options | `ui_options()`: volumes, full screen, less motion and language, already done; and the controls, if the game has any in `Game.controls` |
| where things go | `base/layout.h`: cut pieces from the screen |
| how they come in | `come_begin()`, `motion()` |
| from one screen to another | `transition_start()` and `transition_draw()` |
| which button is pressed for each thing | `prompt_text()`: drawn, and those of what is in the hands. Never written |

`examples/interface/main.c` has all of it, in four styles, and also on a phone. Start by reading it.

## Before drawing

1. Write **what the player wants to do** on this screen. One thing. That is the big button, with `main` as true; there is only one.
2. Write what they need to know in order to do it, from the most to the least. The first is seen without looking for it; the third is asked for.
3. Take away the rest.

## While playing

- Only what changes what you do now. The points in small, the life where one looks when hurt.
- Always in the same corner. Never under where the hands go on a phone.
- When something changes, **it is noticed there**: the number runs with `count_to()`, the bar leaves a trace, the icon jumps.
- Better in the world than on top of it: a character that limps says more than a bar.

## Menus

**The first screen is the cover of the game.** Before drawing it, read `references/menus.md`: six ways of doing it that are not a list of boxes, with their code in `examples/menus`.

- From opening the game to playing, two presses at most.
- The same button always does the same. `input.back` always goes back, from everywhere.
- What is selected is seen from the sofa: another colour is not enough. `ui_style.focus` does it.
- When a screen opens, something is already selected: `ui_select()`. When it closes, it goes back to where it was.
- What cannot be done yet is seen, and says why. The only thing that is not there is going on with a game, on the first screen, when there is none.
- **Undoing is better than asking.** What is asked every time is answered without reading. Ask only for what cannot be brought back and is done now and then; for selling, moving or throwing away, a button to undo it.
- When you ask, the answers say what they do, "Delete it" and "Keep it", and the one that is selected is the one that loses nothing.
- The names of the buttons are what will happen: "Delete the game", and not "OK".

For menus that people remember, as those of *Persona*, `references/character.md`: ten rules, how long each thing lasts, and how to build it.

Pausing, a bag, a map, a shop, the end of a level, and sixteen ways of showing the life and the points, with how much of the screen each one takes: `references/kinds.md`.

## How it moves

| | Seconds | Curve |
|---|---|---|
| a button answers | less than 0.1 | it already does |
| something comes in | 0.2 to 0.3 | `EASE_OUT` |
| something goes out | 0.12 to 0.2, faster than it came in | `EASE_IN` |
| several things come in | each one some 0.05 after the last: `motion_turn()` | |
| from one screen to another | 0.65 in all, and 0.4 between menus, with `transition_style`. Which one, and for whole moments such as a battle or dying, `references/transitions.md`. Nothing can be pressed while it covers: `transition_busy()` | |
| a prize | up to 1, and it can be skipped | `EASE_BACK`, `EASE_SPRING` |

```c
since_open += input.dt;
for (int i = 0; i < 3; i++) {
    Rect place = rect_top(&menu, 74);
    come_begin(COME_LEFT, place, motion(EASE_OUT, since_open, motion_turn(i, 3), .25f));
    if (ui_press(B_FIRST + i, rect_inset(place, 6), text_get(NAMES[i]), i == 0)) {
        transition_start(TRANSITION_BANDS, rect_middle(place), ui_style.accent, SCREENS[i]);
    }
    come_end();
}
```

- What comes from a place goes back to it. Onwards from the right, backwards from the left: `TRANSITION_BANDS` and `TRANSITION_BACK`.
- **One** movement for each thing. If it slides, turns and shines, it only bothers.
- Whoever plays never waits for an animation the second time that they see it.
- `settings.calm` already takes the big movements away, if you use these pieces.

## It can be read

- `ui_style.size` of 22 is good; 18 is the least on a computer, 26 on a television, and 32 on a phone for what is read, with 26 for the rest. Titles, twice as big as the rest.
- `color_contrast()` of 4.5 at least between letters and what is behind them, and 3 if they are big.
- Two sizes of letters and two weights on each screen. Not five. Which letters, and what each kind says: `references/letters.md`.
- **In another language, a button can need three times as much**, and a paragraph, a third more: leave them room, and try them all.
- **Letters that the player can make bigger**, 1, 1.25 or 1.5 times, which multiply `ui_style.size`. It is what leaves out the most people when it is missing. See `accessibility`.
- Long texts: 80 letters in each line at most, to one side and not in the middle, and never whole sentences in capitals.
- The letter inside a drawn button is a letter too: if it is smaller than the least, draw the button bigger.
- Everything is lined up with something, and the gaps are always 8, 16, 24 or 40.

## Any screen

Drawing icons, or the buttons in your own style: `references/icons.md`.

Read `references/screens.md` before deciding where things go. The short version: cut everything from `layout_screen()`, never write 1280 or 720, and look at it in these five:

`1280x720`, `1280x800` (handheld consoles), `1000x700`, `2560x1080` and, if `.tall` is true, `540x960`.

## Little text

This is the short version. For names, dialogues, errors and translations, `writing`.

- Take away half of the words, and then half again. Buttons have one or two.
- The buttons are drawn, not written: `"{across}   {ok}"`.
- No sentences that say what is already seen, nor how something obvious is used.
- Errors: a short title, and one line with what can be done.
- Write as somebody who talks to a friend. Read it aloud: if you would not say it, do not write it.

## Check it

When `play` answers with a picture, it also says which texts cannot be read. Do not leave any: people do not say that a game is badly made, they close it. If one is on purpose, such as a card behind another one, leave it and go on. It does not know if it is nice, nor if it is understood: that is still for you.

- [ ] With the arrows alone, all of it can be reached, and never does what is selected get lost: `play` with `down` ten times, and look at `selected`.
- [ ] With the mouse alone too, and with a finger: nothing smaller than `layout_finger()`.
- [ ] The five sizes. Nothing cut, nothing over something else.
- [ ] The three languages.
- [ ] A picture with `film` in the middle of a transition: it is understood.
- [ ] Somebody who has never seen it starts a game without asking.
