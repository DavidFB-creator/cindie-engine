# Shooters, dodging and hordes

**The loop:** move, kill, get stronger, and more come.

## Made with

- Fixed arrays for shots and enemies, with a `here`. Hundreds of each are no problem.
- `particles.h` for what breaks, `screen_effects` for what hurts.
- `rules/chance.h` for what comes and what is offered.

## First numbers

| | Start from |
|---|---|
| your shots | 760 a second, one each 0.36 s |
| theirs, which have to be dodged | 160 to 240 a second, big, round, and of a colour that nothing else has |
| what hurts of you | a third of your drawing |
| something to choose | after 10, 15, 20... enemies |
| the next one | `SDL_max(.95f - played * .008f, .42f)`, and in bigger and bigger groups |

They are where to start: change them while you play.

## What goes wrong nearly always

- What has to be dodged is lost among the sparks. Shots go **over** everything else, and sparks under.
- All the prizes give "10 % more". Give one more shot, shots that bounce, that burn: things that are seen.
- It gets hard so slowly that the first two minutes are boring.
- Shots that go through walls when they are fast: `tiles_sees()` from where it was to where it is.

## The smallest one that is already fun

One kind of enemy, one kind of shot, and the number of the fallen. Play it for a minute: if you want another one, go on.

Also: `game-feel`, `playtest` for tuning it with a bot.
