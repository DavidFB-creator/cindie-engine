/**
 * @file curves.c
 * @brief Curves, as a list of points.
 */
#include "graphics/gfx.h"

/** @brief Works out the points of a quadratic curve. */
int curve_quadratic(Vec2 *out, Vec2 a, Vec2 b, Vec2 c, int count) {
    for (int i = 0; i <= count; i++) {
        float t = (float)i / count, u = 1 - t;
        out[i] = (Vec2){u * u * a.x + 2 * u * t * b.x + t * t * c.x, u * u * a.y + 2 * u * t * b.y + t * t * c.y};
    }
    return count + 1;
}

/** @brief Works out the points of a cubic curve. */
int curve_cubic(Vec2 *out, Vec2 a, Vec2 b, Vec2 c, Vec2 d, int count) {
    for (int i = 0; i <= count; i++) {
        float t = (float)i / count, u = 1 - t, A = u * u * u, B = 3 * u * u * t, C = 3 * u * t * t, D = t * t * t;
        out[i] = (Vec2){A * a.x + B * b.x + C * c.x + D * d.x, A * a.y + B * b.y + C * c.y + D * d.y};
    }
    return count + 1;
}

/** @brief Works out the points of an arc. */
int curve_arc(Vec2 *out, float x, float y, float radius_x, float radius_y, float from, float to, int count) {
    for (int i = 0; i <= count; i++) {
        float a = from + (to - from) * i / count;
        out[i] = (Vec2){x + radius_x * SDL_cosf(a), y + radius_y * SDL_sinf(a)};
    }
    return count + 1;
}
