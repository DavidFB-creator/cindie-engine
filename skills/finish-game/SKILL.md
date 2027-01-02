---
name: finish-game
description: Gets a game to its end and proves it - what to cut, the order of the last days, and a script that does the last look. Use it when a game is nearly done, when it never ends, and before saying "done". Not for the shop (releasing).
license: MIT
compatibility: Its scripts need Python 3.10 or later, and nothing else
---

# Finish it

A finished small game is worth more than a big one that is nearly there. What is missing at the end is never what one wants to do: it is the pause, the volume, losing, and starting again.

## The order

1. **Say what "done" is,** as things that are seen: "from the title, somebody wins in 8 to 12 minutes, loses, and plays again". It is **Done when**, in `PLAN.md`. If it is not written, write it now.
2. **The whole game, though it is ugly:** title, playing, winning, losing, again. Before the second level.
3. **Close the door to new things** when a third of the time is left. What you think of from now on goes in a list for the next game.
4. **Cut what is half done.** A whole thing each time, and never a bit of each. First what nobody would miss: a second kind of coins, a map to choose levels, what is unlocked, scenes. Never the pause, the volume, the end, or playing again.
5. **The last look:**

```sh
python scripts/last_look.py path/of/the/game
```

It builds it, plays its tests, opens it at other sizes and in all its languages, presses each button of the first screen, and has it played by somebody who presses anything. In *Xbox*, that is what fails the most: 38 of each 100 that are sent back close on their own. It takes a minute, and with `--quick`, some seconds: then it can be done each day.

6. Put right what it says, from what closes the game to what is only ugly, and **run it again**. A mend breaks things too.
7. **Play it once from the title to the end, without touching anything by the door,** and once losing on purpose.
8. Stop. Say what is proved, what is not, and what only a person can tell.

## What is said, and what proves it

| You say | It is true if |
|---|---|
| it can be finished | a bot gets from the title to the end, with three seeds, **with the code of now** |
| it starts again clean | two games in a row begin with the same values |
| it holds | `last_look.py` presses anything, and it goes on |
| it saves | it is saved, everything is changed, it is read, and it is as it was: `saving` |
| it goes smoothly | `measure`, at the worst moment: `performance` |
| it opens in other computers | `package`, which opens it in a clean folder |
| it is fun, it is understood, it sounds good | **nobody has proved it.** Write `[?]`, and ask a person |

There are three answers, and not two: it is, it is not, and **it cannot be known from here**. The third one is an honest one. Whoever reads "all done" and finds the pause broken does not believe the rest.

## Why it does not end

| What happens | What to do |
|---|---|
| new ideas are nicer than menus | to the list of the next game. There they do not get lost |
| "I will begin again, now that I know how" | no. It is the code that works. *Spelunky*'s author says it of himself: to begin again feels like moving, and it is not |
| the last tenth lasts as long as the rest | it is so for everybody: count it from the start |
| there is a bit of everything and nothing is whole | what is whole stays; the rest goes |
| it was too big | take out until it is another, smaller game. *Into the Breach* threw away six of each ten things of its plan: cities, a tree of inventions. What was left was the game |
| it is not good, and no one dares to say so | one minute, finished: if it is not good either, the next game. Write what you have learnt |

## The last things, which nobody remembers

- [ ] Closing the window in the middle, and opening it again.
- [ ] The gamepad is unplugged while playing: it pauses.
- [ ] The first time, with nothing saved; and the second time.
- [ ] It can be left from everywhere, and with the gamepad too.
- [ ] Nothing of trying is left: keys that give lives, texts that say "test", the `.id` of an example.
- [ ] Who has made it, and with what: `assets/open/CREDITS.md`.
- [ ] The version, in `main.c` and in `CMakeLists.txt`.

From: [Finishing a game](https://makegames.tumblr.com/post/1136623767/finishing-a-game), by Derek Yu; [what was cut from Into the Breach](https://pcgamer.com/into-the-breach-originally-had-city-building-and-tech-trees-creators-reveal); why games are sent back in [Xbox](https://learn.microsoft.com/gaming/gdk/docs/store/policies/console/console-topfailingtestcases) and what [Steam](https://partner.steamgames.com/doc/store/review_process/build) looks at. A third of the time, and the order of what to cut, are ours.

Also: `playtest` for bots, `change-game` to mend without breaking, `releasing` to give it.
