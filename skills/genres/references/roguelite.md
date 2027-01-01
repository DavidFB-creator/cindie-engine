# Starting again: runs, rooms and prizes

**The loop:** a room, a prize, the next door; dying, knowing more, and going back.
**What it promises:** each time is different, and you are better than yesterday.

This is only what goes around. What is done every second is of another page: `platforms`, `hordes`, `deckbuilder`… and has to be good without any of this.

## What the best ones do

- **The rooms, by hand; the order, by the machine** (*Spelunky*, *Dead Cells*). They tried making all of it by chance, and nobody remembered any place.
- **First the way out, and then the rest around it** (*Spelunky*).
- **Simple pieces that mix:** one jumps, one swims, one grabs. Alone they are clear, and together they are new.
- **The door says what there is behind it** (*Hades*): one chooses because something is needed.
- **Dying gives something** (*Hades*): new things to hear, things to spend. One nearly wants to go home.
- **The help grows on its own:** with each death, in *Hades*, it hurts 2 % less. And it is asked for, and not imposed.

## Made with

- `level-design` says how to join rooms, and its script checks that they can be finished.
- One seed for the map, another for the prizes and another for the fights: `map = seed + 1`, `prizes = seed + 2`, and `chance_index()` with each. So changing one thing does not change them all. Never the same one for two: they would go in pairs, as it happened to *Slay the Spire*.
- `save_write()` for what is kept. The seed is shown at the end, and can be typed.

## First numbers

| | Start from |
|---|---|
| rooms drawn by hand | 12 to start, and 6 in each run |
| a level, in *Spelunky* | 4 x 4 rooms |
| enemies | 1 for each 5 tiles where one fights, and a dangerous one counts as more. It is the example that the author of *Dead Cells* gives, and not its real number |
| to choose from | 3 prizes, and 2 doors |
| a region | 6 to 12 rooms, and a boss |
| a run that is won | 20 to 60 minutes |
| from dying to playing | less than 5 s |
| the first thing that is kept | after the first or the second run |

## How it grows

A room: come in, look, fight, prize. A region: some easy rooms, a choice, a hard one with a better prize, rest, boss. Each region has a new danger. From one run to the next, first **more variety**, little by little; and strength, little, and with a ceiling.

## What goes wrong nearly always

- **Corridors by chance:** twenty rooms with an idea, before any program.
- **Prizes of "5 % more":** people choose without reading. Each one changes what is **done**.
- **Buying is what wins:** the same player goes from losing to winning only by paying.
- **Two deaths, and nothing new:** give something each time, even a sentence.
- **A seed without a way out:** try ten thousand.
- **All of it in the first run.** Open it little by little.

## The smallest one that is already fun

One region, 12 rooms, 8 prizes, a boss, and **nothing that is kept**. **Does somebody start again before being asked?** If not, what is kept would only hide it.

## To check it

- Ten thousand seeds: can it be got out of? How long is it? Look at the ten worst ones.
- The same bot with nothing bought, with half and with all. Say before how much it should change.
- How often each prize is in the runs that win.
- The same seed twice gives the same run.

Look at the minute that goes from dying to the next door in *Hades*.

Also: `random-levels`, `level-design`, `economy`, `playtest`.

From: [how Spelunky makes its levels](https://tinysubversions.com/spelunkyGen/), [how Dead Cells does](https://deepnight.net/tutorial/the-level-design-of-dead-cells-a-hybrid-approach/), by its author, and [dying in Hades](https://gamedeveloper.com/design/how-supergiant-weaves-narrative-rewards-into-i-hades-i-cycle-of-perpetual-death).
