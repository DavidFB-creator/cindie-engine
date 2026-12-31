/**
 * @file random.c
 * @brief Chance and distances, which everything needs.
 */
#include "base/random.h"
#include "graphics/gfx.h"
#include <SDL3/SDL.h>

/** @brief A random number between two others. */
float random_between(float least, float most) {
    return least + (most - least) * SDL_randf();
}

/** @brief Distance between two points. */
float distance(Vec2 a, Vec2 b) {
    return SDL_sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}
