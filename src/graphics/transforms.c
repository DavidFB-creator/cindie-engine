/**
 * @file transforms.c
 * @brief Where things are drawn: moved, turned, bigger or smaller, and cut.
 */
#include "graphics/gfx.h"
#include "graphics/inside.h"

static Transform transforms[32]; ///< the ones remembered by transform_push()
static int transform_depth; ///< which one is in use
static int beyond; ///< how many there are open that did not fit: they do nothing, and so do their transform_pop()

/** @brief Says something in the log, and not in each picture. */
static void said_once(const char *what) {
    static const char *said;
    if (said != what) {
        said = what;
        SDL_Log("%s", what);
    }
}

/** @brief Saves the current transform. Always goes with a transform_pop(). */
void transform_push(void) {
    if (transform_depth + 1 >= (int)SDL_arraysize(transforms)) {
        said_once("there are too many transform_push() one inside another: one of them has no transform_pop()");
        beyond++;
        return;
    }
    transforms[transform_depth + 1] = transforms[transform_depth];
    transform_depth++;
}

/** @brief Restores the last saved transform. */
void transform_pop(void) {
    if (beyond) {
        beyond--;
    } else if (transform_depth > 0) {
        transform_depth--;
    } else {
        said_once("there is a transform_pop() without its transform_push()");
    }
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

/** @brief What can be seen, in the units of the current transform: the corners of the screen, or of the layer, brought back. */
Rect transform_seen(void) {
    const Transform *m = &transforms[transform_depth];
    float turn = m->a * m->d - m->b * m->c, left = 0, top = 0, right = 0, bottom = 0;
    if (SDL_fabsf(turn) < 1e-9f) {
        return (Rect){0};
    }
    for (int i = 0; i < 4; i++) {
        float x = (i & 1 ? (float)inside.target_w : 0) - m->e, y = (i & 2 ? (float)inside.target_h : 0) - m->f;
        float u = (m->d * x - m->c * y) / turn, v = (m->a * y - m->b * x) / turn;
        left = i ? SDL_min(left, u) : u;
        right = i ? SDL_max(right, u) : u;
        top = i ? SDL_min(top, v) : v;
        bottom = i ? SDL_max(bottom, v) : v;
    }
    return (Rect){left, top, right - left, bottom - top};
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
    transform_depth = beyond = 0;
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
    // in a mirror, or turned over, what was its left is its right
    const float wide = (float)inside.target_w, high = (float)inside.target_h;
    int x0 = (int)(SDL_clamp(SDL_min(a.x, b.x), 0, wide) + .5f),
        x1 = (int)(SDL_clamp(SDL_max(a.x, b.x), 0, wide) + .5f),
        y0 = (int)(SDL_clamp(SDL_min(a.y, b.y), 0, high) + .5f),
        y1 = (int)(SDL_clamp(SDL_max(a.y, b.y), 0, high) + .5f);
    inside.pen.clip = (SDL_Rect){x0, y0, x1 - x0, y1 - y0};
    pen_changed();
}

/** @brief Everything is seen again. */
void clip_end(void) {
    inside.pen.clip = (SDL_Rect){0, 0, inside.target_w, inside.target_h};
    pen_changed();
}
