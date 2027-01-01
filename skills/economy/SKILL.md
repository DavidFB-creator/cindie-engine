---
name: economy
description: Designs the money of a game made with C-Indie Engine - what gives it, what takes it, shops, prices, upgrades, crafting, things that wear out, and risking what has been won - and checks the numbers with a script. Use it when a game has coins that are spent, a shop, upgrades, materials or recipes, or when players have more money than they can use, never reach anything, keep everything for later, or have found a way of getting rich for nothing.
license: MIT
---

# Economy

Money is only good for one thing: **so that the player has to choose**. If there is always enough for all, or never for anything, there is nothing to choose, and it is only a number that goes up.

## First: does this game need it?

| If… | Then |
|---|---|
| coins are only points | do not open a shop. Say how many are left, and that is all |
| there is one thing to improve | give it at the end of each level, to be chosen out of three. It needs no prices |
| the player decides between now and later, or between two things that they want | money, and this page |

One kind of money is enough. A second one is for what the first one must never buy.

## The order

1. **Say what a run is:** whatever is done again and again. A level, a night, ten minutes.
2. **Write what comes in**, one by one: what is found, what is paid for a job, what is sold. For who plays badly and for who plays well, because both will play it.
3. **Write what they want**, in order, and put the price **in runs, and not in coins**: "the sword, in two runs". The coins come out on their own.
4. **Write what goes out** without being asked: repairs, rent, food.
5. **Check it**, before drawing the shop:

```sh
python scripts/economy.py economy.txt
```

```
income loot 60 90          # who plays badly, and who plays well
income quest 60 every 2    # only in one of each two runs
cost repair 20             # whether they want it or not
buy sword 150
buy armour 350
buy shield 600
again potion 50 1.2        # always there, and dearer each time
turn 1 sword 2 shard       # taking it apart
turn 6 shard 1 edge        # and making something with it
```

It says in which run each thing is bought, who is left without money, where there is a wall, when there is nothing left to want, and if going round and round makes money from nothing. It knows nothing of whether it is fun.

6. **Then measure it in the game.** `door_whole("money", &money)`, a bot of `playtest` and ten runs. What it earns is hardly ever what you had written.

## Numbers to start with

They are where to start, not laws.

| | |
|---|---|
| the first thing that is bought | in the first run, or in the second |
| from one to the next | from 2 to 5 runs, each one a bit longer than the one before |
| what is bought again and again | 1.07 to 1.15 times the last one in games that last for weeks; in a run of an hour, more: taking a card out in *Slay the Spire* costs 75, and 25 more each time |
| what cannot be avoided | a third of what who plays badly earns, at most |
| selling something | from a quarter to a half of what it costs |
| what is risked | if it goes well half of the times, it has to give more than double |

## What takes money

- **That it is a favour, not a fine.** Repairing here, without going back to town, is worth its price. Paying for having died takes it from who has least, and leaves them where nothing can be done.
- **There is always a poor way out:** free repairs, but far. A worse tool, but one that works.
- **When the best has been bought**, what is left is for showing off: colours, flags, a house. That it is seen from the beginning, with what is missing. If what comes next only hits harder, the rest of the game becomes easy.

## Shops

- **Few things.** From three to five, and that they cannot all be bought.
- The price is red if there is not enough, and **it says how much is missing**.
- What has run out comes back at a time that is known, and that is said next to the gap. It fills **up to** three; it does not add three. And it is kept in the saved game: if opening the shop again fills it, everybody will open it a hundred times.
- **If a price moves**, it is for something that is seen: two are left. Say what the next one costs before they say yes, and sell for less than what you buy for, always: otherwise they buy when it is cheap, and sell it back to you.

## Materials and recipes

- **Only one is rare.** If they all are, it is only walking. If one is, it says where to go.
- It is got in two ways: the dangerous one, and the dear one.
- Never lock a tool behind what is got with it. Look at each recipe and ask how the first one is made.
- What is old is good for what is new: taken apart, it gives a part of the next one. Say exactly how much before breaking it, and that it is always less than what it takes to make it.

## What wears out

It makes some people angry, so think whether the game is better with it. If it is:

- it wears out when it hits, and not when it misses;
- it is seen in the drawing and in the sound, long before the end;
- at the end **it works worse, and it does not disappear**. Something that was hard to get is never lost for ever.

What is scarce is kept "for later", and later never comes. So give a lot of it, or put a limit to how many fit: with three places, the fourth one has to be used.

## Risking it

To go on or to go home is the best decision that there is, and it only costs a door:

- what is already safe and what can be lost are **two numbers**, in two places of the screen;
- what there is behind the door is seen before going in, and what it gives;
- the way home is next to it. If it is ten minutes away, nobody chooses it;
- what is lost when dying is said **before**, and not after.

## With others

What one player gives to another one is not new money: do not count it. And do not let prices be made by a rare thing that two people have; look at what everybody buys. If everything goes up at once, there is too much money. If one thing does, that one is missing. Change only one thing each time, and look again.

## If something goes wrong

| What is seen | Why |
|---|---|
| they never go into the shop | the first thing is too far, or nothing of it changes how it is played |
| they have thousands, and nothing to spend them on | the prices do not grow as what is earned does, or it ends too soon |
| they do the same easy level again and again | it gives the same as a hard one in less time. Measure what each one gives **in a minute** |
| they buy one thing, and never the other | one is better. Or make them good for different things |
| they never use what they have | see what wears out: it is too scarce, or nobody has told them that there will be more |
| somebody is rich in an hour | something goes round and makes money. `economy.py` finds it if it is in a `turn` |

Where two of the numbers come from: how the price of what is bought again and again grows, from [The Math of Idle Games](https://gamedeveloper.com/design/the-math-of-idle-games-part-i), by Anthony Pecorella; and those of *Slay the Spire*, from [its wiki](https://slaythespire.wiki.gg/wiki/The_Merchant). The rest is what is usual, and has to be tried in each game.
