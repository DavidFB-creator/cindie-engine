---
name: plan-game
description: Plans a game before making it - three ideas, trying the biggest doubt with a toy, and one page with what has to be true at the end, checked by a script. Use it before the code of any game, when an idea is vague or too big, or when a game has been growing for days without an end.
license: MIT
compatibility: Its scripts need Python 3.10 or later, and nothing else
---

# Plan it before making it

A plan does not make a game fun. It keeps you from spending all the time on one that is not, and from leaving it half made. In [a test of 2026](https://arxiv.org/abs/2610.26098), agents were asked for 50 games, many times over: nearly all of them fitted into the engine, only 16 in 100 could be played to their ending, and 4 in 100 had everything right. What they tried, and helped, was checking what had been asked for, one thing after another, by playing.

**How much to plan:** for a small game, the page and little more, in ten minutes. For a big one, all of this. Never more than two pages: what is written about a game that nobody has played is nearly always wrong.

## 1. Three ideas, not one

Write down now the one that is already in your head, and its name too: it goes in **The first idea that came out**, and it is not one of the three. If you have already given the game a name, it is only for now: an idea that comes after its name is only an excuse for it.

The first idea is the one that everybody has, and the one that you already have in your head while you read this too. Write three that are really different, with one line each, and choose with `references/ideas.md`. If what is missing is how it is played, `references/borrowed.md` has one idea from each of some big games, cut down to a week. If the person already has theirs, do not change it: look for three ways of doing it.

The one that you choose needs:
- **a line:** who you are, what you do over and over, and what stops you.
- **something known and something new.** Without the first, nobody understands it; without the second, nobody remembers it.
- **a headline** that you would press on, and ten seconds of video in your head. If they do not come, there is nothing there yet.

## 2. The biggest doubt, first

Every idea has a question that can bring it down: is it fun to steer only with the wind? are the hits understood with four people? Write it. Then make **a toy** with squares that only answers that, with `new_game`, `build` and `play`, in less than a tenth of the time that you have: a few hours for a person, and one sitting for you. Students who made more than [50 games in a term](https://www.gamedeveloper.com/disciplines/how-to-prototype-a-game-in-under-7-days) found that more time did not give better ones, and that the same toy felt better with one sound and one bounce. Give it those before saying no.

- Decide **before** how you will know: "with the simple bot it lasts from 20 to 60 seconds", "in a minute I have had to choose ten times".
- It works: go on, and keep the numbers that came out.
- It does not: change **one** thing and try again. After three times, take the second idea. That is not losing time: it is what this is for.

You cannot feel whether it is fun, and it is honest to say so. You can count: how often one decides, how long one lasts, whether playing well gives more than playing badly. If there is a person, it is now that their opinion is worth the most: show them the toy, and ask one thing.

## 3. The page

`new_game` has left `PLAN.md` in the folder of the game, with its gaps. If it is not there, copy `references/template.md`. It is part of the game, like its code: fill it in there, and not in notes of your own, because whoever comes after you will need it. There is one already filled in in `references/example.md`: that game does not exist, and it is there for its size and its tone, not to be copied.

What costs the most to get right:
- **What there is, with numbers.** "Enemies" is not a plan; "3 enemies: one follows, one shoots, one blocks the way" is. Each one asks the player for something different, or it is left out.
- **Three lists:** what it must have, what would be nice, and **what it will not have**. The third one is what makes games get finished.
- **How it grows.** What is new in each part, and what gets harder. If nothing new comes after the second minute, it is a toy and not a game. Write each challenge in one sentence, with what is wanted **and the skill used to get it**: "cross the gap by timing the jump with the platform". Two sentences with the same skill: one is left over.
- **What gets better, and what is won.** One answer for each: `references/progress.md` has thirty.
- **What is boring to make:** title, pause, options, losing, starting again, saving. It is much more work than it seems, and it is always forgotten.
- **In the code.** What there will be several of, and what all of them share. It is decided now, because you know the whole list and the code does not exist yet: if each enemy is asked for on its own, each one gets its own copy of warning, attacking and being hurt, and the next change has to be made in all of them.
- **Done when.** Things that can be seen by playing: "losing with one life left shows how many you had caught", and not "good feedback". For each important thing, also what happens when it goes wrong.

Then:

```sh
python scripts/check_plan.py path/of/the/game
```

It says what is empty, vague or missing, and `build` reminds you. If the person is there, show them the page before going on: changing a line now costs a minute.

## 4. One piece, as good as at the end

Before making all of it, make **one minute that is finished**: its drawings, its sound, its menu, how it is lost and how it starts again. It is where the style and the real cost come out.

If that minute is not good, more minutes will not fix it. Go back to 2.

Then multiply: if that minute took an hour and the plan has ten, there are ten hours. If they do not fit, **cut whole things**, from the bottom of the list, and not a bit of each.

## 5. While it is made

- Always in this order: what can be lost and won from the start to the end, then what is new, then how it looks. That way there is a whole game at every moment, though it is small.
- After each step, play it and mark what is true in **Done when**, with the number that `play` gave you and what was seen: `- [x] ... -> r17: lives 0 at 41 s`. The number is looked for: what has not been played cannot be marked. If you write what was seen as a value, `r17: lives = 0`, that is looked for too; the rest is your word. When the game changes, `build` says what was only seen in the one of before. If it cannot be seen from here, such as a real gamepad or whether it is fun, it is `- [?] ... -> why`, and that is an honest answer. `check_plan.py` counts them.
- A better idea for this game goes in **Would be nice**. One for another game goes in another file, and stays there.
- If it changes, change the page. A plan that lies is worse than none.
- When one thing depends on another, try them together: that the key is taken and that the door opens can both work, and the game still not be finished.

Where it fails depends on who makes it: the weakest leave things out, the next ones break the rules, and the best ones fail at what goes around them. So go over it **four times**, each one looking only for one thing: is all of it there?, do the rules hold?, does it survive starting again, pausing and closing?, is what happens seen?

**Long is not slow.** If it lasts less than what was asked for, what is missing is things to do. Do not make the hero slower, nor the way longer: an agent did, and crossing its screen took half a minute. Nor the same thing again: another one put five waves in a row of the same enemy. Each one asks for something that the one before did not, or it is one too many.

It is finished when all of **Done when** is marked and somebody has played it from the title to the end and back to the title.

Where this comes from: the [method of Mark Cerny](https://www.slideshare.net/holtt/cerny-method), who asks for two levels of final quality and a plan of about five pages before producing (one minute and one page are ours, for small games); [Derek Yu](https://makegames.tumblr.com/post/1136623767/finishing-a-game), on how to finish games; and [GMTK](https://gmtk.substack.com/p/how-to-find-amazing-game-ideas), on choosing ideas.

Also: `genres` for the loop and the first numbers, `art-direction` for the look, and `make-game` to make it.
