# Numbers that go up

**The loop:** press or look, the number moves, and buy what makes it move faster.
**What it promises:** it always gets better, and there is always a door half open.

## What the best ones do

- **The first surprise has its time** (*A Dark Room*): 45 s in the web, 15 on a phone. With 5 it was worth nothing.
- **It turns into another game:** a fire, a village, a map. Each time the world is wider.
- **Coming back always pays:** whoever has been away finds something new, and never something dead.
- **It never takes anything away** (*Cookie Clicker*): only buying spends.
- **A prize for looking:** something that appears for 13 s, from time to time.
- **What is old is still good:** with 25 and with 50 of the same, double (*AdVenture Capitalist*).
- **It ends** (*Universal Paperclips*).

## Made with

- Numbers in a `double`, and written with letters: 1.2 K, 3.4 M. `count_to()` for those that run.
- All by seconds, and never by pictures: what was earned while it was closed is **one sum**, with a limit, and never less than nothing. Somebody will put their clock forward.
- `save_write()` often, with the time when it was closed.
- `come_begin()` for what is new.

## First numbers

| | Start from |
|---|---|
| the first purchase | after 5 to 10 s |
| something that works on its own | before a minute |
| the price of the next one | 1.15 times (*Cookie Clicker*: double each 5), or 1.07 if many are bought |
| what things cost | 15, 100, 1100, 12000, 130000 |
| what they give a second | 0.1, 1, 8, 47, 260 |
| something new | every 1 or 2 minutes at first, and from 5 to 10 later |
| with nothing to buy | 60 s at most, in the first half hour |
| a game with an end | 2 to 5 hours |

Prices grow by multiplying, and what is earned, nearly by adding. **Prices always win**, and so there has to be something ready that multiplies. Many at once: `first * pow(grows, owned) * (pow(grows, n) - 1) / (grows - 1)`.

## How it grows

A button and a number. Something that presses for you. A second one, dearer. Something that multiplies **the first one**. Another thing to get, and now there are two ways. Something that asks you to be there. And a change: a map, people. Nothing is shown before it is needed, and what is next is seen in grey, with its price.

## What goes wrong nearly always

- **One purchase is always right:** let one be good now, and another later.
- **Ten minutes with nothing:** move something that multiplies to before it.
- **The new one makes the others useless.**
- **Forty buttons in the first minute.**
- **Fingers that hurt:** holding is the same as pressing.

## The smallest one that is already fun

One number, three things to buy, five that make them better, and one surprise. Ten minutes. **In the third minute, do they know what they are waiting for?**

## To check it

- A bot that buys what pays for itself soonest, without drawing: when is each thing bought? Look for gaps of more than a minute, and for what nobody buys.
- Who presses all the time goes from 2 to 5 times faster than who comes three times a day.
- An hour in small steps and an hour in one: the same number.

Look at the first five minutes of *A Dark Room*, with a watch.

Also: `economy`, whose script plays with the prices, `game-ui`, `farming`.

From: [A Dark Room, by its authors](https://s3.us-east-2.amazonaws.com/amirrajan-public/design-process.pdf), [The Math of Idle Games](https://gamedeveloper.com/design/the-math-of-idle-games-part-i), and [the prices of Cookie Clicker](https://cookieclicker.wiki.gg/wiki/Building).
