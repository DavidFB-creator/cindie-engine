---
name: teaching
description: Makes a game made with C-Indie Engine explain itself while it is played, and be as hard as it has to be for whoever plays it - the first minute, lessons without words, hints only for who is lost, the names and numbers of each difficulty, and help that does not shame. Use it when people do not understand a game, when it starts with a wall of text, when nearly everybody leaves early, or when it is too hard or too easy.
license: MIT
---

# Teaching, and how hard it is

All games teach, and few need a tutorial. With 45,000 players and three games, tutorials only helped in the strange one; in the two with rules that people already knew, they did next to nothing. What can never be missing is a first minute that cannot go wrong, and a difficulty for strangers.

## Teaching without words

1. **Write what one has to know to win,** a rule in each line. Cross out what other games have already taught, such as walking. Each line that is left is needed.
2. **Put them in the order in which they are needed.** No place teaches two new things.
3. **For each one, a place where doing it is the only way to go on,** and where nothing can hurt. In *Super Mario Bros.*, the first mushroom bounces off a pipe and comes back: nearly everybody gets it, also without knowing what it is.
4. **Again, with danger.** Then mixed with something that they know. Then without help.
5. **Before something that was taught long ago, a reminder.** In *Portal*, they had to teach a trick twice, because a new toy made people forget it.
6. **Look at three strangers, without speaking.** Only where somebody gets stuck do words go, and there, as few as you can.

Take out whatever is not needed from the place of a lesson: people look at it, and think that it is for something.

**A hint, only for who needs it:**

```c
if (done_once) { lost = 0; }                   // who has done it once never sees it again
else { lost += input.dt; }
if (lost > 8) { glow(&thing); }                // first the thing itself says something
if (lost > 20) { prompt_text(FONT_BOLD, 24, thing.x, thing.y - 60, ALIGN_CENTER, COLOR_WHITE, "{jump}"); }
```

The game does not stop, and nothing else is blocked: blocking everything except what has to be pressed did not help anybody in that study.

**Words:** 8 at once at most while playing, and the buttons, drawn.

## How hard

- **The normal one is for strangers, and not for you.** Whoever makes a game is the best player in the world at it. In *Khazan* many left without ever touching the difficulty, so the easy one came to be called normal, and the normal one, a challenge. Most people never open that menu.
- **The first time something is tried, 7 or 8 in 10 get it.** Then it goes down little by little. It is where to start: studies do not agree on the best number.
- **Failing costs little.** Less than a second from losing to trying again, and never the same minute twice.
- **Peaks and valleys.** After the hardest place, an easy one.

How many get to the end, to have an idea: in *Cuphead*, 77 in 100 beat a boss and 18 see the end; in *Celeste*, 35 get to the top. One in three leaves *Hollow Knight* before its first boss.

## Help that does not shame

- **Say what it changes, and never who it is for.** "Takes 20 % less damage", and not "for beginners". *Celeste* wrote its text again with somebody who needed it, because the first one hurt.
- **Separate switches** are better than one word: how fast the game goes, how much it hurts, how many jumps there are. Each one takes only what it needs.
- **What one learns still has to be good.** In *Hades*, the help takes away 20 % of the damage, and 2 % more with each death, up to 80. The enemies are the same.
- It is offered once, after five tries in the same place, as the **second** choice, and it can be taken away in the options at any time. It takes nothing away: neither endings nor prizes.

```c
if (tries[place] == 5 && !offered) { offered = true; stage = ON_OFFER; } // "Take 20 % less damage" is the second one
hurt_times = helped ? SDL_max(.8f - .02f * (float)losses, .2f) : 1;
```

Leave out a game that changes on its own without saying so, until all of this is done.

## Check it

With a program:

- **Is it a lesson?** Two hundred games with a bot that presses anything: if more than 5 in 100 get through, it can be passed without learning. And one that knows everything except that: if it gets through, the place does not need it.
- How long until the first thing is done, how many tries in each place, and where people stop.
- `Person()` and `Person(good=False)` of `playtest`, place by place. A perfect bot proves nothing.

With a person: do not ask "did you understand?". Ask "**what does this do?**", and "what were you trying to do?".

From: [the study of tutorials](https://grail.cs.washington.edu/projects/game-abtesting/chi2012/chi2012.pdf), [ten tips of the author of Plants vs. Zombies](https://gamedeveloper.com/design/gdc-2012-10-tutorial-tips-from-i-plants-vs-zombies-i-creator-george-fan), [Miyamoto on the first screens of Mario](https://iwataasks.nintendo.com/interviews/wii/nsmb/0/3), [what Portal learnt from its tests](https://theportalwiki.com/wiki/Portal_developer_commentary), [the help of Hades](https://inverse.com/gaming/hades-god-mode-interview), [the one of Celeste](https://www.vice.com/en/article/celeste-assist-mode-change-and-accessibility), [Khazan](https://www.kotaku.com/difficulty-levels-soulslike-boss-fight-khazan-2000614669), and how many finish [Cuphead](https://steamcommunity.com/stats/268910/achievements) and [Celeste](https://steamcommunity.com/stats/504230/achievements), on 1 January 2027.

Also: `playtest`, `level-design`, `writing`, `accessibility`.
