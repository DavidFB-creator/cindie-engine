/**
 * @file wipe.c
 * @brief The ways of going from one screen to another.
 */
#include "draw/wipe.h"
#include "base/settings.h"
#include "base/random.h"
#include <SDL3/SDL.h>

/** The colours of the stripes, the columns and the stars. */
static const Uint32 COLOURS[6] = {0xF2789F, 0xFFC94D, 0x2F9FD0, 0x35B98A, 0xFF6B45, 0x12272B};

/** @brief Quick at the start, soft at the end, and it goes a little too far before it stops. */
static float spring_to(float u) {
    u = SDL_clamp(u, 0, 1) - 1;
    return 1 + 2.3f * u * u * u + 1.3f * u * u;
}

/** @brief Slow at both ends. */
static float smooth(float u) {
    u = SDL_clamp(u, 0, 1);
    return u * u * (3 - 2 * u);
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
    const Color col[4] = {color_hex(COLOURS[2]), color_hex(COLOURS[0]), color_hex(COLOURS[1]), c};
    transform_push();
    if (back) { // the same, seen in a mirror
        transform_move(2 * view_area.x + view_area.w, 0);
        transform_scale(-1, 1);
    }
    for (int k = 0; k < 4; k++) { // the first one goes ahead when it covers, and stays behind when it opens
        float head = left + far * smooth(covered * 1.36f - .12f * (float)k),
              tail = left + far * smooth(out * 1.36f - .12f * (float)(3 - k));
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
              a = covered >= 1 ? 1 : spring_to(covered * 1.28f - wait), b = smooth(out * 1.28f - (.22f - wait)),
              top = view_area.y + view_area.h + 60 - high * a, low = view_area.y + view_area.h + 130 - high * b,
              x = view_area.x + w * (float)k;
        Color mine = k == n / 2 ? c : color_mix(color_hex(COLOURS[(k * 5 + 1) % 6]), c, .25f);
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

/** @brief A star that grows from a place until it covers everything, and another one that opens in the middle. */
static void star(float covered, float out, Vec2 from, Color c) {
    const float all = 3700;
    if (covered < 1) {
        for (int pass = 0; pass < 3; pass++) {
            float u = SDL_clamp(covered * 1.24f - .12f * (float)pass, 0, 1), r = all * u * u * u, turn = (1 - u) * 1.6f;
            Color col = pass < 2 ? color_hex(COLOURS[pass ? 1 : 0]) : c;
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
        Color col = pass < 2 ? color_hex(COLOURS[pass ? 1 : 0]) : c;
        if (u >= 1) {
            continue;
        }
        for (int k = 0; k < 10; k++) {
            Vec2 a = star_corner(k, 640, 360, r, turn), b = star_corner(k + 1, 640, 360, r, turn);
            float m = -PI / 2 + (float)k * PI / 5 + turn;
            Vec2 A = {640 + 9000 * SDL_cosf(m), 360 + 9000 * SDL_sinf(m)},
                 B = {640 + 9000 * SDL_cosf(m + PI / 5), 360 + 9000 * SDL_sinf(m + PI / 5)};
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
                      (covered < 1 ? smooth((covered * 1.55f - wait) / 1.0f) : 1 - smooth((out * 1.55f - wait) / 1.0f));
            if (r > .5f) {
                draw_circle(px, y, r, c);
            }
        }
    }
}

/** @brief Draws one of them at a moment. */
void wipe_draw(Wipe how, float covered, float opened, Vec2 from, Color color) {
    if (settings.calm) { // it only fades
        draw_sharp_rect(
            view_area.x, view_area.y, view_area.w, view_area.h, color_fade(color, covered < 1 ? covered : 1 - opened));
        return;
    }
    if (how != WIPE_BARS && opened > 0) {
        opened = .14f + .86f * opened; // it does not stay still
    }
    switch (how) {
        case WIPE_BARS:
            bars(covered, opened, color);
            break;
        case WIPE_STAR:
            star(covered, opened, from, color);
            break;
        case WIPE_DOTS:
            dots(covered, opened, from, color);
            break;
        default:
            bands(covered, opened, how == WIPE_BACK, color);
            break;
    }
}
