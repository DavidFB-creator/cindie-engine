# A life by day, and a fight by night

**The loop:** choose whom to spend the afternoon with, go down a bit more, and the day ends.
**What it promises:** they are yours, these people, because you gave them the time that you did not have.

Two games that pay each other, such as the *Persona* series, or a shop and its dungeon.

## What the best ones do

- **Time is the only money.** Everything costs one moment, and it does not come back. In a guide of *Persona 5 Royal* that fills every day, 6 of each 10 moments are people, and only 15 % of the afternoons are the dungeon.
- **The two halves feed each other.** Friends give something that is noticed in the fight; the dungeon gives presents, subjects and days left over. Seeing somebody is never a loss.
- **The deadline is clear.** The makers of *Persona 4* blurred it, and those who tried it went to the dungeon every day, just in case.
- **It gives from 4 to 10 times more days than are needed.** What is left over is the prize for playing well.
- **Something that was not chosen every three days**, at most: they measured it in *Persona 3*.
- **No chance in the diary.** In the fight, yes. *Persona 3 Reload* took out getting tired.
- **The player says when the climax is:** first the warning, a quiet night, and the next day the boss.

## Made with

- A table of days, each one with its moments, and who is there. All in `save.h`.
- Friends in a table: points, levels, when they are free, and what each level gives in the fight.
- What they say, as in `story`. A map of places with `ui_area()`, and who is there today drawn on it.
- The fight, as in `turn-battles`, in functions that do not draw.

## First numbers

For one week and half an hour, which is a whole game:

| | Start from |
|---|---|
| moments in the week | 14: 10 free, 3 of the story, 1 for the last night |
| friends, and their levels | 3, of 3 levels: a meeting gives 3 to 5 points, and they ask for 5 and 10 |
| floors | 3, one for each visit; the boss is behind the second one |
| what it costs to do everything | 12 moments: a sixth does not fit |
| what a friend gives | level 1, fights with you; 2, heals a bit each turn; 3, one blow together |
| words | from 3,500 to 4,000. They are what costs the most: take out a friend before a level |
| the first thing that is chosen | before 2 minutes |

## How it grows

Four weeks like that one, each with its floor, and five friends of five levels: about two hours.

## What goes wrong nearly always

- **The perfect game asks for a guide.** Let it be impossible to have everything, and let several ways of sharing out be equally good.
- **Missing the deadline throws hours away.** It costs a scene, and not the game.
- **Being sent to bed.** The dungeon costs its moment, and nothing else.
- **Friends that are a list of improvements:** show what they give after the scene, not before.
- **A friend at the top is no use any more:** bring them to the last night, and to the end.
- **A closed door that says "not yet".** Say the number: "courage 2; you have 1".
- **Going down as soon as possible is always the best.** It came out in our own trial. Give it a price: somebody who is only free that day.

## The smallest one that is already fun

Five days, six moments, two friends and two floors, with squares and one sentence for each scene. **On the third day, are there two things that you want, and only one that fits?**

## To check it

Bots that play only the rules, thousands of times: one that prefers people, one that goes down first, one that leaves it for the end, and one by chance.

- None is left without an ending.
- The best that can be done is from 80 to 90 % of all the levels, and at least three ways of sharing out get there.
- The one that prefers people beats the boss at the first try from 65 to 80 times in 100.
- More than 80 % end with some friend at the top. **A last night that raises one for sure** did most of it: without it, 63 % of ours ended with none; with it, 16 %.

Whether a scene moves anybody, only people can say: ask five what was left to do, and if they minded.

Look at how the days of *Monster Prom* are only nine choices in half an hour.

Also: `turn-battles`, `story`, `writing`, `economy`.

From: [the makers of Persona 3, in Japanese](https://news.denfaminicogamer.jp/projectbook/191030a/2); [its director on Persona 5, in Japanese](https://www.4gamer.net/games/272/G027222/20160613013/); [how its friends changed from one to another](https://www.gamedeveloper.com/design/same-but-different---comparing-the-social-link-system-in-persona-3-4-5); [why a perfect game needs a guide](https://www.firstpersonscholar.com/?p=6899); [Monster Prom](https://apptrigger.com/2018/04/26/monster-prom-review). What bots did was measured by us with a small model, and no person has played it.
