# Towers, or tower defense

**The loop:** see who is getting through and where, and spend: a new one, a better one, or wait.
**What it promises:** you think, and what you built does it in front of you.

## What the best ones do

- **Something that stops them, and not only something that shoots** (*Kingdom Rush*): with soldiers in the way, the whole game changed.
- **The hands have something to do** between one decision and the next: a help that is thrown anywhere.
- **The next wave is a button**, which says what is coming. To call it early has a prize.
- **First what gives money, and then what defends** (*Plants vs. Zombies*): greed against fear.
- **It teaches while playing**, with less than eight words.
- **All is told before paying:** how far it reaches, and how it will be after (*Defender's Quest*).

## Made with

- `paths_measure()` from the goal: a thousand enemies follow it for the price of one. Measure it again when something is built.
- If one can build in the way: put it, measure, and if `paths_steps()` of the entrance is -1, take it away.
- `camera_from_screen()` to know which tile is under the mouse. With a gamepad, something that jumps from tile to tile.
- Speeds of x1, x2 and x3: several steps in each picture.

## First numbers

| | Start from |
|---|---|
| a map | 10 waves, with the next one seen before it comes |
| a tower | 60 coins, and 20 of damage a second |
| an enemy | 75 of life, 0.8 tiles a second, and it gives 5 or 6 coins |
| the first wave | 3 to 8 of them, with money for 2 or 3 towers |
| how long the way is | 20 tiles, without moving the screen |
| each wave | from 1.1 to 1.2 times the life of all of the last one |
| to sell | from 60 to 80 % comes back |
| kinds | 4, that do different things |

**The sum that rules:** what an enemy is hurt = damage a second × tiles that it reaches ÷ how fast it goes. In a bend, a tower is worth two.

## How it grows

One tower and one enemy: only **where**. Two towers: many weak ones, or a strong one. Fast ones, that the strong tower does not hit. Armour, that the quick one hardly scratches. Two ways. Somebody who heals: which one first? And a boss that breaks a habit. Each map has a new enemy: first alone, then with others.

## What goes wrong nearly always

- **A best tower in a best place.** What is good against one thing is bad against another.
- **Waves with only more life:** other kind, other speed, other distance between them.
- **It is already won, and five minutes are left:** call the next one.
- **One gets through, and from then on it is lost:** money also for each wave, and not only for each enemy.
- **"I lacked that tower":** always two answers, one better than the other.
- **It is not seen how far it reaches.** Draw it before they pay.

Half of the players of *Kingdom Rush* left in the third map, and it was only known because it was measured.

## The smallest one that is already fun

A way with two bends, ten places, two towers, two enemies, ten waves. **If one tower is put in another place, does it change who wins?**

## To check it

- Bots: only one kind of tower; by chance; the best place first. None wins with only one kind.
- Each pair of towers in each map, with the same money.
- What is not spent in each wave: if it is worth three towers, there is nothing to want.

Look at the first three maps of *Kingdom Rush*.

Also: `economy`, `playtest`.

From: [how Kingdom Rush was made](https://www.slideshare.net/mochimedia/kingdom-rush-behind-the-scenes), [the sums of a game of towers](https://gamedeveloper.com/design/balance-in-td-games), [Lars Doucet on thinking in them](https://gamedeveloper.com/design/optimizing-tower-defense-for-focus-and-thinking---defender-s-quest), and [how Plants vs. Zombies teaches](https://gamedeveloper.com/design/gdc-2012-10-tutorial-tips-from-i-plants-vs-zombies-i-creator-george-fan).
