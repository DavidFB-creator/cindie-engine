# Any screen

## How it works here

The space of the game is 1280 x 720 units, and always fits. A screen with another shape **shows more**, at the sides or above and below:

| | |
|---|---|
| `view_area` | all that is seen. What is behind goes up to its edges |
| `safe_area` | without the notch, the round corners or the edge of a television. What is read or touched goes here |
| `layout_screen(margin)` | the same, with a margin: start from it |
| `design_size` | 1280 x 720 or, on a tall screen and if the game has said `.gfx.tall = true`, 720 x 1280 |

```c
Rect screen = layout_screen(40);
if (layout_tall()) { // it needs .gfx.tall = true in the Game; a phone: one over the other, and the buttons where the thumbs are
    points = rect_top(&screen, 90);
    buttons = rect_bottom(&screen, 260);
} else { // side by side
    points = rect_left(&screen, 280);
    buttons = rect_right(&screen, 220);
}
board = rect_place(screen, side, side, .5f, .5f); // what is left is for the game
```

To try it: `size: "540x960"` in `start`, or `--size 540x960`; and `--safe 0,90,0,60` is as if there were a notch of 90 pixels above and 60 below.

## Each device

| | What changes |
|---|---|
| **Computer** | mouse, keyboard and gamepad, and people change from one to another in the middle. Windows of any size, screens of 21:9 |
| **Handheld console**, such as Steam Deck | 1280 x 800, small and near. The smallest letter, 9 pixels, and better 12. All of it with the gamepad, also writing. A name is not asked for, or is written with your own letters on the screen: Valve does not let it need a keyboard. Ours: it opens in full screen, and saves at any moment |
| **Television** | far away. Letters of 26 or more, few things, and nothing important in the 5 % of the edges. Only a gamepad |
| **Phone** | letters of 32. Fingers: 48 dp for each thing, `layout_finger()`, with 8 between them. A finger hides what it touches: what it says goes above. The bottom third is what the thumbs reach. Games of a minute, that stop on their own if somebody calls |
| **Tablet** | nearly square, 4:3. Neither of the other two fits as it is: look at it |

## The controls on a touch screen

- There is nothing to do for it: if the game asks for `input_move()`, a stick comes out where the left thumb goes down, and touching on the right is `input.ok`. If it does not, and there is no button on the screen, `input.ok` is touching anywhere. Buttons are always buttons.
- If it is played by touching things or dragging them, `touch_plays = TOUCH_NOTHING`, and the finger is only a mouse.
- With one hand is better than with two. Move only, and let the game shoot: see `examples/neon`.
- `input.using_finger` says if the last thing was a finger. Then no tips "when the mouse is over", because there is no over.

## What to say of each button

Do not write "press Space": whoever holds a gamepad has none, and nobody reads. **Draw it**, with `prompt_text()`: `"{move}   {ok}"`. It is keys, letters of Xbox, symbols of PlayStation or a finger, by what was pressed last.

- `{move}` is the left stick, `{aim}` the right one, and `{l3}` and `{r3}` are to push them in. They move as they have to be moved, so they need no word. Also `{lt}`, `{rt}`, `{l}`, `{r}` and `{pad}`.
- Put them where the thing happens: `{x|E}` over the door, when the hero is beside it, and nothing before.
- At the start, only what is needed in the first seconds, and it goes away as soon as it has been done once.
- No word beside it if the place already says it. `{ok}` over a ledge is enough.
- Try them all: `use playstation`, `use xbox`, `use fingers`... in `play`.

## What this engine reaches today

Windows, Linux, which includes Steam Deck, Mac, Android and iPhone. The phones have only been tried in an emulator and in a simulator, so ask for a real one before giving a game to people. SDL, which it is built on, also works on consoles, with a contract with each maker, but **this engine has not been tried there**.
