---
name: controls
description: Which key and which button does what, for each kind of game, and how they feel - sticks, aiming, touch, several people, phones as gamepads. Use it before the first thing moves, or when a game is awkward to play. Not for how high it jumps (game-feel).
license: MIT
---

# The controls

It is the only thing that the player touches. A button too many is noticed in the first minute, and a bad place for a button, for ever.

## The order

1. **Write what there is to do.** More than six things? Join two, or take one out: `references/one-button.md` has eleven ways of doing several with one. *Downwell* gave itself three buttons at most, and so jumping and shooting became the same one.
2. **Mark what is done at once,** such as running and jumping. Two things at once never share a finger.
3. **Give each one its place,** from the table.
4. Put all of it in `Game.controls`, and ask with `control_pressed()` and `control_down()`. Then people can change it, and `{jump}` in a text draws the right one. What is held, with `.holds = true`.
5. **Play it whole with the keys alone, and whole with the gamepad alone.** Then with a finger, if it is for phones.
6. Change them all, and finish it again.

## What goes where

| Kind | Keys and mouse | Gamepad |
|---|---|---|
| platforms | arrows; C or Space jump, X dash, Z or Shift hold on | A or Y jump, X or B dash, any shoulder holds on. *Celeste 64* |
| two sticks | WASD, the mouse aims, left shoots, Space dodges | the right trigger shoots, the left ones do the rest. **Nothing on A B X Y:** the thumb is aiming |
| action, from above | WASD; left or J hit, Space dodge, E use | X hit, A or B dodge, Y use |
| fighting | arrows; A S D over Z X C | the cross; X Y RB over A B RT. *Ikemen GO* |
| racing | arrows; V slide, N boost, Space throw | RT, LT and the left stick; RB slide, A throw. Keys of *SuperTuxKart* |
| puzzle on a grid | arrows; X act, **Z undo, R again** | A act, B undo, Y again. Keys of *PuzzleScript* |
| building, with a pointer | left puts, right takes out, wheel for near and far, 1 to 9 choose, R turns | the stick moves the pointer, and it sticks to things; A puts, Y takes out. Keys of *Mindustry* and *Factorio* |
| cards | click or drag; 1 to 9 a card, E ends the turn | the cross chooses, A plays, B goes back, Y ends the turn |
| by turns | arrows; Space waits, 1 to 6 things | A attack, X things, Y bag |
| one button | Space, a click, and any key | any of the four |
| to the beat | arrows, or D F J K | the cross and the four |
| a party | one or two keys for each one | a stick and a button |

Always: `input.pause` pauses, `input.ok` accepts, and `input.back` goes back. The first two columns without a game are what is usual, and not something that we have read.

- On the keyboard it is the **place** that matters, and not the letter: in France, where the W is, there is a Z. `SDL_SCANCODE_W` is the place, and `{jump}` says what their key says.
- Many keyboards lose the third key of some threes. For two on one, apart, and with few.

## How they feel

| | Start from |
|---|---|
| a press that comes early still counts | 0.1 s: `game-feel` |
| a stick at rest | the engine already does it: still up to 0.2, and then little by little from nothing |
| walking straight is easy | within 8 degrees of an axis, on the axis |
| aiming with a stick | slower near the middle: `push * push`. Turning 90 degrees, 0.3 s |
| held, or only pressed | 0.25 s. And what a short press does is not needed for the long one |
| pressing twice quickly | 0.25 s, and never as the only way |
| from pressing to seeing it | one picture of the game. 0.1 s more already makes people play worse |

**Help for aiming is better seen.** In *Relic Hunters Zero*, when it was hidden, people felt that the aim moved on its own. Now it jumps to whoever is in front, and the mark changes colour: and they like it. It can be taken off.

```c
// the one in front whose line is nearest; it is let go later than it is taken, so that it does not tremble
float miss = SDL_fabsf(aim.x * to.y - aim.y * to.x);           // from the line of the aim, not in degrees: what is far is small
if (to.x * aim.x + to.y * aim.y > 0 && miss < foe->radius * (foe == taken ? 2 : 1.5f) && miss < best) { best = miss; next = foe; }
```

## With a finger

`input_move()` and `input.ok` already work: see `references/screens.md` of `game-ui`. And then:

- **Few things.** *Descenders* had a button for everything on the phone; it ended with two sticks.
- A soft stick is good for wandering, and bad for a narrow way: in a test with 12 people, with four arrows they went off it twenty times less.
- What is pressed often, near the thumb, 15 mm wide at least; the pause, above, far from both.
- The finger hides what it touches: what happens is shown around it.

## Several people, and phones

- On one computer: gamepads first. Two on one keyboard, WASD with F and T, and the arrows with L and O. In *Overcooked*, two share a gamepad, a half for each.
- **Who is who** is seen in the hero, and stays: a colour and a shape.
- If a gamepad is unplugged, it pauses, and says whose it was.
- **The phone as a gamepad,** `modules/phones`: it is not looked at while playing. From one to four big buttons, or to swipe. What has to be looked at goes on the big screen. To draw, to write or to choose, one thing at a time.
- It arrives late, up to 0.1 s: nothing that asks for more precision than that.

## What goes wrong nearly always

| What is seen | What to do |
|---|---|
| ten keys for three things | the table |
| only the keys have been tried | once whole with each one |
| accepting in the menu also jumps | a press is for one thing: begin half a second later, or wait until it is let go |
| coming back to the window, the hero runs alone | the engine lets go of everything: if you keep what was held, let go of it too |
| the mouse goes quicker in some computers | what the mouse moves is a distance: **without** `dt` |
| "press Space", with a gamepad in the hands | `prompt_text()` |

## With one hand

Nothing that needs both sticks, two buttons at once, or holding for long. The game can shoot on its own, and both sides of the keyboard can move. It is not only for whoever has one: also for whoever holds a baby. More, in `accessibility`.

## Check it

- [ ] A bot that wins only with `hold` and `tap`, and another one with each `control`.
- [ ] `use xbox` and `use playstation`: nothing on the screen says a key.
- [ ] All of them changed for others in `ui_options()`: it is finished all the same.
- [ ] `tap jump` 5 steps before the floor jumps; 9 before, it does not.
- [ ] What can be done at once, at once: `hold right`, `control run` and `tap jump`.

Only a person knows if a thumb gets tired. Ask after half an hour, and ask somebody with small hands.

From the code of [Celeste 64](https://github.com/ExOK/Celeste64/blob/main/Source/Data/ControlsConfig.cs), [Ikemen GO](https://github.com/ikemen-engine/Ikemen-GO/blob/develop/src/resources/defaultConfig.ini), [SuperTuxKart](https://github.com/supertuxkart/stk-code/blob/master/src/input/keyboard_config.cpp), [PuzzleScript](https://github.com/increpare/PuzzleScript/blob/master/src/js/inputoutput.js) and [Mindustry](https://github.com/Anuken/Mindustry/blob/master/core/src/mindustry/input/Binding.java), and the keys of [Factorio](https://wiki.factorio.com/Keyboard_bindings); [two sticks](https://gamedeveloper.com/design/everything-i-learned-about-dual-stick-shooter-controls), [Downwell](https://www.thumbsticks.com/gdc-2016-ojiro-fumoto-on-polishing-downwells-gun-boots/), [Descenders](https://www.gamedeveloper.com/game-platforms/deep-dive-creating-the-touch-controls-for-descenders-on-mobile), [Overcooked](https://mcvuk.com/development-news/the-develop-post-mortem-overcooked/), [phones as gamepads](https://www.gamedeveloper.com/design/airconsole---using-smartphones-as-controllers), [arrows or a stick](https://www.yorku.ca/mack/hcii2022a.html), [what being late does](https://web.cs.wpi.edu/~claypool/papers/nav-chi-22/paper.pdf) and the [guideline of Xbox](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107). Numbers without a name are ours.

Also: `game-feel`, `accessibility`, `game-ui`.
