# Farms and quiet lives

**The loop:** small things that always go well, and deciding what to do with what is left of the day.
**What it promises:** a place that gets better because you look after it, and that waits for you.

## What the best ones do

- **Two things run out, and not one** (*Stardew Valley*): time and strength. So a day is a choice. They limit a day, and never the game.
- **What is cheap and what is dear are good for different things:** there, a cheap seed gives 19 % a day of what it cost, and little for each tile; the dearest gives 8 %, and eight times more for each tile. So what is best changes as one grows, without any rule.
- **The seasons are a date that does not press:** 28 days, and other plants.
- **Each thing that is done says so** (*Animal Crossing*): a watered flower sparkles.
- **Being inside is nice because there is an outside:** rain on the window.
- **Something useful that gives no money:** cooking, to be stronger.

## Made with

- A map with `tiles_set()`, and for each plant, when it was put: how it is now comes from that, and not from counting.
- `save_write()` when going to sleep. `draw/lights.h` for the hours of the day, `sound_stay()` for the rain.
- What neighbours say, in a table: by weather, by season, and by how good friends you are.

## First numbers

| | Start from |
|---|---|
| a day | from 3 to 6 minutes; in *Stardew Valley*, some 14 |
| a seed in the hand | in the first minute |
| the first harvest | the second or the third day |
| to water one | less than 0.4 s |
| to water each day | from 10 to 25 plants; then, something that does it |
| something new | every two or three days |

## How it grows

A tool, some seeds and a neighbour, and nothing else. The first harvest is sold the same day. A second thing to do, which asks for something else. When watering tires, something that waters: **each tool takes away a job that is already known**, and leaves room for another. At the end of the season, a party. And then, decorating and people, that have no end.

## What goes wrong nearly always

- **Plants die if one day is missed:** they come back with guilt, or do not come back. Let them stop growing.
- **One plant is the best at all:** the whole field is the same.
- **The more there is, the more work:** wider tools, and then machines.
- **Neighbours who always say the same.**
- **The clock is too fast:** running all day is not being quiet.
- **Ten minutes of story before the first seed.**
- **A prize for everything:** it turns into a job.

## The smallest one that is already fun

Twelve tiles, two plants, a shop, a neighbour, seven days. **When they wake up, do they go to look at the plants before anything else?**

## To check it

- A bot for each plant, and one that mixes: none of only one plant wins by more than 20 %.
- How many seconds of each day are jobs that have to be done: never more than a third.
- Three days without playing: what has been lost? Only those three days.

Look at the first spring of *Stardew Valley*, and at what is left undone each day.

Also: `economy`, `art-direction`, `sound`.

From: [what makes a game cosy](https://www.projecthorseshoe.com/reports/featured/ph17r3.htm), by a group of designers; [the author of Stardew Valley](https://gamedeveloper.com/design/road-to-the-igf-concernedape-s-i-stardew-valley-i-); [Animal Crossing](https://gamedeveloper.com/design/an-inviting-mini-world-how-nintendo-made-i-animal-crossing-i-); [what each plant gives](https://carlsguides.com/stardewvalley/farming/crops.php).
