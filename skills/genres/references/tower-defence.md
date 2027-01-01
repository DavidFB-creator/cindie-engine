# Towers, or tower defense

**The loop:** see who is getting through and where, and spend: a new one, a better one, or wait.
**What it promises:** you think, and what you built does it in front of you.

## What the best ones do

- **The hands always have something to do.** In *Kingdom Rush*, two soldiers that are put anywhere each 10 seconds, and fire from the sky each 80. It has to ask **where** or **when**: picking up coins is only work.
- **To call the next wave early pays.** In its first map, up to 180 coins that way, against 216 for everybody who falls. Greed against fear lives there.
- **Something that stops them, and not only something that shoots.** Whoever is stopped is hit more. It is what towers need to work together.
- **Towers in pairs:** one changes how somebody is (stopped, slow, without armour), and another takes advantage of it. Two or three pairs are enough.
- **To improve is to choose:** one trade or another, and not more damage. An archer who sees further, or one that shoots more.
- **Who is new comes alone,** and much later, with others. Their rule is an object that they wear, and that falls off, as the bucket of *Plants vs. Zombies*.
- **The boss is seen from the start,** and breaks a habit.

## Made with

- `examples/siesta` is a whole one: its rules are apart, in `examples/siesta/src/rules.c`, and `examples/siesta/tools/bots.c` plays them without drawing.
- Places and ways by hand: a list of points, and how far along each one is. In a map of tiles, `paths_measure()` from the goal.
- What does not move, once: `layer_keep()`. Speeds of x1, x2 and x3: several steps in each picture.

## First numbers

| | Start from |
|---|---|
| a map | 10 to 12 waves, 8 to 12 places, one or two ways |
| to start with | money for 3 towers, and all of it back if they are sold before the first wave; then, 60 or 70 % |
| the first tower, its first improvement and its trade | 1, 1 and 1.7 times the same price |
| a tower and its life, in *Kingdom Rush* | 70 coins and 7 of damage a second; 20 of life and 3 coins |
| to call early | a coin for each second that was left, and the helps recharge that much |
| waves | **up and down**, and not always more: there, what each one pays is 9, 18, 27, 21, 27, 66 and 48 |
| a small help, and a big one | each 10 to 15 s, and each 70 |
| kinds of enemies | 6 or 7, each with two answers |
| who gets through | takes lives, and pays all the same: one mistake is not the end |

**The sum that rules:** what an enemy is hurt = damage a second × how long the way is inside of its reach ÷ how fast it goes. In a bend, a tower is worth two.

## How it grows

A wave of only one kind asks a question; the next one, with several, is the exam. One tower: only **where**. A crowd of weak ones. Fast ones. Somebody for whom one tower is no good. A second way in. Somebody who heals the others, who is weak: which one first? And the boss.

## What goes wrong nearly always

- **Only one kind of tower wins.** It happened in the first version of all those that we have made. In `siesta`, more than two grannies gossip, and throw less.
- **Waves with only more life:** other kind, other speed, other distance between them.
- **Waiting.** A button for the next one, another for going faster, and something to do by hand.
- **"I lacked that tower":** an enemy with one answer is a tax.
- **It is not seen how far it reaches,** nor who comes next and from where.
- **A way like a pipe, in straight angles,** and who is defended in a corner. Curves, and them in the middle.

## The smallest one that is already fun

A way with two bends, eight places, one that hits, one that stops, two enemies and six waves. **If one is put in another place, does it change who wins?**

## To check it

- The rules without drawing, and bots: only one kind of tower, by chance, badly placed, the good mixtures, and saving. A hundred games in a second. **None wins with only one kind.**
- What is not spent in each wave: if it is worth three towers, there is nothing to want.
- Everything also with the arrows: after building, what is selected is still there.

Look at the first three maps of *Kingdom Rush*.

Also: `economy`, `enemies`, `playtest`.

From: [the waves of its first map](https://wikily.gg/kingdom-rush/stages/southport), [its towers](https://wikily.gg/kingdom-rush/towers) and [its helps](https://wikily.gg/kingdom-rush/spells), from its players, [how it was made](https://www.slideshare.net/mochimedia/kingdom-rush-behind-the-scenes), [its levels](https://www.gamedeveloper.com/design/kingdom-rush---the-wonderful-campaign-level-design), [thinking in towers](https://gamedeveloper.com/design/optimizing-tower-defense-for-focus-and-thinking---defender-s-quest), and [how Plants vs. Zombies teaches](https://gamedeveloper.com/design/gdc-2012-10-tutorial-tips-from-i-plants-vs-zombies-i-creator-george-fan).
