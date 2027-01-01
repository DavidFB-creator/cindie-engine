# Role playing, by turns

**The loop:** look at the fight, choose one of few things, win a bit, and decide whether to go on or to go back.
**What it promises:** what was impossible an hour ago is easy now, because you have grown and because you understand it.

To fight in real time, `above`. Which kind of battle by turns, with its numbers, `turn-battles`. The group, growing, errands, towns and endings, `rpg-pieces`. With days, friends and deadlines, `calendar-rpg`.

## What the best ones do

- **Each attack is a small game** (*Undertale*): the turn of the enemy is dodged with the hands.
- **Two weak enemies together are a new fight** (*Undertale*): each one has two attacks, and mixed they are another thing.
- **Few fights, and hardly ever the same one.** One that is already known is left behind.
- **Enemies are seen, and can be walked round** (*Chrono Trigger*).
- **A clock in the fight** (*Breath of Death VII*): each turn they are stronger, and after it all are healed. So each fight can be dangerous.
- **First in a line, and free later.**

## Made with

- The fight in functions that do not draw: `who`, `what`, `to whom`, and what happens. Bots play it a thousand times.
- Enemies, abilities and levels in tables. `ui_press()` for choosing, `ui_bar()` for the life, `count_to()` for what goes down.
- The world, as in `above`; what people say, as in `story`.

## First numbers

| | Start from |
|---|---|
| a usual fight, and a boss | from 2 to 4 turns, and from 8 to 15 |
| a party | 1 to 3, with 4 things that each one can do |
| damage | from a quarter to a half of `attack - defence / 2` (*Dragon Quest*), and 1 at least |
| it changes by chance | from 0.85 to 1 |
| what is good against it, and bad | 2 times, and half |
| experience for the next level | the level, three times by itself: 8, 27, 64, 125 |
| the second level | after 2 or 3 fights |
| an attack that is seen | less than 1 s, and it can be hurried |

**First write how many turns it takes to win and to die in each place.** Life and attack come out of that, and never the other way round.

## How it grows

One hero who only attacks. An enemy against which attacking without thinking is bad. A second ability, which is the answer. Two enemies: which one first? A friend. What each one is weak to. A boss that asks for all of it.

## What goes wrong nearly always

- **Attacking is always the best.** Each enemy makes one thing be a bad idea.
- **Long fights, and not hard ones:** the same for ten turns. Less life, and more damage.
- **Sleep and poison never work on bosses:** then nobody uses them. Let them work for less.
- **Potions that nobody spends:** decide whether all are healed after each fight, or what there is has to last.
- **Ten systems in a game of half an hour.** One, and well used.

## The smallest one that is already fun

One hero, four things to do, three enemies, alone and in pairs, and a boss. Without a map. **With the same enemies in another mixture, is the best thing to do another one?**

## To check it

- Three bots: one that only attacks, one by chance, and one that looks a turn ahead. If the first one wins nearly as much as the third one, there is no game.
- How often each thing is used: none more than 60 %, and none less than 5 %.
- At which level they get to each boss if they avoid all that they can, and if they avoid nothing.

Look at how two weak enemies mix in *Undertale*.

Also: `turn-battles`, `rpg-pieces`, `economy`, `story`, `playtest`.

From: [the fights of Undertale](https://gamedeveloper.com/design/game-design-deep-dive-i-undertale-i-s-action-based-rpg-battles), by its author; [what makes Chrono Trigger](https://gamedeveloper.com/design/-i-chrono-trigger-i-s-design-secrets); [the sums of the first Dragon Quest](https://pastebin.com/pKkihMcv), read in its code.
