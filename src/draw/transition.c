/**
 * @file transition.c
 * @brief From one screen to another.
 */
#include "draw/transition.h"
#include "base/settings.h"
#include "draw/motion.h"
#include "draw/ui.h"

/** Seconds that it takes to cover the old screen. */
#define COVER_S .3f
/** Seconds that it takes to leave the new one. */
#define OPEN_S .35f

TransitionStyle transition_style; ///< see the header

/** @brief One of the three colours that go before the last one: that of the game or, if it has not said any, a tone of that one. */
static Color before_it(int which, Color last) {
    Color own = transition_style.colors[which];
    return own.a ? own : color_mix(last, COLOR_WHITE, .22f + .2f * (float)which);
}

/** @brief A slanted stripe that goes from one place to another, across. */
static void stripe(float x0, float x1, Color c) {
    float top = view_area.y - 4, low = view_area.y + view_area.h + 4, lean = 150;
    if (x1 > x0) {
        draw_polygon((Vec2[]){{x0 + lean, top}, {x1 + lean, top}, {x1 - lean, low}, {x0 - lean, low}}, 4, c);
    }
}

/** @brief Stripes that cross the screen: the last one, the widest, is what covers it. */
static void bands(float covered, float out, bool back, Color c) {
    const float far = view_area.w + 330, left = view_area.x - 165;
    const Color col[4] = {before_it(2, c), before_it(0, c), before_it(1, c), c};
    transform_push();
    if (back) { // the same, seen in a mirror
        transform_move(2 * view_area.x + view_area.w, 0);
        transform_scale(-1, 1);
    }
    for (int k = 0; k < 4; k++) { // the first one goes ahead when it covers, and stays behind when it opens
        float head = left + far * ease(EASE_BOTH, covered * 1.36f - .12f * (float)k),
              tail = left + far * ease(EASE_BOTH, out * 1.36f - .12f * (float)(3 - k));
        stripe(out > 0 ? tail : left - 400, covered < 1 ? head : left + far + 400, col[k]);
    }
    transform_pop();
}

/** @brief Columns of colours that jump from the floor, one after the other, and leave through the roof. */
static void bars(float covered, float out, Color c) {
    const int n = 9;
    float w = view_area.w / (float)n, high = view_area.h + 260;
    for (int k = 0; k < n; k++) {
        float wait = .055f * (float)(k < n / 2 ? n / 2 - k : k - n / 2),
              a = covered >= 1 ? 1 : ease(EASE_BACK, covered * 1.28f - wait),
              b = ease(EASE_BOTH, out * 1.28f - (.22f - wait)), top = view_area.y + view_area.h + 60 - high * a,
              low = view_area.y + view_area.h + 130 - high * b, x = view_area.x + w * (float)k;
        Color mine = k == n / 2 ? c : color_mix(before_it((k * 5 + 1) % 3, c), c, .25f);
        if (low <= top) {
            continue;
        }
        draw_polygon(
            (Vec2[]){{x - 1, top + 26}, {x + w + 1, top - 26}, {x + w + 1, low - 26}, {x - 1, low + 26}}, 4, mine);
        draw_polygon((Vec2[]){{x - 1, top + 26}, {x + w + 1, top - 26}, {x + w + 1, top - 8}, {x - 1, top + 44}}, 4,
            color_mix(mine, COLOR_WHITE, .45f)); // its edge
    }
}

/** @brief How far the edge of a star is, in one of its ten corners. */
static Vec2 star_corner(int k, float x, float y, float r, float turn) {
    float a = -PI / 2 + (float)k * PI / 5 + turn, far = k % 2 ? r * .52f : r;
    return (Vec2){x + far * SDL_cosf(a), y + far * SDL_sinf(a)};
}

/** @brief A star that grows from a place until it covers everything, and another one that opens from another. */
static void star(float covered, float out, Vec2 from, Vec2 middle, Color c) {
    const float all = 3700;
    if (covered < 1) {
        for (int pass = 0; pass < 3; pass++) {
            float u = SDL_clamp(covered * 1.24f - .12f * (float)pass, 0, 1), r = all * u * u * u, turn = (1 - u) * 1.6f;
            Color col = pass < 2 ? before_it(pass ? 1 : 0, c) : c;
            for (int k = 0; k < 10 && r > 1; k++) {
                draw_polygon((Vec2[]){from, star_corner(k, from.x, from.y, r, turn),
                                 star_corner(k + 1, from.x, from.y, r, turn)},
                    3, col);
            }
        }
        return;
    }
    for (int pass = 0; pass < 3; pass++) { // what is left outside of the star: the colours go one after the other
        float u = SDL_clamp(out * 1.24f - .12f * (float)(2 - pass), 0, 1), r = all * u * u, turn = u * .9f;
        Color col = pass < 2 ? before_it(pass ? 1 : 0, c) : c;
        if (u >= 1) {
            continue;
        }
        for (int k = 0; k < 10; k++) {
            Vec2 a = star_corner(k, middle.x, middle.y, r, turn), b = star_corner(k + 1, middle.x, middle.y, r, turn);
            float m = -PI / 2 + (float)k * PI / 5 + turn;
            Vec2 A = {middle.x + 9000 * SDL_cosf(m), middle.y + 9000 * SDL_sinf(m)},
                 B = {middle.x + 9000 * SDL_cosf(m + PI / 5), middle.y + 9000 * SDL_sinf(m + PI / 5)};
            draw_polygon((Vec2[]){a, b, B}, 3, col);
            draw_polygon((Vec2[]){a, B, A}, 3, col);
        }
    }
}

/** @brief Dots that swell from a place until they touch each other, and shrink in the same order. */
static void dots(float covered, float out, Vec2 from, Color c) {
    const float gap = 74;
    if (covered >= 1 && out <= 0) {
        draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h, c);
        return;
    }
    for (float y = view_area.y; y < view_area.y + view_area.h + gap; y += gap) {
        int row = (int)((y - view_area.y) / gap + .5f);
        for (float x = view_area.x - gap; x < view_area.x + view_area.w + gap; x += gap) {
            float px = x + (row % 2 ? gap / 2 : 0), dx = px - from.x, dy = y - from.y,
                  wait = SDL_min(SDL_sqrtf(dx * dx + dy * dy) / 1500, 1) * .55f,
                  r = gap * .82f *
                      (covered < 1 ? ease(EASE_BOTH, (covered * 1.55f - wait) / 1.0f)
                                   : 1 - ease(EASE_BOTH, (out * 1.55f - wait) / 1.0f));
            if (r > .5f) {
                draw_circle(px, y, r, c);
            }
        }
    }
}

/** @brief A circle that closes on a place, and opens from another. */
static void iris(float covered, float out, Vec2 from, Vec2 to, Color c) {
    float all = SDL_sqrtf(view_area.w * view_area.w + view_area.h * view_area.h),
          open = covered < 1 ? 1 - covered : out;
    float r = all * open * open;
    if (r < 1) {
        draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h, c);
    } else {
        Vec2 where = covered < 1 ? from : to;
        draw_hole(where.x, where.y, r, c);
    }
}

/** @brief Squares that come by chance, always in the same order, and leave in the same way. */
static void blocks(float covered, float out, Color c) {
    const float size = 80;
    int across = (int)(view_area.w / size) + 1, down = (int)(view_area.h / size) + 1;
    for (int j = 0; j < down; j++) {
        for (int i = 0; i < across; i++) {
            float wait = (float)((i * 7919 + j * 104729 + i * j * 31) % 97) / 97;
            bool there = covered < 1 ? wait < covered * 1.02f : wait >= out;
            if (there) {
                draw_sharp_rect(view_area.x + (float)i * size, view_area.y + (float)j * size, size + 1, size + 1, c);
            }
        }
    }
}

static Transition way; ///< which one is on its way
static Vec2 comes_from; ///< see transition_start()
static Vec2 opens_from; ///< see transition_opens_at()
static Color its_color; ///< the same
static void (*to_change)(void); ///< the same; NULL when it has already changed
static float since = -1; ///< seconds since it started, or -1 if there is none

/** @brief The screen changes, once. */
static void change_now(void) {
    void (*change)(void) = to_change;
    to_change = NULL;
    if (change) {
        change();
    }
}

/** @brief Starts going to another screen. */
void transition_start(Transition how, Vec2 from, Color color, void (*change)(void)) {
    for (int i = 0; to_change && i < 4;
        i++) { // what was going to change does, and if that starts another one, that one too
        change_now();
    }
    way = settings.calm ? TRANSITION_FADE : how;
    comes_from = from;
    opens_from = way == TRANSITION_STAR ? (Vec2){design_size.x / 2, design_size.y / 2} : from;
    its_color = color;
    to_change = change;
    since = 0;
}

/** @brief Where it opens. */
void transition_opens_at(Vec2 where) {
    opens_from = where;
}

/** @brief One of its times: that of the game or, if it has not said any, the usual one. */
static float lasts(float own, float usual) {
    return own > 0 ? own : usual;
}

/** @brief Is the old screen still being covered? */
bool transition_busy(void) {
    return since >= 0 && since < lasts(transition_style.cover, COVER_S);
}

/** @brief Draws it, and time goes by. */
void transition_draw(void) {
    if (since < 0) {
        return;
    }
    float cover = lasts(transition_style.cover, COVER_S), open = lasts(transition_style.open, OPEN_S),
          opens = cover + SDL_max(transition_style.hold, 0);
    since += input.dt;
    if (since >= cover) {
        change_now();
    }
    if (since >= opens + open) {
        since = -1;
        return;
    }
    float covered = SDL_min(since / cover, 1), out = SDL_max((since - opens) / open, 0);
    switch (way) {
        case TRANSITION_BANDS:
        case TRANSITION_BACK:
            bands(covered, out, way == TRANSITION_BACK, its_color);
            break;
        case TRANSITION_BARS:
            bars(covered, out, its_color);
            break;
        case TRANSITION_STAR:
            star(covered, out, comes_from, opens_from, its_color);
            break;
        case TRANSITION_DOTS:
            dots(covered, out, comes_from, its_color);
            break;
        case TRANSITION_IRIS:
            iris(covered, out, comes_from, opens_from, its_color);
            break;
        case TRANSITION_BLOCKS:
            blocks(covered, out, its_color);
            break;
        default:
            draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h,
                color_fade(its_color, covered < 1 ? covered : 1 - out));
            break;
    }
}
