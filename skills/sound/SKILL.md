---
name: sound
description: Gives sound and music to games made with C-Indie Engine - which effects a game needs, where to get free ones, how loud each thing is, and how to write a tune as code that the engine plays with real instruments and that changes with the game. Use it when a game is silent, when its sounds are annoying, repeated or badly mixed, or when it needs music.
license: MIT
---

# Sound and music

A game without sound feels broken, even if nobody knows why. Put the first effects as soon as the toy works.

## Which effects

In this order: what the player does (jump, hit), what they win, what hurts them, the buttons, and the end. With six you have most of it.

```c
enum { S_JUMP, S_COIN, S_HURT };
static const SoundFile SOUNDS[] = {{"jump", .vary = .08f}, {"coin", .tuned = true}, {"hurt", .takes = 3}};
sound_play(S_COIN, .6f, SDL_powf(2, combo / 12.f)); // each one in a row, a semitone higher
sound_play_at(S_HIT, enemy.x, enemy.y, .8f, 1);      // in a world, from where it is, with sound_ears() in every picture
sound_stay(S_ENGINE, 0, car.x, car.y, .5f, .6f + car.speed / 500); // what lasts: an engine, a fire, rain
```

- `assets/sfx/NAME.wav`, short, and starting at once: cut the silence before it.
- What is heard many times is **soft and short**, and never quite the same: `.vary`, or `.takes`.
- One recording can be several things: at `pitch` 1.8 a boom is a step on a slime.
- What matters most is the loudest. Start from 0.6 for what is usual, 0.8 for being hurt and 0.5 for the rest.

**Where to get them.** A new game brings `hover`, `press` and `cheer`. For the rest:

- `scripts/effects.py` makes those of an old console, which go well with pixel art: `python scripts/effects.py assets/sfx jump coin hurt`. There is jump, land, coin, power, shoot, hit, hurt, boom, press, hover, cheer and lose. With another `--seed`, others. They are yours: nobody has to be named.
- `examples/ghost/assets/sfx` has `coin` and `boom`, recorded with real instruments, and CC0.
- From elsewhere, only what can be used: CC0 first, and CC BY if you write who made it. Note where each one comes from, and its licence, in `assets/open/CREDITS.md` on the same day. Do not take a sound from another game.

## Music

| | |
|---|---|
| you have a finished song | `assets/music/NAME.ogg`, at 48 kHz, and `music_play()` |
| you write it, or it has to change with the game | a score, `NAME.mid`, with `.score = true` and some instruments (`.sfz`) |

A score can be written as code. `examples/music/score.py` does it, with nothing but Python: change its chords, its melody and its tempo, and it writes the `.mid`. The instruments of that example are CC0, and can be copied.

What makes a tune that can be heard for an hour:

- 8 or 16 bars that go round, with a second time that changes something.
- A melody with silences. If it never breathes, it tires.
- Few instruments, each one in its place: something low, something in the middle, something that sings.
- Nobody is a clock: move each note some hundredths of a second, and change how hard it is.
- Minor or with sevenths for the night, major for the day; 80 to 100 beats for exploring, 130 to 160 for running.

And then let it follow the game, which is what a recording cannot do:

```c
music_part(9, danger ? 1 : 0);       // the drums only come when there is danger
music_speed(1 + .3f * late);         // it hurries at the end
music_shift(level);                  // a semitone higher in each level
```

## How to check it

You can listen. After `play`:

- `listen` says how loud it is, when things start, and gives the sound. `silent` or `too_loud` are bugs.
- `loudest` over 0.9 with everything at once: lower the music, not the effects.
- Do the action three times and look at `something_starts_at`: each time has to be there.

You cannot say if it is beautiful. Ask a person, with the game open.
