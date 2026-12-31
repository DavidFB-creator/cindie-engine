/**
 * @file confetti.c
 * @brief The bits of paper that fly when something good happens.
 */
#include "draw/confetti.h"
#include "base/settings.h"
#include "base/random.h"
#include "graphics/gfx.h"
#include <SDL3/SDL.h>

/** @brief One bit of paper. */
typedef struct {
    float x; ///< where it is
    float y; ///< the same, downwards
    float speed_x; ///< how fast it goes, in units a second
    float speed_y; ///< the same, downwards
    float angle; ///< how it is turned, in radians
    float spin; ///< how fast it turns
    float size; ///< how big it is
    float life; ///< seconds left
    int shape; ///< a circle, a square, a triangle or a strip
    Color color; ///< its colour
} Paper;

static Paper papers[700]; ///< all that can fly at once: when there are more, the oldest ones go
static int next_paper; ///< where the next one goes; it goes round and round
bool (*confetti_muted)(void); // NULL until the game gives one

/** @brief Throws a handful of confetti upwards. */
void confetti_throw(float x, float y, int count, float speed) {
    if (confetti_muted && confetti_muted()) {
        return;
    }
    static const Uint32 COLOURS[5] = {0xF2789F, 0xFFC94D, 0x2F9FD0, 0x35B98A, 0xFF6B45};
    if (settings.calm) {
        count /= 4;
    }
    for (int i = 0; i < count; i++) {
        float angle = random_between(-PI * .95f, -PI * .05f), fast = random_between(.35f, 1) * speed;
        papers[next_paper++ % 700] =
            (Paper){x, y, SDL_cosf(angle) * fast, SDL_sinf(angle) * fast, random_between(0, 6), random_between(-9, 9),
                random_between(8, 17), random_between(.9f, 1.7f), SDL_rand(4), color_hex(COLOURS[SDL_rand(5)])};
    }
}

/** @brief Moves the confetti: it falls, slows down and turns. */
void confetti_update(float dt) {
    for (int i = 0; i < 700; i++) {
        Paper *b = &papers[i];
        if (b->life <= 0) {
            continue;
        }
        b->life -= dt;
        float dr = SDL_powf(.12f, dt);
        b->speed_x *= dr;
        b->speed_y = b->speed_y * SDL_powf(.3f, dt) + 1150 * dt;
        b->x += b->speed_x * dt;
        b->y += b->speed_y * dt;
        b->angle += b->spin * dt;
    }
}

/** @brief Draws the confetti that is still alive. */
void confetti_draw(void) {
    for (int i = 0; i < 700; i++) {
        Paper *b = &papers[i];
        if (b->life <= 0) {
            continue;
        }
        float s = b->size * SDL_min(b->life * 4, 1);
        transform_push();
        transform_move(b->x, b->y);
        transform_rotate(b->angle);
        transform_scale(1, .35f + .65f * SDL_fabsf(SDL_sinf(b->angle * 1.7f)));
        if (b->shape == 0) {
            draw_circle(0, 0, s * .5f, b->color);
        } else if (b->shape == 1) {
            draw_rect(-s * .5f, -s * .5f, s, s, 2, b->color);
        } else if (b->shape == 2) {
            draw_polygon((Vec2[]){{0, -s * .6f}, {s * .55f, s * .4f}, {-s * .55f, s * .4f}}, 3, b->color);
        } else {
            draw_rect(-s * .7f, -s * .2f, s * 1.4f, s * .4f, 2, b->color);
        }
        transform_pop();
    }
}
