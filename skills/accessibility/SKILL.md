---
name: accessibility
description: Lets more people play a game made with C-Indie Engine - who does not hear, does not tell colours apart, does not see small letters, cannot hold a button or press quickly, gets dizzy, or could have a seizure with flashes - with what the engine already does, what each game has to do, and scripts that count flashes and compare colours. Use it from the first drawing of any game, before giving one to people, and always when something flashes, shakes or is told only by its colour or its sound.
license: MIT
---

# So that everybody can play

It is not for a few. When *Assassin's Creed Origins* counted, 60 in 100 had put subtitles on. One man in twelve does not tell all colours apart, and everybody plays some day with the sun on the screen, a baby asleep or an arm in plaster. Done from the start it costs hardly anything; at Ubisoft, making letters bigger at the end cost twice as much.

## What is already done, and what is yours

| The engine gives | You have to |
|---|---|
| changing each key and each button: `Game.controls`, and `ui_options()` | use `control_pressed()` and `control_down()`, and never look at keys |
| pressing once what others hold: `.holds = true` | say which ones are held. Never ask for pressing fast: holding is enough |
| less motion: `settings.calm`. Shaking stops on its own | no flashes with it, and scenery that is still. **The rules do not change** |
| the same in both ears, and volumes apart | let nothing be known only by hearing it |
| buttons drawn by what is in the hands: `prompt_text()` | never write the name of a key |
| letters that are measured: `play` says which ones cannot be read | make them bigger, or put something behind them |

## The order

1. **Write what the player has to notice:** danger, prize, being hurt, their turn, the time that is left. Each one in **two ways**, and one of them is not a colour: a shape, a movement, a sound with its drawing.
2. **Flashes.** Never more than three in a second, with any settings. See below.
3. **Letters and contrast.** See below.
4. **Hands.** The whole game with the keyboard alone, and with the gamepad alone. Nothing that has to be held for more than a second without `.holds`.
5. **Time.** If it can be done in your game, how fast it goes: from 50 to 100 %, in tens. It helps more people than an easy mode.
6. **The options are there before the first noise,** and they are kept.
7. **Ask somebody who needs it.** What a program finds are mistakes; it does not say that it is well.

## Flashes

One person in 4,000 can have a seizure with them, and many do not know it until it happens. So it is not an option: **it is safe as it comes**, and the option is only to be more comfortable.

- One at each 0.34 s at most, in each thing, **and in the whole screen**, which has its own count. The other blows push, spark or sound.
- It does not matter how big it is: the rules of television, of the web and of Xbox do not agree on that, and with this it makes no difference.
- No full red that comes and goes, nor wide stripes that move over half of the screen.
- Never write "safe for epilepsy". Nobody can promise it. Write "fewer flashes".

```c
if (time - foe->flashed > .34f && time - screen_flashed > .34f) {
    foe->flashed = screen_flashed = time;
    foe->white = .08f;
} else {
    particles_throw(&SPARK, foe->x, foe->y, 4);
}
```

Go to the worst moment of the game, and count them:

```sh
python scripts/flashes.py path/of/the/game "press Play" "do last_boss" --hold "ok" --seconds 8
```

## Colours

```sh
python scripts/colors.py player=4B8BF5 good=FFC93C bad=E2453C --behind 1E1A2E 8A6F9E
```

It compares each colour with the others, as people who do not see red, green or blue see them, and with the lightest and the darkest thing behind. A red and a green that look nothing alike can be the same one; orange and blue hardly ever are. Changing how light one of them is fixes more than changing its colour. Do not put a filter over everything: change only the colours that mean something.

A switch that helps a lot and is cheap: what is behind, darker and with less colour, and a light line around whoever plays and whatever hurts. *Eagle Island* does it with the same drawings.

## Numbers

| | |
|---|---|
| letters, from the top of an h to the bottom of a g | 12 units on a computer, 17 on a television: about 18 and 26 of size in this engine |
| the biggest that can be chosen | twice as big |
| contrast of letters, and of big ones | 4.5 and 3 |
| subtitles | 2 lines of 40 letters, with who speaks, over something dark |
| what a finger touches | `layout_finger()` |

Bigger letters are a setting of yours: `settings_add("letters", &letters, 0, 2)`, and `ui_style.size = 22 * (1 + .25f * (float)letters)`. Look at all of the screens with the biggest one.

## Check it

- [ ] `flashes.py` at the worst moment, and `colors.py` with what matters.
- [ ] Played **with the sound at 0**: is anything lost?
- [ ] A picture **without colours:** are the good and the bad things known?
- [ ] From the title to the end only with the keyboard; then, with other keys.
- [ ] Each option, one by one: does something change? The ones that do nothing are more common than it seems.
- [ ] With `settings.calm`, the game is the same game.

On the page of the game, say what it has. Some people decide with that whether they can buy it.

From: [the rule of the web for flashes](https://www.w3.org/WAI/WCAG22/Understanding/three-flashes-or-below-threshold.html) and [the one of television](https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.1702-3-202311-I!!PDF-E.pdf), the guidelines of Xbox for [letters](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101), [contrast](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102), [subtitles](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/104) and [flashes](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/118), [Ubisoft](https://news.ubisoft.com/en-us/article/1etr8zW1Vo6XCeh0UM5KJO/how-ubisoft-is-putting-the-spotlight-on-accessibility), [how colours are seen](https://www.inf.ufrgs.br/~oliveira/pubs_files/CVD_Simulation/CVD_Simulation.html), and the [list of everything that can be done](https://gameaccessibilityguidelines.com/full-list/).

Also: `game-ui`, `teaching` for how hard it is, `camera` for who gets dizzy.
