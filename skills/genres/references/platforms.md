# Platforms

**The loop:** see the next gap, choose a jump, correct it in the air, and do it better than before.
**What it promises:** your hands get better, and the game never cheats you.

## What the best ones do

- **Every doubt goes in favour of the player.** In *Celeste* a late jump counts, an early one too, and a corner that is hit with the head by a tenth of the hero or so is gone round. Hard rooms feel kind.
- **Half the gravity at the top, while the button is held** (*Celeste*): more time to aim, and it does not float.
- **Falling is much heavier than going up**, about 3.5 times in *Super Mario Bros.*
- **Dying costs nothing.** For the author of *Super Meat Boy*, how hard a game feels is how often one dies, times what it costs. With small levels and back in less than a second, it can be very hard.
- **Each level is one idea:** it is shown, it grows, it turns round, and it says goodbye (*Super Mario 3D Land*).
- **The very hard is beside the way**, and not in it.

## Made with

- `rules/tiles.h` for the map and the bodies, with `slips` for the corners, `draw/tile_set.h`, `camera_follow()`, `sprite.h`.
- The whole movement of `examples/caves`: take it as it is, and change the numbers.

## First numbers

| | Start from |
|---|---|
| run | 330 a second, with tiles of 48: a quarter of the screen. *Celeste* goes at 0.28 |
| until running at full speed | 0.09 s on the floor, and two thirds as quick in the air |
| jump | 930, and gravity 2600: 3.5 tiles high, 0.36 s going up. *Celeste*: 3.6 tiles and 0.37 s |
| a jump that still counts, before landing and after the edge | 0.1 s |
| a dash | 2.7 times as fast for 0.15 s, and 0.2 s until the next one |
| what hurts of the hero | 8 x 9 of a body of 8 x 11: a bit less than what is seen |
| camera | looks 90 ahead, `quick` of 5, **and what it stays behind is added**, `speed / quick`: see `camera` |

## How it grows

Moving, without danger. One danger, still. The same one, moving. Two that are known, together. Then a new verb, and again from the start. Ask for more precision before making the room longer, and after the hardest one, an easy one.

## What goes wrong nearly always

- **Tuning the jump when there are already ten levels:** all of them break. Do it first.
- **It floats:** the same gravity going up and down.
- **"I pressed it!":** a jump only counts exactly on the floor. Both windows, in seconds and not in pictures.
- **Blind jumps:** all the first deaths are in the same place. Show where one lands before jumping.
- **A camera stuck to the hero** makes people dizzy. Let it be late, and do not follow the small jumps.
- **Levels without an idea:** if a room cannot be told in a sentence, take it out.

## The smallest one that is already fun

One room with a floor, a wall, a ledge and a gap. **Is it nice to run round it for nothing?** Then, three rooms with spikes.

## To check it

- A test with how high and how far a short jump and a long one go: if they change, all the levels do.
- `check_map.py` of `level-design` says if it can be done. Then a bot that jumps with the mistakes of a person, `Person` in `playtest`: how often it gets through is how hard the room is, and gives the order.

Look at the first chapter of *Celeste*, and at how long it takes to play again in *Super Meat Boy*.

Also: `level-design`, `game-feel`, `camera`.

From: the [code of the player of Celeste](https://github.com/NoelFB/Celeste/blob/master/Source/Player/Player.cs), [what it forgives](https://maddymakesgames.com/articles/celeste_and_forgiveness/), [McMillen on what is hard](https://gamedeveloper.com/pc/-i-super-meat-boy-i-s-mcmillen-explains-why-so-hard-).
