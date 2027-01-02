---
name: sound
description: Effects and music for a game - what needs a sound, how to make them with code or find them with a good licence, scores that follow what happens, and how loud each thing is. Use it when a game is silent, when sounds tire, or for any effect or song.
license: MIT
compatibility: Its scripts need Python 3.10 or later, and nothing else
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

**When there are many at once**, somebody has to be heard over the rest. In *Overwatch*, each enemy is louder or softer by how much of a danger it is: whether it is near, whether it looks at you, whether it shoots at you. For a small game: the three worst ones at their volume, and the others at a third.

**Danger is heard before it is seen.** Each enemy has its own sound before attacking, as long as its warning, and nothing else uses it: the same file at another pitch is not another sound for somebody who is busy. With the screen covered, one should know who is about to attack.

**A hit is two sounds:** what was hit (flesh, wood, stone, metal), and the voice of whoever it was. With four materials and a voice each, ten enemies are 14 files, and they all sound different.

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

Seventeen kinds of music and eight sets of sounds, with their tempo and when to take each one, chords to begin with, and how to go from one song to another: `references/kinds.md`.

What makes a tune that can be heard for an hour:

- 8 or 16 bars that go round, with a second time that changes something.
- A melody with silences. If it never breathes, it tires.
- Few instruments, each one in its place: something low, something in the middle, something that sings.
- Nobody is a clock: move each note some hundredths of a second, and change how hard it is.
- Minor or with sevenths for the night, major for the day; 80 to 100 beats for exploring, 130 to 160 for running. They are habits, and where to start.

And then let it follow the game, which is what a recording cannot do:

```c
music_part(9, drums);                // the drums only come when there is danger: see below
music_speed(1 + .3f * late);         // it hurries at the end
music_shift(level);                  // a semitone higher in each level
```

Danger needs some memory, or the drums come and go: in at once, and out little by little when there has been none for 4 s.

**Quiet is also music.** If everything is action, nothing is loud, and people turn it off. No drums in the places to rest, and half a second of nothing before a boss.

## How to check it

You can listen. After `play`:

- `listen` says how high its peaks are, which is not how loud it is heard, when things start, and gives the sound. `silent` or `too_loud` are bugs.
- `loudest` over 0.9 with everything at once: lower first what is repeated the most, and then the music.
- How loud the whole game is, next to others: `--sound heard.wav` after some normal minutes, and any meter of LUFS. Around -20 is where to start; consoles ask for -24, and handhelds for -18.
- With the music at 0, do the action three times, half a second apart, and look at `something_starts_at`: each time has to be there. Closer than that, the engine itself makes them softer.

You cannot say if it is beautiful. Ask a person, with the game open.
