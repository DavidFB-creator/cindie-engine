---
name: saving
description: Saved games that are never lost - what to keep, when, how many, and what happens to old ones when the game changes. Use it when a game lasts over fifteen minutes, unlocks anything, or has to change after people have saved. Not for keeping options (the engine does).
license: MIT
---

# Saving

Losing an hour is the worst thing that a game can do to somebody, and they do not come back. It is also what is tried the least.

**Is it needed?** If it lasts less than a quarter of an hour and nothing is unlocked, only the best score: one line with `save_write(0, ...)`. The volumes and the keys are kept by the engine on its own.

## The order

1. **Write what the player has done:** where they are, what they have, which doors are open, what they have beaten, the seed. What comes out of something else is **not** kept: a total, a way, what is drawn. It is worked out again.
2. **Each thing, its name, and for ever.** In `SAVE_WHOLE("coins", ...)`, the name is what is looked for in five years.
3. **Reading is a new game, and then the changes:** `begin()`, and after it `save_read()`. What is not in the file stays as it was: without `begin()`, whoever opens the second place has the keys of the first.
4. **Choose how,** in the table below.
5. **Save, and say so** with something small in a corner. And if it cannot be written, say that too, in words.
6. **Try it:** round trip, two places, an old one. All below.

```c
static int version = 1;
static const SaveField KEPT[] = {SAVE_WHOLE("version", &version, 1, 99), SAVE_WHOLE("coins", &coins, 0, 9999),
    SAVE_NUMBER("hero.x", &safe.x, 0, 9000), SAVE_FLAGS("doors", doors), SAVE_WHOLES("bag", bag, 0, THING_COUNT - 1)};

static void keep(void) {
    version = 2; // the one of now
    saved_at = save_write(slot, text_get(PLACES[place]), KEPT, SDL_arraysize(KEPT)) ? input.time : -1; // -1: it is said
}

static bool go_on(int from) {
    begin();      // everything as in a new game
    version = 1;  // those of before did not say it
    if (!save_read(slot = from, KEPT, SDL_arraysize(KEPT))) {
        return false;
    }
    if (version < 2) { // in the first one, a coin was worth ten
        coins *= 10;
    }
    return true;
}
```

`ui_saves()` is the screen: it shows what each one says, and when it was. So what you give it as `says` has to be enough to choose: "The mill, 2 h 10", and not "Game 1".

## When

- At each door, after buying, after winning, and on entering a safe place. Never in the middle of a fall, nor while being hit.
- **The last safe place, and not where one is:** whoever is saved in front of a boss, or falling, dies each time they open it.
- On a phone, after each thing: it closes what is not in front without saying anything. Elsewhere, when the window stops being the one in front is a good moment too.
- What is taken and that it has been taken, in the same file. If not, it can be taken twice.
- It waits for the disk: a millisecond or two, and some more on an old one. At a door nobody sees it; in each step, yes.

## Which way

| | Seen in | Take it if | Not if |
|---|---|---|---|
| **one, on its own** | *Dead Cells* | what is chosen is for ever | a mistake ruins ten hours |
| **on its own, and three places** | *Celeste* | there are several people at home | games of minutes |
| **at some places of the world** | *Alien: Isolation*: it takes a moment, with the monster near | fear | it is played for ten minutes at a time |
| **at each step of the way** | *Ori and the Will of the Wisps* | skill, trying again at once | one wanders |
| **whenever one wants** | *Shadow Gambit* | plans, hiding | chance decides |
| **only to stop, once** | *Returnal* | games of two hours where dying is for ever | stories |
| **between rooms** | *Hades* | rooms of a minute or two | there are no rooms |
| **nothing** | *Spelunky* | a game lasts some minutes | over half an hour |
| **undoing** | the puzzles of *PuzzleScript* | thinking | action |
| **at the end of the day** | | it goes by days | days of more than 20 minutes |

- *Ori* took away the saving that each one put where they wanted, which the first game had: in the tests nobody missed it.
- **The one for stopping** is erased when the next one is saved, or on dying, **and not when it is opened**: if the game closes then, all of it is lost.
- **Opening it again to have better luck:** keep the seed and how many times it has been used, and the same comes out. Alone, let them cheat: those of *Dead Cells* do not mind.

## When the game changes

- A name that has been given to people **never means another thing**, and is never taken out without looking: read the old one too, for ever.
- In a list, what is new goes **at the end**. `THING_SWORD` is kept as a 3: if somebody puts a shield before it, all the swords are shields.
- What is new has the value that `begin()` gives it.
- Something has been taken out of the game? Give what it was worth.
- Another map: look at whether where they are is still a place. If not, the door.
- **Keep one of each version that you have given,** in `tests/saves`, and open all of them before giving the next one.
- One of a later version than the game: say so, and do not save over it.

## What the engine already does

It is written apart and then takes its place, and the one before stays as a copy. If the power goes off, or the disk is full, there is always one that is whole. What is broken is known, and the copy is read; `save_info().broken` is when there is none left. No number goes out of its limits.

In the cloud of Steam, give it `save*.txt`, and never `settings.txt`: the screen of one computer is not that of another.

## Check it

With `door_action("save", ...)` and `door_action("load", ...)`:

- [ ] **Round trip:** save, `change` every value, load. All of them as they were. What is not, is missing in the list.
- [ ] **And it goes on the same:** the same keys for ten seconds from before and from after give the same.
- [ ] **Two places:** save A, play and save B, load A. It is A, without anything of B.
- [ ] **A new one after loading** has nothing of the other.
- [ ] An old one is opened.
- [ ] Closed in the middle, and opened again: how much has been lost? Two minutes at most.
- [ ] Saved at the worst moment: falling, with one life, in front of the boss. Loading is not dying.

Only a person knows whether what they lost was fair.

From: [what Hades, Dead Cells, Spelunky and others do](https://www.vice.com/en/article/why-save-and-quit-might-not-be-an-easy-change-for-returnal), [Alien: Isolation](https://www.gamedeveloper.com/design/game-design-deep-dive-the-save-system-of-i-alien-isolation-i-), [Ori](https://www.videogamer.com/soul-links-in-ori-and-the-will-of-the-wisps-didnt-make-sense-says-developer), [Returnal](https://blog.playstation.com/2021/10/26/returnal-2-0-update-brings-suspend-cycle-and-photo-mode/), [Shadow Gambit](https://www.gamedeveloper.com/programming/deep-dive-creating-and-fine-tuning-the-save-system-of-_shadow-gambit_), [Steam's cloud](https://partner.steamgames.com/doc/features/cloud), and how old ones are brought to now in [Factorio](https://lua-api.factorio.com/latest/auxiliary/migrations.html). Numbers without a name are ours.

Also: `game-ui` for its screen, `change-game`, `playtest`.
