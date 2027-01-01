---
name: enemies
description: Enemies and bosses that are different to fight, warn before they hit, and do not crowd - what each one asks, their states, attack turns, numbers and phases. Use it when adding an enemy or a boss, or when fights are unfair, all the same or just long. Not for their movement (animation).
license: MIT
---

# Enemies and bosses

An enemy is a question. If two ask the same one, one is left over. A small game needs three or four kinds, and no more intelligence than the one of this page: *DOOM*, the one of 2016, was made like this.

## The order

1. **One sentence for each one: what it asks.** "Jump over me", "do not stay still", "come near me, but not now". Go on when all are different, and the player can answer all of them.
2. **One enemy, with squares.** It wanders, notices, warns, attacks and recovers. Go on when somebody who has just arrived dodges it by the third try.
3. **Tune how long it warns, and how long it recovers,** until you can beat it without being hurt, on purpose, several times in a row.
4. **Two together, then three, taking turns.** Go on when whoever dies can say why.
5. Put the numbers in a table, with a row for each kind. Only now, the others.
6. **The boss, last,** and each of its attacks beaten on its own before mixing them.

## The common enemy

```c
typedef enum { WANDER, NOTICE, CHASE, WARN, ATTACK, RECOVER } Mood;

switch (foe->mood) {
case WANDER: // walks, and turns round at walls and at edges
    if (far < SEES && tiles_sees(&map, foe->x, foe->y, hero.x, hero.y)) { become(foe, NOTICE); }
    break;
case NOTICE: // looks, and makes a sound: 0.3 s
    if (foe->since > .3f) { become(foe, CHASE); }
    break;
case CHASE:
    if (far > FORGETS) { become(foe, WANDER); }               // further than SEES, or it trembles between both
    else if (far < REACH && turn_take(foe)) { become(foe, WARN); }
    break;
case WARN: // stops, and takes its pose. At the end, where it aims does not change any more
    if (foe->since > kind->warns) { foe->aim = way_to(hero); become(foe, ATTACK); }
    break;
case ATTACK: // only now it hurts
    if (foe->since > kind->hits) { become(foe, RECOVER); }
    break;
case RECOVER: // cannot turn: it is the moment of the player
    if (foe->since > kind->rests) { turn_give(foe); become(foe, CHASE); }
    break;
}
```

`become()` changes the mood and puts `since` at 0. If it dies with a turn, it gives it back. To go after somebody round the walls, `paths_measure()` and `paths_next()`; whoever never leaves its platform does not need it.

## Numbers to start with

| | Start from |
|---|---|
| it warns, the first time that it is seen | 0.8 s |
| it warns, the first times that it is seen | 0.5 s to understand it, and the way out: see below |
| it warns, once it is known | the same way out, and from 0.34 to 0.4 s to react |
| it recovers | one blow of the player, and 0.3 s more |
| it sees, and it forgets | 200 and 260 units |
| attacking at once | 1 from near and 1 from far; when it is hard, 2 and 2 |
| a first boss | 3 attacks, and one more in its second part |
| the same attack in a row | 2 at most |

**How long it has to warn is a sum:** the time to understand it, and the way out divided by how fast the hero goes. To leave 100 units at 330 a second takes 0.3 s: 0.8 s in all the first times, and never less than 0.65 after, when it is known.

## They do not appear on top of anybody

What appears is an attack too. A small model made a game with this page where every blow warned, and even so **half of its waves came out within reach of the player**, one of them on top.

```c
Vec2 at = PLACES[i];
for (int k = 0; k < PLACE_COUNT && distance(at, hero) < REACH + 150; k++) { at = PLACES[(i + k) % PLACE_COUNT]; }
mark(at, .8f); // something that grows on the floor, with its sound. It is born after that, and its first mood is NOTICE
```

Better still: they come in walking from a door, or wake up where they already were.

## When there are many

- **They ask for permission to attack.** There are a few turns, and the nearest one asks first. Whoever gets none waits around, out of reach, each one at its own angle. It looks as if they thought, and the player sees who is dangerous.
- **Nobody attacks from out of the screen**, and the screen is not square: upwards and downwards only 360 units are seen, and 640 to the sides. One that shoots from 520 away does it without being seen. Ask for it before giving a turn; if it must, a mark on the edge and a sound, before.
- A big one costs more: in *Kingdoms of Amalur*, room for 12, where a soldier takes 4 and a troll 8. **To make it harder, make more room,** and not enemies with more life.
- They push each other apart. Each one has a different start for its clock, or they all move in step.
- The same rule with another aim is already another enemy: in *Pac-Man*, one goes where you are, another one four tiles ahead, and they surround you without talking to each other.
- Give the player some rest: there, 7 seconds of peace and 20 of being chased.

## That they look clever

More life makes them look cleverer than more rules: in tests of *Halo*, 8 in 100 found the weak enemies very intelligent, and 43 in 100 the same ones when they were tougher. Then, let it be seen what they want: they look at you before, they shout, they step back. What is not seen has not happened. And less chance: who plays wants to learn them.

## A boss

```
what it can do = the attacks of this part, without: the one it has just done twice, those that are resting,
                 and those that cannot follow the last one, because nobody could dodge both
choose by weight, three times as much for what has not been seen for 4 turns
it goes where that one works -> warns -> attacks -> recovers
at half of its life: it ends what it was doing, its shots go away, it shows itself for 1.5 s, and the other part begins
```

- Each part changes **what one does**, and not only how fast. If it lasts five minutes and is always the same, give it less life.
- The last part is neither the longest nor the hardest: people get there with little life. It is a rule of the makers of *Cuphead*, who also show how far one got.
- **Losing against it goes back to its door,** in less than five seconds, and not to the start of the game. Minutes that are already known, before each try, are what makes people leave. Keep where they were with `save_write()`, or at least until the game is closed.
- When it cannot be hurt, hitting it sounds and looks like it: a dull blow, and a bit that bounces off. And it is seen when it can be.

## Check it

- **The table:** does each attack warn for 0.5 s and its way out the first times, and for 0.34 and its way out after?
- **Three bots** of `playtest`: one never dodges, and has to lose; `Person()` nearly always wins; `Person(good=False)` beats the first ones.
- **A hundred fights:** how many attacked at once, at most; attacks begun out of the screen, none; how far the nearest one appeared, never within reach; how often each attack of the boss came out, and how long it lasted.
- **A picture of each warning, in black and small:** is it known which attack it is?

Only a person knows why they think that they died. Ask exactly that.

From: [DOOM](https://www.gamedeveloper.com/design/cyber-demons-the-ai-of-doom-2016-), [Kingdoms of Amalur](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter28_Beyond_the_Kung-Fu_Circle_A_Flexible_System_for_Managing_NPC_Attacks.pdf), [Halo](https://www.jmeiners.com/shamans/papers/ai/the_illusion_of_intelligence.pdf), [Cuphead](https://gameinformer.com/feature/2022/12/27/how-studio-mdhr-builds-a-cuphead-boss), [Pac-Man](https://pacman.holenet.info/), and [how long people take to choose](https://www.frontiersin.org/journals/human-neuroscience/articles/10.3389/fnhum.2015.00193/full). The numbers of the table are ours, except for the 0.34, which somebody [measured in Dark Souls 3](https://www.gamedeveloper.com/game-platforms/anatomy-of-an-enemy-attack-in-dark-souls-3).

Kinds of fights, of groups and of bosses, who decides when it is quiet, aim that warms up, and being found out little by little: `references/fights.md`.

Also: `animation` for the poses, `game-feel` for the blows, `sound` for the warnings.
