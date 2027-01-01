# Surviving

**The loop:** go for something, look at what there is around, and choose between eating, building and exploring, because there is no time for all three.
**What it promises:** you arrive with nothing, and all that there is, you have made.

## What the best ones do

- **The clock is the enemy** (*Don't Starve*, *Minecraft*): everybody knows when it gets dark, and each walk is a sum. Shall I be back?
- **No list of things to do.** *Don't Starve* had one; people finished it, and got bored. They took it out.
- **Hunger goes with what is done** (*Minecraft*): running spends much more than digging.
- **Or eating is a prize** (*Valheim*): nobody dies of hunger, and who eats well is stronger.
- **Each tool opens the next thing:** wood, stone, oven, in one day.
- **Something far away that calls**, without giving orders.

## Made with

- A map of `rules/tiles.h` with `tiles_set()` for what is taken and what is built, and `save_write()` for all of it.
- `draw/lights.h` for the night and the fire. `chance_index()` with a seed for the world.
- Recipes in a table: what goes in, what comes out, and what has to have been seen.

## First numbers

| | Start from |
|---|---|
| a day, in a game of half an hour | 4 minutes, a third of it night. In *Don't Starve*, 8, and in *Minecraft*, 20 |
| without eating | two days, before it starts to hurt |
| to get something usual | from 2 to 5 blows, less than 3 s |
| recipes at the start | 5 or 6; the others appear when their things have been seen |
| the first refuge | with what there is less than 20 s away |
| a big danger | it is announced half a day before |

## How it grows

The first day, light and food, near. The first night is only dark. The second one, a better tool, and the first thing that is far away. The third one, somebody attacks. Then, every 3 or 4 days, something that what has been built cannot stand. There are always **two things that are needed, one at each side**. What is hard is how far and how late it is, and never that a tree takes longer.

## What goes wrong nearly always

- **Bars that only go down:** eating is a job. Let it give something, or ask for it less.
- **Getting things is holding a button:** few blows, with a good sound.
- **With a farm, nothing is dangerous:** what comes grows with the days, or with what is had.
- **Nothing is near:** make sure of the first things around where they begin.
- **Forty recipes at once.**
- **At night one only waits:** something that is only got then.
- **A bag that is always full:** equal things in one place, and building straight from the boxes.

## The smallest one that is already fun

Two screens, wood, berries, a fire that goes out, and somebody who is afraid of light. Five nights. **When it gets dark, do they doubt between one more tree and going home?**

## To check it

- A bot that does nothing dies between the first night and the second one. One that takes what is nearest lasts longer, but not for ever.
- A thousand worlds: how far the first wood, food and stone are. Look at the worst one.
- How much time goes in getting things, walking, fighting and waiting. Waiting, less than 10 %.
- What people die of: nothing more than half.

Look at the first three days of *Don't Starve*.

Also: `economy`, `level-design`, `farming`, without the danger.

From: [an interview with Klei](https://www.gamedeveloper.com/design/road-to-the-igf-klei-entertainment-s-i-don-t-starve-i-), [the history of the game](https://articles.retroware.com/2022/01/19/the-uncompromising-history-of-dont-starve/), and the wikis of [Don't Starve](https://dontstarve.wiki.gg/wiki/Hunger) and of [Minecraft](https://minecraft.wiki/w/Hunger).
