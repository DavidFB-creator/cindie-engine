---
name: playtest
description: Plays games made with C-Indie Engine to find what is wrong with them - by hand with the MCP tools, with a bot that plays by itself, or with tests that are repeated after each change. Use it after changing a game, when something fails or only fails sometimes, to know whether a game is too hard or too easy, to balance numbers, or before showing it to anybody.
license: MIT
---

# Play it to break it

Time stands still while you think, and the same steps always give the same result. So a bug that you have seen once can be seen again, and what works today can be checked for ever.

## A look, after each change

1. `start`, and read the answer before the picture: buttons, texts and `values`.
2. Go straight to what has changed. Do not play up to there: `change` puts the hero where you want, and `do ACTION` goes to a level.
3. If the answer says that something is wrong in the picture, that goes first.
4. `play` with `film` if it moves. One picture does not say whether it trembles.
5. Look at what moves on its own during a whole round, with `film: 8`: does anybody walk through a table, or look out of the room? No test sees that.
6. Then break it: press two things at once, press for the whole time, do nothing for a minute, go to the corners, lose with the last life at the moment of winning, press "again" ten times.

After putting somebody far away, a camera that follows takes a second to get there: `wait 1` before the picture. `film` gives its pictures in order, and the last one is how it is now.

`until lives < 3 20` waits until something happens, and says so if it does not.

## When something is wrong

- Make it happen again with as few steps as you can, and only then look at the code.
- Go step by step around the moment: `step 1`, and look at `values`. If what you need is not there, show it with `door_number()`, and leave it there.
- If the game closes on its own, `build` and `start` with `debug: true`.
- Only sometimes? Then it depends on chance, on time or on something that was not put back to its start. Look at `begin()` first: it is nearly always that.
- After fixing it, `save_test`. A bug that comes back is worse than a new one.

## Tests

`save_test` keeps all that you have done since `start`, and what there is at the end. `run_tests` plays all of them again.

- A test is short, and looks at one thing: `coin-gives-a-point`, not `the-whole-game`.
- Use `change` to get there, and `until` instead of counting seconds, so that it does not break when you tune a number.
- If a test fails because you wanted that change, save it again. If you do not know why, do not.

## A bot

For whatever needs a hundred tries, write a bot. `scripts/bot.py` opens a game and plays it from Python, much faster than a person:

```python
from bot import Player

game = Player(ENGINE, GAME)
now = game.play("wait 0.5", "hold 1 0")
while not now["notes"]:                                   # until the game says something with door_note()
    danger = now["values"]["slime_ahead"] < 95
    now = game.play(*(["ok"] if danger else []), "step 2")
```

If there is no game yet, or it has to be built, `Player(ENGINE)` can do that too. A stupid bot is enough: "goes to the right, and jumps if there is something in front". Tell it what it cannot see with a value, such as how far the nearest enemy is. With it you know:

- **if it can be finished**, from the start to the end, after each change;
- **how long it takes**, and where it dies: if it is always the same place, look there;
- **if it is too easy**: the stupid bot must not win a hard level;
- **the numbers**: play with ten seeds and three values of something, and make a table. In a test the seed is always the same, so change it first: `game.change(test_seed=3)`, and then `do begin`. If all the games come out the same, you have forgotten this.

## How hard it is

A perfect bot only says whether it can be done. Give it the mistakes of a person, and it says how hard it is:

```python
from bot import Person, Player

somebody = Person()                       # Person(good=False) has just begun
seen = somebody.sees(now)                 # what was on the screen 0.29 s ago, which is what they know
game.play(f"step {somebody.presses_in(12)}", "ok")    # they wanted to press in 12 steps
```

Play each place a hundred times, with another `seed` each time, and write down **how often it gets through each one**, and not only how far it gets. Flat is always the same; going up is a game that grows; one that is far over the others is not fair. In a study with people, what this said was harder also was for them nearly eight times in ten. In `examples/caves`, jumping the first hole at the last moment is always done by a perfect bot, 87 times in 100 by who plays well, and 82 by who has just begun.

**Is it long, or only slow?** Of all that it lasts, how much does the bot spend only walking? Over half, with nothing to decide, is too much. What is missing is things to do, and never a slower hero.

As a start: the first time, somebody who does not know the game should last more than 30 seconds, and lose before 3 minutes. If your bot, with a delay of 15 to 25 steps (which is how long people take to react), cannot get through a place in ten tries, most people will not either.

## What you cannot know

Whether it is fun, whether a joke is good, and how it feels in the hand. Say it, and ask a person, if there is one there: `start` with `shown: true` opens a window for them. What you have not tried is not "done": say which it is.
