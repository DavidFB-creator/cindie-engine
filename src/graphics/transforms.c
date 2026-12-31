/**
 * @file transforms.c
 * @brief Where things are drawn: moved, turned, bigger or smaller, and cut.
 */
#include "graphics/gfx.h"
#include "graphics/inside.h"

static Transform transforms[32]; ///< the ones remembered by transform_push()
static int transform_depth; ///< which one is in use

/** @brief Saves the current transform. Always goes with a transform_pop(). */
void transform_push(void) {
    SDL_assert(transform_depth < 31);
    transforms[transform_depth + 1] = transforms[transform_depth];
    transform_depth++;
}

/** @brief Restores the last saved transform. */
void transform_pop(void) {
    SDL_assert(transform_depth > 0);
    transform_depth--;
}

/** @brief Moves whatever is drawn next. */
void transform_move(float x, float y) {
    Transform *m = &transforms[transform_depth];
    m->e += m->a * x + m->c * y;
    m->f += m->b * x + m->d * y;
}

/** @brief Makes whatever is drawn next bigger or smaller. */
void transform_scale(float x, float y) {
    Transform *m = &transforms[transform_depth];
    m->a *= x;
    m->b *= x;
    m->c *= y;
    m->d *= y;
}

/** @brief Turns whatever is drawn next. */
void transform_rotate(float angle) {
    Transform m = transforms[transform_depth];
    float s = SDL_sinf(angle), c = SDL_cosf(angle);
    transforms[transform_depth].a = m.a * c + m.c * s;
    transforms[transform_depth].b = m.b * c + m.d * s;
    transforms[transform_depth].c = m.c * c - m.a * s;
    transforms[transform_depth].d = m.d * c - m.b * s;
}

/** @brief Flips whatever is drawn next, as in a mirror. */
void transform_mirror(float mirror_x) {
    transform_move(mirror_x, 0);
    transform_scale(-1, 1);
    transform_move(-mirror_x, 0);
}

/** @brief Applies the current transform to a point. */
Vec2 transform_point(Vec2 point) {
    Transform *m = &transforms[transform_depth];
    return (Vec2){m->a * point.x + m->c * point.y + m->e, m->b * point.x + m->d * point.y + m->f};
}

/** @brief How much the current transform enlarges, on average. */
float transform_size(void) {
    Transform *m = &transforms[transform_depth];
    return SDL_sqrtf(SDL_fabsf(m->a * m->d - m->b * m->c));
}

/** @brief The transform in use. */
const Transform *transform_now(void) {
    return &transforms[transform_depth];
}

/** @brief Forgets all the transforms, and starts with this one. */
void transform_restart(Transform first) {
    transform_depth = 0;
    transforms[0] = first;
}

/** @brief Remembers how it is now, and goes on with another one that has nothing to do with it. */
void transform_push_new(Transform next) {
    transform_push();
    transforms[transform_depth] = next;
}

/** @brief From now on, whatever goes out of a rectangle is not seen. It cannot be used with anything turned. */
void clip_begin(float x, float y, float width, float height) {
    Vec2 a = transform_point((Vec2){x, y}), b = transform_point((Vec2){x + width, y + height});
    int x0 = SDL_clamp((int)(a.x + .5f), 0, inside.target_w), y0 = SDL_clamp((int)(a.y + .5f), 0, inside.target_h);
    inside.pen.clip = (SDL_Rect){x0, y0, SDL_max(SDL_min((int)(b.x + .5f), inside.target_w) - x0, 0),
        SDL_max(SDL_min((int)(b.y + .5f), inside.target_h) - y0, 0)};
    pen_changed();
}

/** @brief Everything is seen again. */
void clip_end(void) {
    inside.pen.clip = (SDL_Rect){0, 0, inside.target_w, inside.target_h};
    pen_changed();
}
