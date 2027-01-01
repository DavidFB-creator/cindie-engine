# Hordes

**The loop:** walk through the gap of the crowd, pick up, choose one of three, and more come.
**What it promises:** you begin weak, and end being the storm.

For those that shoot on their own, as *Vampire Survivors*, and for those with two sticks.

## What the best ones do

- **There is always a number of enemies alive**, and not one each so many seconds (*Vampire Survivors*): whoever kills quickly gets more, and the screen is never empty.
- **The danger goes up and down like a saw:** in its first stage there are at least 10 alive in minute 10, 300 in minute 11, and 20 in minute 12. Without the rest, the next one is not felt.
- **Few places for weapons**, 6 and 6: to choose one is to leave another.
- **Two things that together become a third one.** It gives a plan.
- **Each enemy asks for something else** (*Robotron*): one goes after you, one cannot be killed, one makes others.
- Or short rounds with a shop in between (*Brotato*), which separates danger from thinking.

## Made with

- Fixed arrays for shots and enemies, with a `here`. Hundreds of each are no problem: see `examples/neon`.
- A grid of `rules/paths.h` if there are walls: `paths_measure()` once, and `paths_next()` for each one.
- `rules/chance.h` for what comes and what is offered. `input_move()` and nothing else is enough to play with one hand.

## First numbers

| | Start from |
|---|---|
| a first game | 8 to 10 minutes, 4 weapons, 4 enemies. The big ones, 30 |
| alive at least | 15, and up to 50 in the second minute; then the saw |
| between one and the next | 1 s, and 0.1 s in the worst moments |
| the next level | 5, and 10 more each time |
| to choose from | 3 |
| the first choice | before 20 s |
| walk | 270 a second, and the slowest enemy at half of it |
| what hurts of you | a third of your drawing |
| those that are thrown at you | 160 to 240 a second, big, and of a colour that nothing else has |

## How it grows

One slow enemy. A faster one. One with a lot of life. A boss with a big prize. Something that breaks the ring: a line of them that crosses, a circle that closes. Grow by **number and mixture**; more life only makes your weapons feel worse.

## What goes wrong nearly always

- **Prizes of "10 % more":** nobody remembers what they had. One more shot, that it bounces, that it burns: things that are seen.
- **Two boring minutes at the start:** let there be somebody near from the first second.
- **They end as only one:** push them apart when they are nearer than their size.
- **They appear beside you:** always just out of the screen; and who is left far behind is moved to the front.
- **Going round and round wins:** lines, circles and somebody who shoots.
- **What has to be dodged gets lost among the sparks.** Danger goes over everything.

## The smallest one that is already fun

One enemy, one weapon, something to pick up, and three improvements that are seen. Three minutes. **Do you want the next level?**

## To check it

- Three bots: still, in circles, and towards where there are fewest. The first one dies in a minute, and the second one never gets to the end.
- A thousand games choosing by chance: the improvement that is in nearly all that win is too strong.
- Each second, how many are alive. If it is a straight line, the saw is missing.
- `--bench` in the worst moment.

Look at minutes 10 to 13 of the first stage of *Vampire Survivors*, and at the crowd, not at the hero.

Also: `game-feel`, `economy`, `playtest`.

From: the wiki of Vampire Survivors on [its first stage](https://vampire.survivors.wiki/w/Mad_Forest), [levels](https://vampire.survivors.wiki/w/Level_up) and [enemies](https://vampire.survivors.wiki/w/Enemies); that of [Brotato](https://brotato.wiki.spellsandguns.com/Waves); and [the author of Robotron](https://gameinformer.com/b/news/archive/2014/03/20/robotron-2084-creator-eugene-jarvis-breaks-down-the-arcade-classic).
