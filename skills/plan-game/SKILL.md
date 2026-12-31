---
name: plan-game
description: Plans a great game before producing it - finding ideas and choosing one, trying the biggest doubt with a toy, deciding how big it is, and writing a plan of one page with a list of what has to be true at the end. Use it before writing a new game, when an idea is vague or too big, when somebody asks for something special and not just one more, or when a game grows without an end.
license: MIT
---

# Plan it before making it

A plan does not make a game fun. It keeps you from spending all the time on one that is not, and from leaving it half made. In [a test of 2026](https://arxiv.org/abs/2610.26098), agents were asked for 50 games, many times over: nearly all of them opened, and only 16 in 100 could be played to their ending. What helped the most was checking what had been asked for, one thing after another, by playing.

**How much to plan:** for a small game, the page and little more, in ten minutes. For a big one, all of this. Never more than two pages: what is written about a game that nobody has played is nearly always wrong.

## 1. Three ideas, not one

Write down now the one that is already in your head, and its name too: it goes in **The first idea that came out**, and it is not one of the three. If you have already given the game a name, it is only for now: an idea that comes after its name is only an excuse for it.

The first idea is the one that everybody has, and the one that you already have in your head while you read this too. Write three that are really different, with one line each, and choose with `references/ideas.md`. If the person already has theirs, do not change it: look for three ways of doing it.

The one that you choose needs:
- **a line:** who you are, what you do over and over, and what stops you.
- **something known and something new.** Without the first, nobody understands it; without the second, nobody remembers it.
- **a headline** that you would press on, and ten seconds of video in your head. If they do not come, there is nothing there yet.

## 2. The biggest doubt, first

Every idea has a question that can bring it down: is it fun to steer only with the wind? are the hits understood with four people? Write it. Then make **a toy** with squares that only answers that, with `new_game`, `build` and `play`, in less than a tenth of the time that you have.

- Decide **before** how you will know: "with the simple bot it lasts from 20 to 60 seconds", "in a minute I have had to choose ten times".
- It works: go on, and keep the numbers that came out.
- It does not: change **one** thing and try again. After three times, take the second idea. That is not losing time: it is what this is for.

You cannot feel whether it is fun, and it is honest to say so. You can count: how often one decides, how long one lasts, whether playing well gives more than playing badly. If there is a person, it is now that their opinion is worth the most: show them the toy, and ask one thing.

## 3. The page

`new_game` has left `PLAN.md` in the folder of the game, with its gaps. If it is not there, copy `references/template.md`. It is part of the game, like its code: fill it in there, and not in notes of your own, because whoever comes after you will need it. There is one already filled in in `references/example.md`: that game does not exist, and it is there for its size and its tone, not to be copied.

What costs the most to get right:
- **What there is, with numbers.** "Enemies" is not a plan; "3 enemies: one follows, one shoots, one blocks the way" is. Each one asks the player for something different, or it is left out.
- **Three lists:** what it must have, what would be nice, and **what it will not have**. The third one is what makes games get finished.
- **How it grows.** What is new in each part, and what gets harder. If nothing new comes after the second minute, it is a toy and not a game.
- **What is boring to make:** title, pause, options, losing, starting again, saving. It is a third of the work, and it is always forgotten.
- **Done when.** Things that can be seen by playing: "losing with one life left shows how many you had caught", and not "good feedback". For each important thing, also what happens when it goes wrong.

Then:

```sh
python skills/plan-game/scripts/check_plan.py path/of/the/game
```

It says what is empty, vague or missing, and `build` reminds you. If the person is there, show them the page before going on: changing a line now costs a minute.

## 4. One piece, as good as at the end

Before making all of it, make **one minute that is finished**: its drawings, its sound, its menu, how it is lost and how it starts again. It is where the style and the real cost come out.

If that minute is not good, more minutes will not fix it. Go back to 2.

Then multiply: if that minute took an hour and the plan has ten, there are ten hours. If they do not fit, **cut whole things**, from the bottom of the list, and not a bit of each.

## 5. While it is made

- Always in this order: what can be lost and won from the start to the end, then what is new, then how it looks. That way there is a whole game at every moment, though it is small.
- After each step, play it and mark what is true in **Done when**, with what you have seen: `- [x] ... -> played: 3 lives, lost at 41 s`. Without having seen it, it is not marked. `check_plan.py` counts them.
- A better idea for this game goes in **Would be nice**. One for another game goes in another file, and stays there.
- If it changes, change the page. A plan that lies is worse than none.
- When one thing depends on another, try them together: that the key is taken and that the door opens can both work, and the game still not be finished.

It is finished when all of **Done when** is marked and somebody has played it from the title to the end and back to the title.

Where this comes from: the [method of Mark Cerny](https://www.slideshare.net/holtt/cerny-method), who asks for a first piece of final quality and a short plan before producing; [Derek Yu](https://makegames.tumblr.com/post/1136623767/finishing-a-game), on how to finish games; and [GMTK](https://gmtk.substack.com/p/how-to-find-amazing-game-ideas), on choosing ideas.

Also: `genres` for the loop and the first numbers, `art-direction` for the look, and `make-game` to make it.
