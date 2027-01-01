# From one screen to another, and from one moment to another

## Which one

1. **Has the place changed?** If not, none: only what changes moves.
2. **How many times in an hour will it be seen?** More than 30: a cut, or 0.3 s in all. From 5 to 30: up to 0.65. Once or twice: up to 1.5, and it can be skipped.
3. **What does it say?** Onwards, back, danger, a prize, death, time has gone by. One for each, and **always the same one**. *Pokémon* chooses by who it is, and one knows that something strong is coming before seeing it.
4. **Is there something in the world that can do it?** A door, a lift, a curtain. It is the best one, and hardly anybody tries.
5. Three in the whole game, four at most.

| | Seconds | For | Not for | How |
|---|---|---|---|---|
| **cut** | 0 | trying again, jokes, frights | places with nothing in common | call the function |
| **fade** | 0.25 + 0.30 | anything; the end, slower | each step of a menu | `TRANSITION_FADE` |
| **one over the other** | 0.35 to 0.8 | the same place at another time | two screens with text | the old picture |
| **stripes** | 0.25 + 0.25 | going and coming between sisters | sadness | `TRANSITION_BANDS`, `TRANSITION_BACK` |
| **circle** | 0.30 + 0.30 | this happens to this one | when nobody is in its middle | `TRANSITION_IRIS` |
| **a shape**: star, head of the boss | 0.65 + 0.55 (*Super Mario 64*) | a level, winning, losing | more than once in a level | `TRANSITION_STAR` |
| **dots, squares** | 0.30 + 0.35 | puzzles, pixels | sad places | `TRANSITION_DOTS`, `TRANSITION_BLOCKS` |
| **burning** | 0.6 to 0.9 | magic, forgetting | menus | the old picture, `EFFECT_DISSOLVE` |
| **page** | 0.5 | tales, maps | nothing is made of paper | the old picture, as wide as its cosine |
| **into something**: an eye, a window | 0.6 | entering a memory, beginning | often | bigger and bigger, until it is one colour |
| **melting** | 0.9 to 1.2 (*DOOM*) | fear, jokes | what is tender | the old picture, in 64 strips |
| **lines of speed** | 0.18 + 0.22 | the last blow, a challenge | calm | triangles to the middle, and a cut when there are most |
| **broken glass** | a crack 0.05, **still 0.12**, falling 0.6 | a boss begins | twice in an hour | the old picture, in triangles |
| **part of the world** | a door 0.8; a lift 2 to 6 | loading without saying it | a lift taken thirty times | the place itself |

## With the colours and the times of your game

```c
transition_style.colors[0] = MY_SAND;                 // if not, tones of the colour that it is given
transition_style.cover = .12f;                        // for doors that are crossed a hundred times
transition_style.open = .15f;
static void enter_the_cave(void) {
    go_to(CAVE);
    transition_opens_at(hero_at());                   // the circle opens where the hero is now, and not where it closed
}
```

## Taking the old picture away

Keep a picture of the screen that goes, and draw less and less of it over the new one. Everything has to be loaded already, because all is seen.

```c
static Image old;          // the screen that goes away
static float gone = -1;    // seconds since it went, or -1

static void leave(void (*change)(void)) {
    image_free(&old);
    layer_begin(view_area.w, view_area.h);
    transform_move(-view_area.x, -view_area.y);
    the_game();
    old = layer_keep(layer_end());
    change();
    gone = 0;
}

// at the end of every picture, after the_game()
if (gone >= 0) {
    gone += input.dt;
    float t = SDL_max(gone / .6f, .001f);             // exactly 0 is the same as not saying it
    if (t >= 1) {
        image_free(&old);
        gone = -1;
    } else if (settings.calm) {
        image_draw_as(old, view_area, (ImageStyle){.opacity = 1 - t});
    } else {
        image_draw_as(old, view_area, (ImageStyle){.effect = EFFECT_DISSOLVE, .amount = t, .color = MY_FIRE});
    }
}
```

**One effect is many.** Give each point a number from 0 to 1, its turn, and show the old picture where its turn has not come. Another turn is another transition:

```glsl
float turn_of(int which, vec2 at) {
    float turn = at.x;                                                   // from left to right
    if (which == 1) {                                                    // diamonds that swell
        vec2 f = abs(fract(at * vec2(16.0, 9.0)) - 0.5);
        turn = (f.x + f.y) * 0.4 + at.x * 0.6;
    } else if (which == 2) {                                             // torn, from below
        turn = clamp((1.0 - at.y) * 0.7 + clouds(at * vec2(11.0, 6.0)) * 0.3, 0.0, 1.0);
    }
    return turn;
}

vec4 own_effect(int which, vec2 at) {
    return picture(at) * smoothstep(0.0, 0.02, turn_of(which, at) - AMOUNT * 1.02 + 0.02);
}
```

## Whole moments

**A battle begins.** Everything stops, 0.10; one warning, 0.4; cover, 0.4, by who it is; open, 0.25, and the song begins on its first beat; they come in from both sides, and **the orders can already be given**. 1.2 s in all, and 0.8 after the tenth one. Going back to the map: 0.35.

**Another room.** A cut, if each one is a screen. Both sliding, from 0.35 to 0.65 with `EASE_BOTH`, if they touch: the world stops, the hero keeps the speed and the button, goes in 30 units so as not to go out again, and nobody attacks for 0.5 s. A fade of 0.12 + 0.15 if they are of other sizes.

**Dying, and again.** In a game of trying many times, 0.5 s until it is played again (*Celeste Classic*), and the music does not stop. In an adventure, from 1.5 to 2.5. Less than a tenth of what it takes to get back to where one died. Any button cuts it.

**Another day.** The sky in 2 s, the lamps one by one, the number of the day that falls and stays 0.8. Always the same, and it can be skipped.

**From the menu to playing.** The best: the menu is already the place. The buttons leave in 0.15, and the camera goes down to the hero.

## For all of them

- What is heavy, before, or while nothing is seen. Nobody can press while it covers; everybody can while it opens: `transition_busy()`.
- The colour in the middle is one of the game: neither white nor pure black.
- **The sound crosses.** It begins a bit before, its loudest moment is when all is covered, and it ends after.
- Going back is the same one the other way round, and a third shorter.
- One flash in each, at most. `flashes.py`, of `accessibility`.
- With `settings.calm`, what turns, slides or comes near the whole screen is a fade that lasts the same, with the same sound.
- It looks cheap when: there is a different one each time; there is black because it is loading; the circle closes on nobody; it lasts the same the hundredth time; it makes no sound. Look at it with `film`.

From: the code of [Pokémon Red](https://github.com/pret/pokered), [Pokémon Emerald](https://github.com/pret/pokeemerald), [Super Mario 64](https://github.com/n64decomp/sm64), [DOOM](https://github.com/id-Software/DOOM) and [Celeste Classic](https://github.com/NoelFB/Celeste/blob/master/Source/PICO-8/Classic.cs); and [movement that makes people ill](https://www.w3.org/WAI/WCAG22/Understanding/animation-from-interactions.html). The times with a name were read there, or worked out from it. The rest are ours, to start from.
