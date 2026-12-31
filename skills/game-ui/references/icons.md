# Icons

A set of icons drawn by you, for this game, is worth more than any that is downloaded: it is one of the first things that gives a game its own face. In this engine an icon is a function of ten lines.

## The rules of a set

Decide them once, write them at the top of the file, and do not break them in any:

| | For example |
|---|---|
| the place | all of them in a square of 100, with its middle at 0, 0, and nothing out of 45 |
| the line | 9 wide, with round ends; or no line, and only shapes |
| the corners | all of them round, or all of them sharp |
| the colours | one, and another one at half strength for what is behind |
| the weight | seen from afar, all of them are as heavy: none is a hair, none is a stain |

## How to draw one

1. **One idea.** What is it told by, if only three lines could be drawn? A key is a ring and two teeth. A heart, two circles and a point.
2. Start with the shapes: `draw_circle`, `draw_round_polygon`, `draw_rect`. Lines later, and only the ones that are missed.
3. Look at the whole set together, big, and then at 24 units. What cannot be told at 24 has too much in it: take something away.
4. Two that look alike? Change the outline of one, and not a detail inside.

```c
/** The icons of this game: 100 x 100 around 0, 0, lines of 9, all round. */
static void icon_key(Color c) {
    draw_ring(-16, -10, 17, 9, c);
    draw_line(-3, 3, 30, 34, 9, c);
    draw_line(20, 25, 31, 14, 9, c);
}
static void icon_bag(Color c) {
    draw_round_polygon((Vec2[]){{-26, -6}, {26, -6}, {32, 34}, {-32, 34}}, 4, 12, c);
    Vec2 handle[13];
    draw_stroke(handle, curve_arc(handle, 0, -10, 15, 20, PI, 2 * PI, 12), 9, c);
}
/** Draws one, as big as it is asked for. */
static void icon_at(void (*icon)(Color), float x, float y, float size, Color c) {
    transform_push();
    transform_move(x, y);
    transform_scale(size / 100, size / 100);
    icon(c);
    transform_pop();
}
```

They can move, and a movement explains what no drawing can: the sticks of the engine lean to where they have to go. The bag jumps when something goes in, the key turns when it is used. Give the function a number from 0 to 1.

## The buttons of the gamepad, in your style

`prompt_text()` already draws them for all the gamepads, and `src/draw/prompts.c` is a good example of a set. If yours is a game of paper, of pixels or of chalk, draw your own with `prompts_own`, all of them or only some:

```c
static float my_buttons(Prompt what, PromptWith with, const char *key, bool draws) {
    if (what != PROMPT_OK || with == WITH_KEYBOARD) {
        return 0; // the engine draws it
    }
    if (draws) { // 1 high, its left side at 0 and its middle at 0
        draw_circle(.5f, .04f, .5f, COLOR_INK);
        draw_circle(.5f, 0, .46f, COLOR_PAPER);
        draw_circle(.5f, 0, .2f, COLOR_ORANGE);
    }
    return 1;
}
// in start(): prompts_own = my_buttons;
```

What cannot change is what they mean: the cross is below, the circle is on the right, and each brand has its colours and its letters. Whoever plays knows them by heart.
