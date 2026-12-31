# Several people on the same computer

**The loop:** see the face of whoever is beside you.

## Made with

- Gamepads: `on_step` and `on_pad_button`, in `Game`, say which gamepad it was; `input_stick(dev)` is where each one points. 0 is the keyboard.
- Whoever presses comes in, and whoever unplugs does not stop the rest: `on_pad_removed`.
- For each one a colour **and** a shape, and their place on the screen always the same.

## First numbers

| | Start from |
|---|---|
| a round | 20 to 60 s |
| to win | 3 rounds |
| rules | the ones that can be shouted in five seconds |

They are where to start: change them while you play.

## What goes wrong nearly always

- Whoever has lost waits. Let the rounds be short, or let them annoy the others from outside.
- The best one always wins. A bit of chance, and more help for the last one.
- It is not known who is who. Say it at the start of each round, with a jump and their colour.

## The smallest one that is already fun

Two people, one button each, 20 seconds.

**With phones instead of gamepads:** `phones/phones.h`, a module, and `examples/floe`. What everybody looks at goes on the big screen; `phones_draw_code()` is what they point their camera at, big, and with the address under it for whoever cannot. A phone only has what that person needs now, with few and big buttons, because nobody looks at it. A sentence, a stick, a choice or a place to write: one thing at a time. What is secret, such as a word or some cards, is what phones do best.

From another computer, instead of beside you: `online`.

Also: `game-feel`, `game-ui`.
