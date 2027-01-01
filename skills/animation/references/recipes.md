# Moving with code: which way, and how

| Way | Take it if | Not if |
|---|---|---|
| **drawing by drawing** | blows, changes of shape, small characters | one body has thirty suits, or is enormous |
| **pieces that turn** | big characters, many suits, drawn by code | pixel art: turning breaks its pixels |
| **both**: pieces, and other drawings for hands and faces | nearly always the best one | |
| **springs** | one pose only; menus, hair, jelly | a pose has to be there at an exact moment |
| **squashing** one drawing | giving life to what has only one | faces, and metal |
| **poses that are held**, without anything between | fights, anime | what has to be soft |

## Each drawing with its time

```c
static const float WHIP[7] = {.033f, .033f, .033f, .033f, .033f, .033f, .267f};   // the last one is the weight
static const Animation BLOW = {.row = 2, .count = 7, .once = true, .lasts = WHIP};
static const float STOPS[6] = {.033f, .017f, .033f, .05f, .067f, .2f};            // the same two poses, drawn three times in the sheet
```

## What hangs, after a blow

```c
static float sways(float since_blow, float much, float seconds_each, float stops) {
    return much * SDL_expf(-since_blow / stops) * SDL_sinf(since_blow * 2 * PI / seconds_each);
}
```

| | How much | Each way | Stops in |
|---|---|---|---|
| a sign of wood | 25 degrees | 0.5 s | 0.5 |
| a lamp | 12 degrees | 1.6 | 2.5 |
| jelly | 30 % | 0.25 | 0.25 |
| a plant that is touched | 20 degrees, towards where one goes | 0.6 | 0.5 |

**The longer, the slower:** a big lamp that goes quickly is a toy. The ones of a corridor, each at its moment: add `x / 300` to its time.

## An arm or a leg of two bones

```c
// where its elbow goes. bend is 1 or -1, the side to which it folds; `to` comes back where it can reach
static Vec2 joint(Vec2 from, Vec2 *to, float upper, float lower, float bend) {
    float dx = to->x - from.x, dy = to->y - from.y, far = SDL_max(SDL_sqrtf(dx * dx + dy * dy), .001f);
    float reach = SDL_clamp(far, SDL_fabsf(upper - lower) + .5f, upper + lower - .5f);
    *to = (Vec2){from.x + dx / far * reach, from.y + dy / far * reach};
    float fold = SDL_acosf((upper * upper + reach * reach - lower * lower) / (2 * upper * reach));
    float angle = SDL_atan2f(dy, dx) + bend * fold;
    return (Vec2){from.x + upper * SDL_cosf(angle), from.y + upper * SDL_sinf(angle)};
}
```

## A tremble that is the same on every screen

A new number each 0.03 s, and not in each picture: at 144 pictures a second it would be another one. For fire or a lamp, `sin(t * 2.3) * .5 + sin(t * 3.7 + 1.3) * .3 + sin(t * 7.1 + 4.2) * .2`, which is not seen repeating.

## Curves

`EASE_OUT` for what comes, `EASE_IN` for what goes, `EASE_BOTH` for what goes from one place to another and is seen all the way. Nothing for machines. `EASE_BACK` in one thing of each screen. `EASE_SPRING` goes a third past: only for prizes.
