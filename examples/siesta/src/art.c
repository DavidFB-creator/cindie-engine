/**
 * @file art.c
 * @brief The drawings of Siesta. Each thing is a function that is called several times: for its shadow, for its outline and for its colour.
 */
#include "art.h"
#include "base/settings.h"
#include "base/text.h"
#include "graphics/images.h"

/** How thick the outline is. */
#define OUTLINE 3.1f

/** @brief The colours for playing: those of a fruit stall in August. */
static const Uint32 CARTOON[ROLES] = {[GROUND] = 0xE2BC77,
    [GROUND_MARK] = 0xD2A961,
    [PATH] = 0xF9E7BC,
    [PATH_MARK] = 0xEBD09A,
    [PATH_EDGE] = 0xA8743F,
    [WALL] = 0xFFF6E0,
    [WALL_SHADE] = 0xD9C3A0,
    [ROOF] = 0xE2653A,
    [ROOF_LINE] = 0xC24D2B,
    [ROOF_SHADE] = 0x8F3423,
    [STRIPE] = 0x2F7FC2,
    [DARK] = 0x2B1A22,
    [LEAF] = 0x6FA33A,
    [LEAF_LIGHT] = 0xB3CF52,
    [LEAF_DARK] = 0x3C6F35,
    [TRUNK] = 0x8A5430,
    [RED] = 0xE8364A,
    [BLUE] = 0x2F7FC2,
    [YELLOW] = 0xFFC42E,
    [SKIN] = 0xF6B585,
    [HAIR] = 0x4B2A20,
    [WHITE] = 0xFFFDF3,
    [GREY] = 0xB4BDC8,
    [FRUIT] = 0xFF8F2B};
/** @brief Those of the murals, which are then painted on tiles: see tiles.h. */
static const Uint32 TILES[ROLES] = {[GROUND] = 0xF7F1E1,
    [GROUND_MARK] = 0xE2E2E2,
    [PATH] = 0xC9D3E4,
    [PATH_MARK] = 0xB3C1DA,
    [PATH_EDGE] = 0x4A68A6,
    [WALL] = 0xFFFFFF,
    [WALL_SHADE] = 0x9FB2D6,
    [ROOF] = 0x5A79B5,
    [ROOF_LINE] = 0x34569A,
    [ROOF_SHADE] = 0x1F3F86,
    [STRIPE] = 0x34569A,
    [DARK] = 0x12285E,
    [LEAF] = 0x6C88BE,
    [LEAF_LIGHT] = 0xA9BCDD,
    [LEAF_DARK] = 0x34569A,
    [TRUNK] = 0x34569A,
    [RED] = 0x2A4B93,
    [BLUE] = 0x4A6BAF,
    [YELLOW] = 0xFFC02E,
    [SKIN] = 0xE6EBF4,
    [HAIR] = 0x23418A,
    [WHITE] = 0xFFFFFF,
    [GREY] = 0xB3C1DA,
    [FRUIT] = 0xFFB020};
/** @brief The ones in use. */
static const Uint32 *colors = CARTOON;
/** @brief How thick the outline is now. */
static float outline_thick = OUTLINE;
/** @brief Its colour. */
static Uint32 outline_color = 0x2B1A22;
/** @brief Which of the three times this is. */
static ArtPass pass;
static float base_y; ///< the floor of what is being drawn, for its shadow
static const Vec2 FALLS = {.46f, .17f}; ///< where shadows go, for each unit of height

Color art_color(int role) {
    return color_hex(colors[role]);
}

/** @brief The same, for here. */
static Color col(int role) {
    return color_hex(colors[role]);
}

/** @brief The colour of the outline. */
static Color outline(void) {
    return color_hex(outline_color);
}

/** @brief A number from 0 to 1 that looks like chance, always the same for the same one. */
static float always(int i) {
    float v = SDL_sinf((float)i * 127.1f) * 43758.5f;
    return v - SDL_floorf(v);
}

/** @brief Where the shadow of a point falls. */
static Vec2 cast(float x, float y) {
    float h = base_y - y;
    return (Vec2){x + h * FALLS.x, base_y + h * FALLS.y};
}

/** @brief A shape without dents. */
static void poly(const Vec2 *p, int n, int role) {
    Vec2 q[24];
    if (pass == PASS_SHADOW) {
        for (int i = 0; i < n; i++) {
            q[i] = cast(p[i].x, p[i].y);
        }
        draw_round_polygon(q, n, 2, COLOR_WHITE);
        return;
    }
    if (pass == PASS_LINE) {
        draw_round_polygon(p, n, outline_thick * 2, outline());
        return;
    }
    draw_polygon(p, n, col(role));
}

/** @brief A rectangle. */
static void box(float x, float y, float w, float h, float r, int role) {
    if (pass == PASS_SHADOW) {
        poly((Vec2[]){{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}, 4, role);
        return;
    }
    if (pass == PASS_LINE) {
        float l = outline_thick;
        draw_rect(x - l, y - l, w + 2 * l, h + 2 * l, r + l, outline());
        return;
    }
    draw_rect(x, y, w, h, r, col(role));
}

/** @brief An ellipse. */
static void oval(float x, float y, float rx, float ry, int role) {
    if (pass == PASS_SHADOW) {
        Vec2 a = cast(x, y);
        draw_ellipse(a.x, a.y, rx, SDL_max(ry * SDL_fabsf(FALLS.y) * 1.2f, 3), COLOR_WHITE);
        return;
    }
    if (pass == PASS_LINE) {
        draw_ellipse(x, y, rx + outline_thick, ry + outline_thick, outline());
        return;
    }
    draw_ellipse(x, y, rx, ry, col(role));
}

/** @brief A thick line, with round ends. */
static void bar(float x0, float y0, float x1, float y1, float thick, int role) {
    if (pass == PASS_SHADOW) {
        Vec2 a = cast(x0, y0), b = cast(x1, y1);
        draw_line(a.x, a.y, b.x, b.y, thick * .8f, COLOR_WHITE);
        return;
    }
    draw_line(
        x0, y0, x1, y1, thick + (pass == PASS_LINE ? outline_thick * 2 : 0), pass == PASS_LINE ? outline() : col(role));
}

/** @brief A line that is only seen inside: it has neither outline nor shadow. */
static void mark(float x0, float y0, float x1, float y1, float thick, int role) {
    if (pass == PASS_FILL) {
        draw_line(x0, y0, x1, y1, thick, col(role));
    }
} // only inside

/** @brief The same with an ellipse. */
static void spot(float x, float y, float rx, float ry, int role) {
    if (pass == PASS_FILL) {
        draw_ellipse(x, y, rx, ry, col(role));
    }
}

/** @brief The same with a shape. */
static void face(const Vec2 *p, int n, int role) {
    if (pass == PASS_FILL) {
        draw_polygon(p, n, col(role));
    }
}

/** @brief The same with a rectangle. */
static void patch(float x, float y, float w, float h, float r, int role) {
    if (pass == PASS_FILL) {
        draw_rect(x, y, w, h, r, col(role));
    }
}

/** @brief A house: its front, its side and the two sides of its roof, seen from above and from the left. */
static void house(float x, float y, float w, float h, float deep, int kind) {
    float dx = deep * .42f, dy = -deep * .40f, up = deep * .34f;
    Vec2 side[] = {{x + w, y}, {x + w, y - h}, {x + w + dx / 2, y - h + dy / 2 - up}, {x + w + dx, y - h + dy},
        {x + w + dx, y + dy}};
    poly(side, 5, WALL_SHADE);
    box(x, y - h, w, h, 0, WALL);
    Vec2 roof[] = {{x - 7, y - h + 5}, {x + w + 5, y - h + 5}, {x + w + dx / 2 + 5, y - h + dy / 2 - up},
        {x + dx / 2 - 7, y - h + dy / 2 - up}};
    poly(roof, 4, ROOF);
    for (float i = 6; i < w + 8; i += 13) {
        mark(x - 7 + i, y - h + 3, x + dx / 2 - 7 + i, y - h + dy / 2 - up + 3, 3, ROOF_LINE);
    }
    mark(x - 6, y - h + 5, x + w + 4, y - h + 5, 4, ROOF_SHADE);
    mark(x + dx / 2 - 6, y - h + dy / 2 - up, x + w + dx / 2 + 4, y - h + dy / 2 - up, 4.5f, ROOF_SHADE);
    patch(x, y - h + 8, w, 6, 0, WALL_SHADE);
    patch(x, y - 16, w, 16, 0, STRIPE);
    face((Vec2[]){{x + w, y}, {x + w, y - 16}, {x + w + dx, y + dy - 16}, {x + w + dx, y + dy}}, 4, DARK);
    for (int i = 0; i * 62 + 50 < w; i++) {
        float wx = x + 16 + (float)i * 62;
        if ((i + kind) % 3 == 1) {
            patch(wx, y - 54, 32, 54, 14, kind % 2 ? BLUE : LEAF_DARK);
            patch(wx + 4, y - 50, 24, 50, 11, DARK);
            for (int k = 0; k < 5; k++) {
                mark(wx + 7 + (float)k * 4.5f, y - 44, wx + 7 + (float)k * 4.5f, y - 3, 2, k % 2 ? YELLOW : WHITE);
            }
        } else {
            patch(wx - 3, y - h * .78f - 3, 36, 40, 1, WALL_SHADE);
            patch(wx, y - h * .78f, 30, 34, 0, DARK);
            for (int k = 0; k < 3 + (i + kind) % 3; k++) {
                patch(wx, y - h * .78f + (float)k * 7, 30, 5.4f, 0, LEAF);
            }
            spot(wx + 15, y - h * .78f + 38, 17, 5, LEAF_DARK);
            for (int k = 0; k < 4; k++) {
                spot(wx + 3 + (float)k * 8, y - h * .78f + 35, 4, 4, RED);
            }
        }
    }
}

/** @brief The church, with its clock at three. */
static void church(float x, float y) {
    house(x - 128, y, 128, 74, 92, 5);
    float w = 58, h = 130, dx = 20, dy = -19;
    poly((Vec2[]){{x + w, y}, {x + w, y - h}, {x + w + dx, y - h + dy}, {x + w + dx, y + dy}}, 4, WALL_SHADE);
    box(x, y - h, w, h, 0, WALL);
    poly((Vec2[]){{x - 5, y - h + 3}, {x + w + 3, y - h + 3}, {x + w / 2 + dx / 2, y - h - 50}}, 3, ROOF);
    poly((Vec2[]){{x + w + 3, y - h + 3}, {x + w + dx + 4, y - h + dy}, {x + w / 2 + dx / 2, y - h - 50}}, 3,
        ROOF_SHADE);
    bar(x + w / 2 + dx / 2, y - h - 50, x + w / 2 + dx / 2, y - h - 72, 3, DARK);
    bar(x + w / 2 + dx / 2 - 7, y - h - 64, x + w / 2 + dx / 2 + 7, y - h - 64, 3, DARK);
    patch(x + 15, y - h + 16, 28, 40, 14, DARK);
    spot(x + 29, y - h + 40, 9, 9, YELLOW);
    patch(x + 20, y - h + 40, 18, 8, 2, YELLOW);
    spot(x + 29, y - h + 84, 19, 19, BLUE);
    spot(x + 29, y - h + 84, 15.5f, 15.5f, WHITE);
    mark(x + 29, y - h + 84, x + 29, y - h + 73, 3, DARK);
    mark(x + 29, y - h + 84, x + 37, y - h + 84, 3.5f, RED);
    patch(x, y - 16, w, 16, 0, STRIPE);
}

/** @brief An orange tree; kind is 0 if it has oranges. */
static void tree(float x, float y, float s, int kind) {
    bar(x, y, x + 2 * s, y - 42 * s, 9 * s, TRUNK);
    static const float AT[][3] = {
        {-20, -48, 20}, {20, -46, 20}, {0, -66, 24}, {-12, -60, 21}, {14, -62, 20}, {0, -46, 20}};
    for (int i = 0; i < 6; i++) {
        oval(x + AT[i][0] * s, y + AT[i][1] * s, AT[i][2] * s, AT[i][2] * s * .9f, LEAF_DARK);
    }
    for (int i = 0; i < 6; i++) {
        spot(x + (AT[i][0] - 3) * s, y + (AT[i][1] - 4) * s, AT[i][2] * .84f * s, AT[i][2] * .74f * s, LEAF);
    }
    for (int i = 0; i < 4; i++) {
        spot(x + (AT[i][0] - 7) * s, y + (AT[i][1] - 10) * s, AT[i][2] * .42f * s, AT[i][2] * .34f * s, LEAF_LIGHT);
    }
    for (int i = 0; i < 7 && !kind; i++) {
        spot(x + (always(i + (int)x) * 56 - 28) * s, y - (40 + always(i + 7) * 38) * s, 4.4f * s, 4.4f * s, FRUIT);
    }
}

/** @brief A pot with flowers of a colour. */
static void pot(float x, float y, float s, int flower) {
    poly((Vec2[]){{x - 10 * s, y - 17 * s}, {x + 10 * s, y - 17 * s}, {x + 7 * s, y}, {x - 7 * s, y}}, 4, ROOF);
    for (int i = 0; i < 5; i++) {
        oval(x + (float)(i - 2) * 5 * s, y - (22 + (float)(i % 2) * 7) * s, 6.5f * s, 6 * s, LEAF);
    }
    for (int i = 0; i < 4; i++) {
        spot(x + (float)(i * 6 - 9) * s, y - (25 + (float)(i % 2) * 6) * s, 3.6f * s, 3.6f * s, flower);
    }
}

/** @brief How loud somebody is: arcs that come out of them. */
static void noise(float x, float y, float s, float time) {
    if (pass != PASS_FILL) {
        return;
    }
    for (int i = 0; i < 3; i++) {
        Vec2 a[9];
        float r = s * (.55f + .4f * (float)i + .12f * SDL_sinf(time * 6 + (float)i));
        draw_stroke(a, curve_arc(a, x, y, r, r, -.85f, .35f, 8), 3.4f - .5f * (float)i, col(RED));
    }
}

/** @brief Him, who is the middle of everything. */
static void grandpa(float x, float y, float time) { // the middle of everything
    float b = SDL_sinf(time * 1.5f) * 3;
    Vec2 c[21];
    int n = curve_quadratic(c, (Vec2){x - 122, y - 62}, (Vec2){x, y + 48}, (Vec2){x + 122, y - 62}, 20);
    for (int i = 0; i < n - 1; i++) {
        bar(c[i].x, c[i].y - 8, c[i + 1].x, c[i + 1].y - 8, 30, BLUE);
    }
    oval(x + 14, y - 34 - b, 46, 31 + b, WHITE);
    for (int k = -2; k < 3; k++) {
        mark(x + 14 + (float)k * 15, y - 62 - b + SDL_fabsf((float)k) * 6, x + 14 + (float)k * 15, y, 3, BLUE);
    }
    bar(x + 48, y - 28, x + 96, y - 56, 21, GREY);
    oval(x + 106, y - 68, 11, 14, SKIN);
    oval(x + 92, y - 74, 10, 13, SKIN);
    oval(x - 62, y - 54, 27, 25, SKIN);
    oval(x - 84, y - 50, 6, 8, SKIN);
    oval(x - 47, y - 44, 17, 7.5f, WHITE);
    oval(x - 42, y - 54, 9, 7.5f, SKIN);
    mark(x - 62, y - 58, x - 53, y - 57, 2.6f, DARK);
    bar(x - 36, y - 28, x + 14, y - 52 - b, 13, SKIN);
    oval(x + 18, y - 54 - b, 9, 9, SKIN);
    oval(x - 72, y - 72, 42, 12, YELLOW);
    oval(x - 76, y - 83, 24, 18, YELLOW);
    patch(x - 99, y - 81, 46, 7, 2, DARK);
    for (int i = 0; i < n - 1; i++) {
        bar(c[i].x, c[i].y + 4, c[i + 1].x, c[i + 1].y + 4, 28, RED);
    }
    for (int i = 2; i < n - 1; i += 3) {
        mark(c[i].x, c[i].y - 9, c[i].x, c[i].y + 16, 9, WHITE);
    }
}

/** @brief His snores. */
static void zs(float x, float y, float time) {
    if (pass == PASS_FILL) {
        for (int i = 0; i < 3; i++) {
            float go = SDL_fmodf(time * .3f + (float)i / 3, 1);
            text_draw(FONT_BOLD, 26 + 30 * go, 0, x + go * 52, y - go * 90, ALIGN_CENTER,
                color_fade(col(BLUE), SDL_min(go * 5, 1) * (1 - go * go)), "Z");
        }
    }
}

Gone art_gone[MOST_GONE];
float art_jolt;

/** @brief Something that goes and comes, and is still with less motion. */
static float wob(float time, float speed, float much) {
    return settings.calm ? 0 : SDL_sinf(time * speed) * much;
}

void art_words(float size, float x, float y, Align align, Color color, const char *text) {
    for (int i = 0; i < 10; i++) {
        float a = (float)i * PI / 5;
        text_draw(FONT_BOLD, size, 0, x + SDL_cosf(a) * size * .11f, y + SDL_sinf(a) * size * .11f + size * .03f, align,
            outline(), text);
    }
    text_draw(FONT_BOLD, size, 0, x, y, align, color, text);
}

// ---------- who makes noise

/** @brief A head, with its hair and its eyes. */
static void head(float x, float y, float r, int hair) {
    oval(x, y, r, r * .96f, SKIN);
    oval(x - 1.5f, y - r * .62f, r * .96f, r * .56f, hair);
    spot(x + r * .2f, y + r * .02f, r * .16f, r * .22f, DARK);
    spot(x + r * .68f, y + r * .02f, r * .16f, r * .22f, DARK);
}

/** @brief A child, with a ball or with a pot on the head. */
static void kid(const Someone *s, float time, bool quiet) {
    float x = s->at.x, y = s->at.y + 8, step = s->far * .2f + (float)s->which,
          leg = s->held > 0 || quiet ? 0 : SDL_sinf(step) * 7,
          hop = s->held > 0 || quiet ? 0 : SDL_fabsf(SDL_cosf(step)) * 3;
    static const int SHIRTS[] = {RED, YELLOW, LEAF, BLUE, FRUIT};
    bar(x - 3, y - 11, x - 4 - leg, y - 1, 5.4f, BLUE);
    bar(x + 4, y - 11, x + 4 + leg, y - 1, 5.4f, BLUE);
    y -= hop;
    box(x - 10, y - 26, 20, 17, 7, s->kind == POT ? WHITE : SHIRTS[s->which % 5]);
    bool up = s->kind == POT && !quiet;
    bar(x - 8, y - 21, x - 15, y - (up ? 30 : 14) + leg * .7f, 4.8f, SKIN);
    bar(x + 8, y - 21, x + 16, y - (up ? 30 : 14) - leg * .7f, 4.8f, SKIN);
    head(x, y - 36, 13.5f, s->which % 3 ? HAIR : ROOF_LINE);
    if (quiet || s->held > 0) {
        mark(x + 2, y - 29, x + 8, y - 30, 2.4f, RED);
    } else {
        spot(x + 6, y - 29, 3.8f, 3.4f, DARK);
    }
    if (s->potted) { // and he hits it with a spoon
        box(x - 16, y - 58, 32, 19, 5, GREY);
        box(x - 20, y - 43, 40, 5, 2, GREY);
        bar(x + 16, y - 52, x + 28, y - 54, 4, DARK);
        mark(x - 11, y - 54, x - 11, y - 46, 3, WHITE);
        bar(x - 15, y - 30, x - 22, y - 52 + wob(time, 16, 7), 3.4f, TRUNK);
    } else if (s->kind == KID && s->which % 2 == 0 && !quiet) {
        float bounce = s->held > 0 ? 0 : SDL_fabsf(SDL_sinf(step * .6f)) * 20;
        oval(x + 27, y - 8 - bounce + hop, 8.6f, 8.6f, WHITE);
        spot(x + 27, y - 8 - bounce + hop, 3.4f, 3.4f, DARK);
    }
}

/** @brief A mosquito. */
static void mosquito(const Someone *s, float time) {
    float x = s->at.x, y = s->at.y - 16, flap = settings.calm ? .5f : SDL_fabsf(SDL_sinf(time * 42 + (float)s->which));
    for (int k = -1; k <= 1; k += 2) {
        if (pass == PASS_FILL) {
            transform_push();
            transform_move(x - 2, y - 7);
            transform_rotate((float)k * (.35f + .6f * flap) - .35f);
            draw_ellipse(0, -13, 6.5f, 14, color_fade(color_hex(0xDDF1F7), .85f));
            draw_ring(0, -13, 6, 1.2f, color_fade(outline(), .35f));
            transform_pop();
        }
    }
    bar(x - 17, y + 6, x - 2, y, 7.5f, DARK);
    mark(x - 13, y + 4.5f, x - 11, y + 3.5f, 7.5f, WHITE);
    for (int k = 0; k < 3; k++) {
        bar(x - 4 + (float)k * 3, y + 2, x - 10 + (float)k * 6, y + 15, 1.3f, DARK);
    }
    oval(x + 3, y - 2, 8.5f, 8, DARK);
    bar(x + 9, y, x + 21, y + 8, 1.8f, DARK);
    spot(x + 5, y - 4, 3.7f, 4.2f, WHITE);
    spot(x + 6, y - 3.5f, 1.8f, 2.2f, RED);
}

/** @brief A melon. */
static void melon(float x, float y, float r) {
    oval(x, y, r, r * .84f, LEAF_LIGHT);
    mark(x - r * .6f, y, x + r * .6f, y, 1.7f, LEAF_DARK);
    mark(x - r * .5f, y - r * .4f, x + r * .5f, y - r * .4f, 1.5f, LEAF_DARK);
}

/** @brief The one who sells melons. When he is quiet, his horn hangs its head. */
static void van(const Someone *s, float time, bool quiet) {
    float x = s->at.x, y = s->at.y + 12 + (quiet ? 0 : wob(time, 24, .9f));
    oval(x - 36, y - 10, 13, 13, DARK);
    oval(x + 38, y - 10, 13, 13, DARK);
    spot(x - 36, y - 10, 5.5f, 5.5f, GREY);
    spot(x + 38, y - 10, 5.5f, 5.5f, GREY);
    for (int i = 0; i < 9; i++) {
        melon(x - 54 + (float)(i % 5) * 16 + (float)(i / 5) * 8, y - 63 - (float)(i / 5) * 13, 11.5f);
    }
    box(x - 68, y - 58, 88, 46, 5, WHITE);
    patch(x - 68, y - 32, 88, 10, 0, LEAF);
    poly((Vec2[]){{x + 20, y - 65}, {x + 44, y - 63}, {x + 63, y - 40}, {x + 66, y - 14}, {x + 20, y - 14}}, 5, WHITE);
    face((Vec2[]){{x + 27, y - 59}, {x + 42, y - 57}, {x + 56, y - 40}, {x + 27, y - 40}}, 4, BLUE);
    spot(x + 38, y - 46, 8, 8, SKIN);
    mark(x + 34, y - 42, x + 43, y - 42, 3.4f, HAIR);
    patch(x + 29, y - 57, 17, 5, 2, YELLOW);
    spot(x + 63, y - 24, 4, 5, YELLOW);
    bar(x + 10, y - 64, x + 14, y - 79, 4.5f, DARK);
    float drop = quiet ? 16 : 0; // the horn hangs its head
    poly((Vec2[]){{x + 8, y - 83 + drop * .2f}, {x + 42, y - 101 + drop * 1.7f}, {x + 42 - drop * .6f, y - 65 + drop}},
        3, YELLOW);
    oval(x + 42 - drop * .3f, y - 83 + drop * 1.3f, 7, 18, RED);
}

/** @brief The scooter. */
static void scooter(const Someone *s, float time, bool quiet) {
    float x = s->at.x, y = s->at.y + 8, shake = quiet ? 0 : wob(time, 45, .8f);
    oval(x - 18, y - 9, 10, 10, DARK);
    oval(x + 20, y - 9, 10, 10, DARK);
    spot(x - 18, y - 9, 4.4f, 4.4f, GREY);
    spot(x + 20, y - 9, 4.4f, 4.4f, GREY);
    y += shake;
    int paint = s->which % 2 ? RED : BLUE;
    poly((Vec2[]){{x - 27, y - 15}, {x - 22, y - 29}, {x - 3, y - 27}, {x + 1, y - 12}}, 4, paint);
    bar(x, y - 13, x + 14, y - 12, 7.5f, paint);
    bar(x + 15, y - 13, x + 20, y - 40, 7.5f, paint);
    bar(x + 14, y - 42, x + 25, y - 43, 4.4f, DARK);
    spot(x + 22, y - 33, 4.4f, 4.4f, YELLOW);
    bar(x - 9, y - 32, x + 3, y - 19, 8.5f, GREY);
    box(x - 18, y - 53, 18, 25, 8, WHITE);
    bar(x - 6, y - 46, x + 17, y - 41, 6, SKIN);
    oval(x - 6, y - 64, 15.5f, 15, s->which % 2 ? YELLOW : RED);
    patch(x, y - 68, 11, 10, 4, DARK);
    mark(x - 20, y - 61, x - 1, y - 61, 3, WHITE);
    if (pass == PASS_FILL) {
        for (int k = 0; k < (quiet ? 5 : 3); k++) {
            float go = settings.calm ? .4f : SDL_fmodf(time * (quiet ? .9f : 1.7f) + (float)k * .31f, 1);
            draw_circle(
                x - 34 - go * 30, y - 10 - go * 15, 5 + 10 * go, color_fade(col(quiet ? HAIR : GREY), .75f * (1 - go)));
        }
    }
}

/** @brief The body of a grown-up. */
static void person(float x, float y, int coat, int legs, float step) {
    float leg = SDL_sinf(step) * 7;
    bar(x - 4, y - 18, x - 5 - leg, y - 1, 7, legs);
    bar(x + 5, y - 18, x + 5 + leg, y - 1, 7, legs);
    box(x - 13, y - 45, 26, 30, 9, coat);
}

/** @brief The knife grinder, with his bicycle and his pipes. */
static void grinder(const Someone *s, float time, bool quiet) {
    float x = s->at.x, y = s->at.y + 8, step = s->held > 0 || quiet ? 0 : s->far * .16f;
    person(x - 12, y, TRUNK, GREY, step);
    oval(x + 12, y - 13, 14, 14, DARK);
    spot(x + 12, y - 13, 10.5f, 10.5f, PATH);
    for (int k = 0; k < 4; k++) {
        float a = step * .8f + (float)k * PI / 4;
        mark(x + 12 - SDL_cosf(a) * 10, y - 13 - SDL_sinf(a) * 10, x + 12 + SDL_cosf(a) * 10, y - 13 + SDL_sinf(a) * 10,
            1.6f, DARK);
    }
    bar(x + 12, y - 13, x + 3, y - 34, 4, RED);
    bar(x - 4, y - 36, x + 22, y - 36, 4, RED);
    oval(x + 22, y - 43, 10, 10, GREY); // his stone
    spot(x + 22, y - 43, 3, 3, DARK);
    bar(x - 4, y - 38, x + 8, y - 37, 5.5f, SKIN);
    head(x - 12, y - 58, 14, DARK);
    box(x - 27, y - 74, 32, 8, 4, LEAF_DARK);
    if (!quiet) { // the pipes
        for (int k = 0; k < 5; k++) {
            bar(x - 2 + (float)k * 3.6f, y - 55, x - 2 + (float)k * 3.6f, y - 47 + (float)k * 1.8f, 3, FRUIT);
        }
    }
    (void)time;
}

/** @brief One of the band: what it plays depends on its number. */
static void musician(int which, float x, float y, float step, float time, bool quiet) {
    float hop = quiet ? 0 : SDL_fabsf(SDL_sinf(step)) * 4;
    person(x, y - hop * .3f, RED, WHITE, quiet ? 0 : step);
    y -= hop;
    mark(x, y - 42, x, y - 20, 3, YELLOW);
    for (int k = 0; k < 3; k++) {
        mark(x - 7, y - 39 + (float)k * 7, x + 7, y - 39 + (float)k * 7, 2, YELLOW);
    }
    head(x, y - 58, 14.5f, HAIR);
    box(x - 13, y - 82, 26, 15, 3, RED);
    box(x - 11, y - 69, 28, 5, 2, DARK);
    oval(x, y - 87, 4.5f, 7, WHITE);
    switch (which % MUSICIANS) {
        case 0: // the big drum
            oval(x + 17, y - 27, 23, 23, RED);
            spot(x + 19, y - 27, 18.5f, 18.5f, WHITE);
            spot(x + 19, y - 27, 7, 7, YELLOW);
            bar(x + 2, y - 46, x + 15, y - 45 + wob(time, 11, 11), 4, TRUNK);
            oval(x + 17, y - 45 + wob(time, 11, 11), 5, 5, WHITE);
            break;
        case 1: // the trumpet
            bar(x + 9, y - 51, x + 32, y - 55, 5, YELLOW);
            poly((Vec2[]){{x + 29, y - 56}, {x + 45, y - 68}, {x + 46, y - 44}}, 3, YELLOW);
            bar(x + 10, y - 38, x + 22, y - 50, 5.5f, SKIN);
            break;
        case 2: // the tuba
            oval(x + 6, y - 33, 19, 19, YELLOW);
            spot(x + 6, y - 33, 9, 9, RED);
            poly((Vec2[]){{x + 13, y - 48}, {x - 2, y - 101}, {x + 44, y - 103}}, 3, YELLOW);
            oval(x + 21, y - 103, 23, 8, FRUIT);
            break;
        case 3: // the cymbals
            for (int k = -1; k <= 1; k += 2) {
                float open = 13 + wob(time, 11, 6);
                bar(x + (float)k * 9, y - 38, x + 6 + (float)k * open, y - 33, 5, SKIN);
                oval(x + 6 + (float)k * (open + 3), y - 33, 5, 18, YELLOW);
            }
            break;
        default: // the clarinet
            bar(x + 9, y - 50, x + 29, y - 28, 5.5f, DARK);
            oval(x + 31, y - 26, 7, 6, DARK);
            mark(x + 15, y - 45, x + 18, y - 41, 2.4f, WHITE);
            mark(x + 21, y - 38, x + 24, y - 34, 2.4f, WHITE);
    }
}

/** @brief Any of those who make noise. */
static void someone(const Someone *s, float time, bool quiet) {
    switch (s->kind) {
        case KID:
        case POT:
            kid(s, time, quiet);
            break;
        case MOSQUITO:
            mosquito(s, time);
            break;
        case SCOOTER:
            scooter(s, time, quiet);
            break;
        case MELONS:
            van(s, time, quiet);
            break;
        case GRINDER:
            grinder(s, time, quiet);
            break;
        default:
            musician(s->which, s->at.x, s->at.y + 8, s->held > 0 ? 0 : s->far * .17f + (float)s->which, time, quiet);
    }
}

// ---------- who stops it

/** @brief A slipper, turned. */
static void slipper_shape(float x, float y, float turned, float grow) {
    for (int k = pass == PASS_FILL ? 1 : 0; k < 2; k++) {
        float more = k ? 0 : outline_thick / grow;
        transform_push();
        transform_move(x, y);
        transform_rotate(turned);
        transform_scale(grow, grow);
        if (pass != PASS_SHADOW) {
            draw_ellipse(0, 0, 15 + more, 7 + more, k ? col(FRUIT) : outline());
            if (k) {
                draw_ellipse(5.5f, -.5f, 8.5f, 7, col(BLUE));
                draw_circle(7.5f, -1.5f, 2.6f, col(WHITE));
            }
        }
        transform_pop();
        if (pass == PASS_LINE) {
            break;
        }
    }
}

/** @brief Granny, with her arm up, or throwing. */
static void granny(float x, float y, int step, float since, float aim, float time) {
    float left = SDL_cosf(aim) < 0 ? -1.f : 1.f, go = SDL_clamp(since / .22f, 0, 1), sway = wob(time, 2, 1);
    bar(x - 9, y, x - 9, y - 9, 8, SKIN);
    bar(x + 10, y, x + 10, y - 9, 8, SKIN);
    poly((Vec2[]){{x - 17, y - 52}, {x + 17, y - 52}, {x + 28, y - 7}, {x - 28, y - 7}}, 4,
        step == 2   ? LEAF_DARK
        : step == 3 ? BLUE
                    : DARK);
    for (int i = 0; i < 11; i++) {
        spot(x - 20 + (float)(i % 4) * 12 + (float)(i / 4 % 2) * 5, y - 15 - (float)(i / 4) * 12, 2.3f, 2.3f, WHITE);
    }
    face((Vec2[]){{x - 10, y - 37}, {x + 11, y - 37}, {x + 16, y - 11}, {x - 15, y - 11}}, 4, step ? YELLOW : RED);
    if (step == 3) { // she carries more
        slipper_shape(x - 20, y - 22, 1.3f, .7f);
        slipper_shape(x + 21, y - 22, 1.8f, .7f);
    }
    bar(x - left * 15, y - 47, x - left * 27, y - 27, 10, SKIN);
    float arm = -1.15f + 1.9f * (1 - go); // from in front of her back to over her head
    Vec2 hand = {x + left * (15 + SDL_cosf(arm) * 25), y - 47 + SDL_sinf(arm) * 25 + sway};
    bar(x + left * 15, y - 47, hand.x, hand.y, 10, SKIN);
    if (go >= 1) {
        slipper_shape(hand.x + left * 3, hand.y - 9, left * -1.1f, 1.15f);
    }
    y += sway;
    oval(x - left * 15, y - 85, 12, 12, GREY);
    oval(x, y - 70, 21, 20, SKIN);
    oval(x - left * 2, y - 83, 19, 10, GREY);
    if (pass == PASS_FILL) {
        draw_ring(x + left * 9, y - 69, 7, 2.3f, col(DARK));
        draw_ring(x - left * 5, y - 69, 7, 2.3f, col(DARK));
    }
    spot(x + left * 10, y - 69, 2.6f, 2.8f, DARK);
    spot(x - left * 4, y - 69, 2.6f, 2.8f, DARK);
    mark(x - left * 11, y - 79, x - left * 2, y - 75, 3.2f, DARK);
    mark(x + left * 15, y - 79, x + left * 7, y - 75, 3.2f, DARK);
    mark(x, y - 58, x + left * 9, y - 59, 3, RED);
    if (step == 2) { // she sees all the street
        bar(x + left * 3, y - 69, x + left * 20, y - 69, 11, GREY);
        oval(x + left * 23, y - 69, 5, 8, DARK);
    }
}

/** @brief The fan. */
static void fan(float x, float y, int step, float since, float time) {
    float big = step ? 1.12f : 1, r = 33 * big, top = y - 62 * big,
          puff = step == 3 && since < .5f ? SDL_sinf(since / .5f * PI) * 7 : 0;
    oval(x, y - 3, 24, 9, step == 2 ? WHITE : GREY);
    bar(x, y - 4, x, y - 44, 8, GREY);
    oval(x, top, r + puff, r + puff, step == 2 ? GREY : step == 3 ? RED : BLUE);
    spot(x, top, r - 5 + puff, r - 5 + puff, WHITE);
    if (pass == PASS_FILL) {
        for (int k = 0; k < 4; k++) {
            transform_push();
            transform_move(x, top);
            transform_rotate((settings.calm ? 1 : time * (9 + 4 * (float)step)) + (float)k * PI / 2);
            draw_ellipse(r * .42f, 3, r * .38f, r * .26f, col(k % 2 ? GREY : step == 2 ? GREY : BLUE));
            transform_pop();
        }
        draw_ring(x, top, r * .6f, 1.8f, col(DARK));
        if (step == 2) {
            for (int k = -2; k <= 2; k++) {
                draw_polygon((Vec2[]){{x + (float)k * 12 - 4, top + r - 3}, {x + (float)k * 12 + 4, top + r - 3},
                                 {x + (float)k * 12, top + r + 12 - 3 * SDL_fabsf((float)k)}},
                    3, color_hex(0xBFE6F5));
            }
        }
    }
    if (step == 3) {
        for (int k = 0; k < 3; k++) {
            mark(x - 6 + (float)k * 6, top, x - 16 + (float)k * 17 + wob(time, 14 + (float)k, 6), top + 25, 3,
                k % 2 ? YELLOW : FRUIT);
        }
    }
    spot(x, top, 6.5f, 6.5f, YELLOW);
}

/** @brief The hydrant. */
static void sprinkler(float x, float y, int step, float since, float aim, float time) {
    Vec2 hose[13];
    int n = curve_cubic(hose, (Vec2){x - 34, y + 8}, (Vec2){x - 12, y + 16}, (Vec2){x - 24, y - 6}, (Vec2){x, y}, 12);
    for (int i = 0; i + 1 < n; i++) {
        bar(hose[i].x, hose[i].y, hose[i + 1].x, hose[i + 1].y, 6, LEAF);
    }
    poly((Vec2[]){{x - 16, y + 2}, {x + 16, y + 2}, {x + 11, y - 34}, {x - 11, y - 34}}, 4,
        step == 2   ? YELLOW
        : step == 3 ? BLUE
                    : RED);
    box(x - 19, y - 42, 38, 11, 5, step == 2 ? YELLOW : step == 3 ? BLUE : RED);
    oval(x - 18, y - 21, 6, 6, GREY);
    oval(x + 18, y - 21, 6, 6, GREY);
    mark(x - 6, y - 28, x - 7, y - 8, 3.4f, WHITE);
    if (step == 2) {
        float c = SDL_cosf(aim), s = SDL_sinf(aim);
        bar(x, y - 47, x + c * 30, y - 47 + s * 18, 9, GREY);
        oval(x + c * 32, y - 47 + s * 19, 7, 7, YELLOW);
    } else {
        float a = settings.calm ? .5f : time * (4 + 2 * (float)step);
        bar(x, y - 42, x, y - 52, 6, GREY);
        bar(x - SDL_cosf(a) * 20, y - 54 - SDL_sinf(a) * 5, x + SDL_cosf(a) * 20, y - 54 + SDL_sinf(a) * 5, 6, GREY);
        oval(x, y - 55, 6, 6, YELLOW);
    }
    (void)since;
}

/** @brief A neighbour on her chair. */
static void neighbour(float x, float y, float left, int dress, float time, bool talks) {
    bar(x - 14, y, x - 13, y - 20, 4, TRUNK);
    bar(x + 14, y, x + 13, y - 20, 4, TRUNK);
    bar(x - left * 15, y - 20, x - left * 17, y - 50, 4, TRUNK);
    box(x - 17, y - 25, 34, 6, 2, FRUIT);
    poly((Vec2[]){{x - 14, y - 52}, {x + 14, y - 52}, {x + 19, y - 20}, {x - 19, y - 20}}, 4, dress);
    bar(x + left * 12, y - 22, x + left * 18, y - 4, 7, SKIN);
    for (int k = 0; k < 4; k++) {
        spot(x - 9 + (float)(k % 2) * 16, y - 44 + (float)(k / 2) * 13, 2.8f, 2.8f, WHITE);
    }
    float wave = talks ? wob(time, 9, 5) : 0;
    bar(x + left * 11, y - 46, x + left * 25, y - 42 - wave, 7, SKIN);
    head(x, y - 66 + wave * .2f, 15, dress == BLUE ? GREY : ROOF_LINE);
    spot(x + 5, y - 58, 3.4f, talks ? 3.4f : 1.4f, RED);
}

/** @brief The cat. */
static void cat_shape(float x, float y, float time, float grow) {
    Vec2 t[13];
    int n = curve_quadratic(t, (Vec2){x - 12 * grow, y - 4 * grow}, (Vec2){x - 38 * grow, y - 6 * grow},
        (Vec2){x - 30 * grow + wob(time, 3, 6), y - 38 * grow}, 12);
    for (int i = 0; i + 1 < n; i++) {
        bar(t[i].x, t[i].y, t[i + 1].x, t[i + 1].y, 7.5f * grow, FRUIT);
    }
    oval(x, y - 16 * grow, 17 * grow, 18 * grow, FRUIT);
    oval(x + 8 * grow, y - 3 * grow, 11 * grow, 5.5f * grow, FRUIT);
    poly((Vec2[]){{x - 5 * grow, y - 44 * grow}, {x - 7 * grow, y - 60 * grow}, {x + 5 * grow, y - 51 * grow}}, 3,
        FRUIT);
    poly((Vec2[]){{x + 17 * grow, y - 44 * grow}, {x + 20 * grow, y - 60 * grow}, {x + 9 * grow, y - 51 * grow}}, 3,
        FRUIT);
    oval(x + 7 * grow, y - 41 * grow, 15.5f * grow, 13.5f * grow, FRUIT);
    spot(x + 2 * grow, y - 42 * grow, 2.7f * grow, 4 * grow, DARK);
    spot(x + 13 * grow, y - 42 * grow, 2.7f * grow, 4 * grow, DARK);
    spot(x + 8 * grow, y - 36 * grow, 2.4f * grow, 1.8f * grow, RED);
    mark(x - 11 * grow, y - 23 * grow, x - 4 * grow, y - 21 * grow, 3 * grow, ROOF);
    mark(x - 12 * grow, y - 15 * grow, x - 5 * grow, y - 14 * grow, 3 * grow, ROOF);
}

/** @brief Any of the guards. */
static void guard(Guard kind, int step, float x, float y, float since, float aim, float time) {
    if (kind == GRANNY) {
        granny(x, y, step, since, aim, time);
    } else if (kind == FAN) {
        fan(x, y, step, since, time);
    } else if (kind == SPRINKLER) {
        sprinkler(x, y, step, since, aim, time);
    } else {
        neighbour(x - 19, y, 1, step == 2 ? RED : BLUE, time, since < 3);
        neighbour(x + 21, y + 4, -1, step == 3 ? YELLOW : LEAF, time + 1, since < 3);
    }
}

/** @brief A place where there is nobody yet, with its sign. */
static void empty_place(float x, float y, bool looked, bool calls, float time) {
    float lift = looked ? 4 : calls ? SDL_fabsf(wob(time, 4, 5)) : 0;
    if (pass == PASS_FILL) {
        for (int k = 0; k < 12; k++) {
            float a = (float)k * PI / 6;
            draw_ellipse(x + SDL_cosf(a) * 40, y + SDL_sinf(a) * 19, 8.5f, 6, outline());
            draw_ellipse(x + SDL_cosf(a) * 40, y + SDL_sinf(a) * 19 - 1, 6.5f, 4.2f,
                col(looked  ? YELLOW
                    : k % 2 ? GREY
                            : WHITE));
        }
        draw_ellipse(x, y, 34, 14, col(GROUND_MARK));
    }
    bar(x, y + 2, x, y - 24 - lift, 5, TRUNK);
    box(x - 19, y - 48 - lift, 38, 27, 5, looked || calls ? YELLOW : WHITE);
    mark(x - 8, y - 34.5f - lift, x + 8, y - 34.5f - lift, 5, RED);
    mark(x, y - 42.5f - lift, x, y - 26.5f - lift, 5, RED);
}

// ---------- all of them

/** @brief All that can stand. */
/** @brief All that can stand. */
typedef enum { A_HOUSE, A_CHURCH, A_TREE, A_POT, A_PLACE, A_NOISE, A_GONE, A_CAT, A_GRANDPA, A_WAITS, A_CHAIR } Kind;

/** @brief Something that stands: who is further down is in front. */
typedef struct {
    float y; ///< where its feet are
    Kind kind; ///< what it is
    int i; ///< which one of them
} Standing;

/** @brief The houses: where, how wide, how high, how deep, and which one. */
static const float HOUSES[][6] = {{-30, 150, 150, 84, 84, 0}, {168, 138, 196, 92, 90, 1}, {900, 142, 110, 84, 84, 2},
    {1090, 146, 220, 92, 90, 3}, {-60, 440, 118, 84, 84, 2}, {1226, 486, 150, 86, 84, 4}, {-40, 766, 190, 96, 84, 1}};
/** @brief The trees: where, how big, and whether they have oranges. */
static const float TREES[][4] = {{452, 214, 1, 0}, {520, 408, 1.5f, 1}, {800, 408, 1.5f, 1}, {196, 742, 1.35f, 0},
    {1180, 752, 1.6f, 0}, {1262, 700, 1.7f, 1}, {1098, 778, 1.2f, 1}, {330, 792, 1.3f, 1}, {940, 786, 1.1f, 0},
    {462, 470, .8f, 0}, {870, 250, .8f, 0}};
/** @brief The pots: where, how big, and the colour of their flowers. */
static const float POTS[][4] = {{418, 222, 1.1f, RED}, {500, 486, 1.2f, RED}, {822, 486, 1.2f, FRUIT},
    {252, 716, 1.2f, RED}, {392, 148, 1, YELLOW}, {1068, 152, 1, RED}};

/** @brief How far somebody who has just been hit moves aside. */
static float shake_of(const Someone *s) {
    return s->hit < .14f ? SDL_sinf(s->hit * 90) * 3.5f * (1 - s->hit / .14f) : 0;
}

/** @brief Draws one of them, in this pass. */
static void one(const Standing *a, float time, int hovered) {
    int i = a->i;
    switch (a->kind) {
        case A_HOUSE:
            house(HOUSES[i][0], HOUSES[i][1], HOUSES[i][2], HOUSES[i][3], HOUSES[i][4], (int)HOUSES[i][5]);
            break;
        case A_CHURCH:
            church(720, 206);
            break;
        case A_TREE:
            tree(TREES[i][0], TREES[i][1], TREES[i][2], (int)TREES[i][3]);
            break;
        case A_POT:
            pot(POTS[i][0], POTS[i][1], POTS[i][2], (int)POTS[i][3]);
            break;
        case A_PLACE: {
            const Place *p = &now.places[i];
            if (!p->here) {
                empty_place(SPOTS[i].x, SPOTS[i].y, hovered == i, now.wave == 0 && i == 1 && hovered < 0, time);
                break;
            }
            float tall = p->born < .28f ? p->born / .28f * (1.5f - .5f * p->born / .28f) *
                                              (1 + .22f * SDL_sinf(p->born / .28f * PI))
                                        : 1;
            transform_push();
            transform_move(SPOTS[i].x, SPOTS[i].y);
            transform_scale(2 - SDL_max(tall, .6f), SDL_max(tall, .05f));
            transform_move(-SPOTS[i].x, -SPOTS[i].y);
            guard(p->kind, p->step, SPOTS[i].x, SPOTS[i].y, p->since, p->aim, time + (float)i);
            transform_pop();
            break;
        }
        case A_CHAIR: { // one of them has taken her chair to the street
            const Place *p = &now.places[i];
            Vec2 at = way_at(p->way, p->far);
            neighbour(at.x + (SPOTS[i].x > at.x ? 40 : -40), at.y + 10, SPOTS[i].x > at.x ? -1 : 1,
                p->step == 3   ? YELLOW
                : p->step == 2 ? RED
                               : LEAF,
                time + 2, p->since < 3);
            break;
        }
        case A_NOISE: {
            const Someone *s = &now.noises[i];
            transform_push();
            transform_move(shake_of(s), 0);
            someone(s, now.bells > 0 ? 0 : time, now.bells > 0);
            transform_pop();
            break;
        }
        case A_GONE: {
            const Gone *g = &art_gone[i];
            float t = g->since, tall = t < .12f   ? 1 - t * 3
                                       : t < .3f  ? .64f + (t - .12f) * 3
                                       : t < .62f ? 1.1f
                                                  : SDL_max(1.1f - (t - .62f) * 4, .02f);
            Someone s = {.kind = g->kind, .which = g->which, .at = {g->at.x, g->at.y}, .hit = 9};
            transform_push();
            transform_move(g->at.x, g->at.y + 8);
            transform_scale(t > .62f ? tall : 2 - tall, tall);
            transform_move(-g->at.x, -g->at.y - 8);
            someone(&s, time, true);
            transform_pop();
            break;
        }
        case A_CAT:
            cat_shape(now.cats[i].at.x, now.cats[i].at.y + 6 - SDL_max(.3f - now.cats[i].since, 0) * 300, time, 1);
            break;
        case A_GRANDPA: {
            transform_push();
            transform_move(660, 430);
            transform_rotate(wob(time, .8f, .012f) + art_jolt * SDL_sinf(art_jolt * 32) * .07f);
            transform_move(-660, -430);
            grandpa(660, 430, settings.calm ? 0 : time);
            transform_pop();
            break;
        }
        case A_WAITS: // the band rehearses in the square all the afternoon
            musician(i, 566 + (float)i * 33, 232 + (float)(i % 2) * 12, settings.calm ? 0 : time * 2.4f + (float)i,
                time * .5f, false);
            break;
    }
}

// ---------- what does not move, which is drawn once

enum { MOST_STILL = 32 };

static Image still[MOST_STILL]; ///< each of them
static Image still_ground; ///< the floor
static Image still_shadows; ///< the shadows of all of them
static Rect still_area[MOST_STILL]; ///< where each one goes
static Rect still_view; ///< the view_area that they were drawn for
static float still_detail; ///< the pixels_per_unit that they were drawn with

/** @brief Is it always the same? */
static bool is_still(Kind kind) {
    return kind == A_HOUSE || kind == A_CHURCH || kind == A_TREE || kind == A_POT;
}

/** @brief Where it is kept. */
static int still_place(const Standing *a) {
    return a->kind == A_CHURCH ? 0 : a->kind == A_HOUSE ? 1 + a->i : a->kind == A_TREE ? 9 + a->i : 22 + a->i;
}

/** @brief Where all of it fits. */
static Rect around(const Standing *a) {
    int i = a->i;
    if (a->kind == A_HOUSE) {
        return (Rect){HOUSES[i][0] - 14, HOUSES[i][1] - 176, HOUSES[i][2] + 66, 184};
    }
    if (a->kind == A_TREE) {
        float s = TREES[i][2];
        return (Rect){
            SDL_floorf(TREES[i][0] - 52 * s), SDL_floorf(TREES[i][1] - 98 * s), SDL_ceilf(104 * s), SDL_ceilf(108 * s)};
    }
    if (a->kind == A_POT) {
        return (Rect){SDL_floorf(POTS[i][0] - 26), SDL_floorf(POTS[i][1] - 50), 52, 58};
    }
    return (Rect){576, -6, 246, 222};
}

static void draw_ground(void);

/** @brief The shadows, of those who move or of those who do not. */
static void draw_band(const Standing *all, int n, bool moves, float time, int hovered) {
    pass = PASS_SHADOW;
    for (int i = 0; i < n; i++) {
        if (is_still(all[i].kind) != moves) {
            base_y = all[i].kind == A_GRANDPA ? 470 : all[i].y;
            one(&all[i], time, hovered);
        }
    }
}

static int still_done; ///< how many things are already kept

/** @brief One of those that do not move, on a layer of its own. */
static void keep_one(const Standing *a) {
    int k = still_place(a);
    still_area[k] = around(a);
    image_free(&still[k]);
    layer_begin(still_area[k].w, still_area[k].h);
    transform_move(-still_area[k].x, -still_area[k].y);
    pass = PASS_LINE;
    one(a, 0, -1);
    pass = PASS_FILL;
    one(a, 0, -1);
    still[k] = layer_keep(layer_end());
}

/** @brief Keeps the next things that do not move, as many as it is told. From the start, if the window has changed. True if all of them are. */
static bool keep_still(const Standing *all, int n, int most) {
    Rect v = view_area;
    if (still_detail != pixels_per_unit || SDL_memcmp(&v, &still_view, sizeof v) != 0) {
        still_detail = pixels_per_unit;
        still_view = v;
        still_done = 0;
    }
    for (; still_done < n + 2 && most > 0; still_done++) {
        if (still_done < 2) {
            Image *what = still_done ? &still_shadows : &still_ground;
            image_free(what);
            layer_begin(v.w, v.h);
            transform_move(-v.x, -v.y);
            if (still_done) {
                draw_band(all, n, false, 0, -1);
            } else {
                draw_ground();
            }
            *what = layer_keep(layer_end());
            most--;
        } else if (is_still(all[still_done - 2].kind)) {
            keep_one(&all[still_done - 2]);
            most--;
        }
    }
    return still_done >= n + 2;
}

/** Writes down one of those who stand. */
#define STANDS(Y, KIND, I)                                                                                             \
    all[n++] = (Standing) {                                                                                            \
        (Y), (KIND), (I)                                                                                               \
    }

/** @brief Writes down all those who stand, from the back to the front, and gives how many. */
static int everybody(Standing *all) {
    int n = 0;
    for (int i = 0; i < (int)SDL_arraysize(HOUSES); i++) {
        STANDS(HOUSES[i][1], A_HOUSE, i);
    }
    STANDS(206, A_CHURCH, 0);
    for (int i = 0; i < (int)SDL_arraysize(TREES); i++) {
        STANDS(TREES[i][1], A_TREE, i);
    }
    for (int i = 0; i < (int)SDL_arraysize(POTS); i++) {
        STANDS(POTS[i][1], A_POT, i);
    }
    STANDS(440, A_GRANDPA, 0);
    for (int i = 0; i < PLACES; i++) {
        STANDS(SPOTS[i].y, A_PLACE, i);
        if (now.places[i].here && now.places[i].kind == CHAIRS) {
            STANDS(way_at(now.places[i].way, now.places[i].far).y + 10, A_CHAIR, i);
        }
    }
    for (int i = 0; i < MUSICIANS && now.wave < WAVES; i++) {
        STANDS(232 + (float)(i % 2) * 12, A_WAITS, i);
    }
    for (int i = 0; i < MOST; i++) {
        if (now.noises[i].here) {
            STANDS(now.noises[i].at.y + (now.noises[i].kind == MOSQUITO ? 46 : 8), A_NOISE, i);
        }
    }
    for (int i = 0; i < MOST_GONE; i++) {
        if (art_gone[i].here) {
            STANDS(art_gone[i].at.y + 8, A_GONE, i);
        }
    }
    for (int i = 0; i < MOST_CATS; i++) {
        if (now.cats[i].here) {
            STANDS(now.cats[i].at.y + 6, A_CAT, i);
        }
    }
    for (int i = 1; i < n; i++) {
        Standing it = all[i];
        int k = i;
        for (; k > 0 && all[k - 1].y > it.y; k--) {
            all[k] = all[k - 1];
        }
        all[k] = it;
    }
    return n;
}

/** @brief Gets ready some of what does not move, while something else is seen. */
bool art_ready(void) {
    static Standing all[MOST + MOST_GONE + 64];
    int n = 0, count = everybody(all);
    for (int i = 0; i < count; i++) { // always in the same order, whoever is there
        if (is_still(all[i].kind)) {
            all[n++] = all[i];
        }
    }
    return keep_still(all, n, 4);
}

void art_people(float time, int hovered) {
    static Standing all[MOST + MOST_GONE + 64];
    int n = everybody(all);
    while (!art_ready()) { // the window has just changed
    }
    Rect v = view_area; // all the shadows in one go, so that they do not get darker where two meet
    layer_begin(v.w, v.h);
    image_draw(still_shadows, (Rect){0, 0, v.w, v.h});
    transform_move(-v.x, -v.y);
    draw_band(all, n, true, time, hovered);
    Image fallen = layer_end();
    image_draw_as(fallen, v, (ImageStyle){.tint = color_hex(0x5B2E5E), .opacity = .34f});
    for (int i = 0; i < n; i++) {
        if (is_still(all[i].kind)) {
            image_draw(still[still_place(&all[i])], still_area[still_place(&all[i])]);
            if (all[i].kind == A_CHURCH && now.bells > 0) {
                art_bell(749, 92, .52f, wob(time, 14, .7f));
            }
            continue;
        }
        pass = PASS_LINE;
        one(&all[i], time, hovered);
        pass = PASS_FILL;
        one(&all[i], time, hovered);
    }
}

/** @brief What somebody shouts. */
static void bubble(float x, float y, const char *says, Color back, Color letters) {
    float w = text_width(FONT_BOLD, 21, 0, says) + 26;
    x = SDL_clamp(x, view_area.x + w / 2 + 8, view_area.x + view_area.w - w / 2 - 8);
    draw_rect(x - w / 2 - 3, y - 20, w + 6, 40, 13, outline());
    draw_round_polygon((Vec2[]){{x - 2, y + 15}, {x + 14, y + 15}, {x + 6, y + 27}}, 3, 6, outline());
    draw_rect(x - w / 2, y - 17, w, 34, 10, back);
    draw_polygon((Vec2[]){{x - 2, y + 14}, {x + 14, y + 14}, {x + 6, y + 26}}, 3, back);
    text_draw(FONT_BOLD, 21, 0, x, y + 1, ALIGN_CENTER, letters, says);
}

/** @brief A heart. */
static void heart(float x, float y, float s, Color c) {
    draw_circle(x - s * .45f, y, s * .6f, c);
    draw_circle(x + s * .45f, y, s * .6f, c);
    draw_polygon((Vec2[]){{x - s, y + s * .15f}, {x + s, y + s * .15f}, {x, y + s * 1.25f}}, 3, c);
}

/** In gift(): its colour or, the first time, that of its outline. */
#define TINT(c) (k ? color_fade(c, fade) : line)

/** @brief What is left of somebody: what they have been given to keep quiet, which goes up. */
static void gift(const Gone *g) {
    float t = g->since, y = g->at.y - 62 - t * 34, x = g->at.x, grow = SDL_min(t / .12f, 1),
          fade = SDL_clamp((.95f - t) * 4, 0, 1);
    if (fade <= 0) {
        return;
    }
    pass = PASS_FILL;
    for (int k = 0; k < 2; k++) {
        float m = k ? 0 : 3;
        Color line = color_fade(outline(), fade);
        if (g->bought || g->kind == MELONS) { // a slice
            draw_circle(x, y, 15 * grow + m, TINT(col(LEAF_DARK)));
            draw_circle(x, y - 1, 11.5f * grow, TINT(col(RED)));
            for (int i = 0; i < 4 && k; i++) {
                draw_circle(x - 5 + (float)(i % 2) * 10, y - 5 + (float)(i / 2) * 8, 1.8f, line);
            }
        } else if (g->kind == KID || g->kind == POT) { // an ice lolly
            draw_line(x, y + 8, x, y + 20 * grow, 4 + m * 2, TINT(col(FRUIT)));
            draw_rect(
                x - 8 - m, y - 17 - m, 16 + m * 2, 27 + m * 2, 8, TINT(g->which % 2 ? col(RED) : col(LEAF_LIGHT)));
        } else if (g->kind == MUSICIAN) { // a cork
            draw_rect(x - 8 - m, y - 9 - m, 16 + m * 2, 20 + m * 2, 3, TINT(color_hex(0xC99A62)));
            draw_rect(x - 10 - m, y - 13 - m, 20 + m * 2, 8 + m * 2, 3, TINT(color_hex(0xDDB27A)));
        } else if (g->kind == MOSQUITO) {
            for (int i = 0; i < 6; i++) {
                float a = (float)i * PI / 3;
                draw_line(x + SDL_cosf(a) * 7, y + 30 + SDL_sinf(a) * 7, x + SDL_cosf(a) * 17 * grow,
                    y + 30 + SDL_sinf(a) * 17 * grow, 4 + m * 2, TINT(col(YELLOW)));
            }
        } else { // a finger on the lips
            draw_circle(x, y, 15 * grow + m, TINT(col(YELLOW)));
            if (k) {
                draw_line(x, y - 6, x, y + 9, 5, color_fade(col(SKIN), fade));
                draw_line(x - 6, y - 5, x - 5, y - 4, 3, line);
                draw_line(x + 6, y - 5, x + 5, y - 4, 3, line);
            }
        }
    }
}

void art_over(float time) {
    pass = PASS_FILL;
    for (int i = 0; i < MOST_SLIPPERS; i++) {
        const Slipper *s = &now.slippers[i];
        if (!s->here) {
            continue;
        }
        pass = PASS_LINE;
        slipper_shape(s->at.x, s->at.y, s->turned, 1.15f);
        pass = PASS_FILL;
        slipper_shape(s->at.x, s->at.y, s->turned, 1.15f);
    }
    for (int i = 0; i < PLACES; i++) { // the water of the hose
        const Place *p = &now.places[i];
        if (p->here && p->kind == SPRINKLER && p->step == 2 && p->since < .4f) {
            Vec2 a = {SPOTS[i].x + SDL_cosf(p->aim) * 32, SPOTS[i].y - 47 + SDL_sinf(p->aim) * 19},
                 b = {SPOTS[i].x + SDL_cosf(p->aim) * 130, SPOTS[i].y - 16 + SDL_sinf(p->aim) * 130}, c[11];
            int n = curve_quadratic(c, a, (Vec2){(a.x + b.x) / 2, SDL_min(a.y, b.y) - 22}, b, 10);
            draw_stroke(c, n, 9, color_hex(0x4FA9DC));
            draw_stroke(c, n, 4, color_hex(0xD5F1FF));
        }
    }
    for (int i = 0; i < MOST; i++) {
        const Someone *s = &now.noises[i];
        if (!s->here) {
            continue;
        }
        bool big = s->kind == MELONS;
        float top = s->at.y - (big                      ? 104
                                  : s->kind == MUSICIAN ? 92
                                  : s->kind == SCOOTER  ? 78
                                  : s->kind == GRINDER  ? 76
                                  : s->kind == MOSQUITO ? 44
                                  : s->potted           ? 62
                                                        : 50);
        if (s->held > 0 && now.bells <= 0) {
            float up = settings.calm ? 0 : SDL_fmodf(time + (float)i * .3f, 1);
            if (s->chatted > 8) {
                for (int k = 0; k < 3; k++) {
                    draw_circle(s->at.x - 9 + (float)k * 9, top + 6, 4.4f, outline());
                    draw_circle(s->at.x - 9 + (float)k * 9, top + 6, 2.8f, col(WHITE));
                }
            } else {
                heart(s->at.x, top + 4 - up * 15, 7.5f, color_fade(col(RED), 1 - up * up));
            }
        } else if (now.bells <= 0 && s->kind != MOSQUITO) { // how loud: as much as is left of them
            float much = s->health / s->full, r = (big ? 30.f : s->kind == MUSICIAN ? 25.f : 15.f) * (.5f + .5f * much);
            if (s->kind != KID || s->which % 2) {
                pass = PASS_FILL;
                noise(s->at.x + (big                      ? 48
                                    : s->kind == MUSICIAN ? 30
                                                          : 13),
                    top + (big ? 28 : 16), r, settings.calm ? 0 : time + (float)i);
            }
        }
        if (s->health < s->full - .5f) {
            float w = big ? 70 : s->kind == MUSICIAN ? 46 : 32;
            draw_rect(s->at.x - w / 2 - 2.5f, top - 8, w + 5, 10, 5, outline());
            draw_rect(s->at.x - w / 2, top - 5.5f, SDL_max(w * s->health / s->full, 4), 5, 2.5f,
                s->cold > 0 ? col(FRUIT) : col(YELLOW));
        }
        if (big && SDL_fmodf(s->born, 5) < 2.4f && s->at.x > 20 && s->at.x < 1260) {
            bubble(s->at.x + 20, top - 32, text_get("melons"), col(RED), col(WHITE));
        }
    }
    for (int i = 0; i < MOST_GONE; i++) {
        if (art_gone[i].here) {
            gift(&art_gone[i]);
        }
    }
    zs(now.sleep > 0 ? 610 : -999, 318, settings.calm ? .5f : time);
}

void art_ground(void) {
    if (still_ground.texture && still_detail == pixels_per_unit &&
        !SDL_memcmp(&view_area, &still_view, sizeof view_area)) {
        image_draw(still_ground, view_area);
    } else {
        draw_ground(); // only in the first picture: after it, it is kept
    }
}

/** @brief The floor. */
static void draw_ground(void) {
    Rect v = view_area;
    draw_rect(v.x, v.y, v.w, v.h, 0, col(GROUND));
    for (int i = 0; i < 80; i++) {
        draw_ellipse(v.x + always(i) * v.w, 150 + always(i + 99) * 620, 5 + 16 * always(i + 5), 3 + 4 * always(i + 6),
            col(GROUND_MARK));
    }
    for (int k = 0; k < 2; k++) {
        for (int w = 0; w < 2; w++) {
            for (float d = 0; d < way_length(w); d += 22) {
                Vec2 a = way_at(w, d), b = way_at(w, d + 22);
                float wide = 1 + .06f * SDL_sinf(d * .07f + (float)w);
                draw_line(a.x, a.y, b.x, b.y, (k ? 88 : 97) * wide, col(k ? PATH : PATH_EDGE));
            }
        }
    }
    for (int w = 0; w < 2; w++) {
        for (float d = 10; d < way_length(w) - 20; d += 21) {
            Vec2 a = way_at(w, d), b = way_at(w, d + 4);
            float x = b.x - a.x, y = b.y - a.y, l = SDL_sqrtf(x * x + y * y) + .01f;
            int i = (int)d + w * 1000;
            for (int k = -1; k <= 1; k++) {
                float o = (float)k * 25 + (always(i * 3 + k) - .5f) * 10;
                draw_ellipse(a.x - y / l * o, a.y + x / l * o, 7 + 4 * always(i + k * 9), 4.5f, col(PATH_MARK));
            }
            for (int s = -1; s <= 1; s += 2) {
                if (always(i * 7 + s) > .5f && d < way_length(w) - 120) {
                    float gx = a.x - y / l * (float)s * 47, gy = a.y + x / l * (float)s * 47;
                    for (int k = -1; k <= 1; k++) {
                        draw_line(gx + (float)k * 3, gy, gx + (float)k * 6, gy - 9, 3, col(LEAF));
                    }
                }
            }
        }
    }
    draw_ellipse(660, 420, 198, 106, outline());
    draw_ellipse(660, 419, 193, 101, col(PATH_EDGE));
    draw_ellipse(660, 417, 185, 94, col(WHITE));
    for (int j = -4; j <= 4; j++) {
        for (int i = -7; i <= 7; i++) {
            float x = 660 + (float)i * 26, y = 417 + (float)j * 22,
                  e = (x - 660) * (x - 660) / (172.f * 172) + (y - 417) * (y - 417) / (84.f * 84);
            if (e < 1) {
                draw_polygon((Vec2[]){{x, y - 10}, {x + 12, y}, {x, y + 10}, {x - 12, y}}, 4,
                    color_mix(col((i + j) & 1 ? BLUE : YELLOW), col(WHITE), .25f));
                draw_ellipse(x, y, 4, 3, col(WHITE));
            }
        }
    }
    draw_ellipse(660, 300, 216, 52, color_hex(0xB9CF7A)); // some grass under the trees
}

// ---------- small ones, for the signs

/** @brief Something small, with an outline that is not. */
static void small(float x, float y, float grow, void (*what)(const void *, float), const void *who, float time) {
    float before = outline_thick;
    transform_push();
    transform_move(x, y);
    transform_scale(grow, grow);
    outline_thick = SDL_min(2.6f / grow, 6);
    pass = PASS_LINE;
    what(who, time);
    pass = PASS_FILL;
    what(who, time);
    outline_thick = before;
    transform_pop();
}

/** @brief Which guard, for small(). */
typedef struct {
    Guard kind; ///< who
    int step; ///< how good
} OfGuard;

/** @brief A guard, for small(). */
static void draw_small_guard(const void *who, float time) {
    const OfGuard *g = who;
    guard(g->kind, g->step, 0, 0, 2, 0, time);
}

/** @brief One who makes noise, for small(). */
static void draw_small_noise(const void *who, float time) {
    someone(who, time, false);
}

/** @brief The cat, for small(). */
static void draw_small_cat(const void *who, float time) {
    (void)who;
    cat_shape(0, 0, time, 1);
}

void art_guard_icon(Guard kind, int step, float x, float y, float grow, float time) {
    small(x, y, grow, draw_small_guard, &(OfGuard){kind, step}, time);
}

void art_noise_icon(Noise kind, float x, float y, float grow, float time) {
    small(x, y, grow, draw_small_noise,
        &(Someone){.kind = kind, .which = kind == MUSICIAN ? 2 : 1, .potted = kind == POT, .hit = 9}, time);
}

void art_cat_icon(float x, float y, float grow, float time) {
    small(x, y, grow, draw_small_cat, NULL, time);
}

void art_bell(float x, float y, float grow, float swing) {
    for (int k = 0; k < 2; k++) {
        float m = k ? 0 : 3.2f;
        transform_push();
        transform_move(x, y);
        transform_rotate(swing);
        transform_scale(grow, grow);
        m /= grow;
        Color c = k ? col(YELLOW) : outline();
        draw_circle(0, 27, 6.5f + m, k ? col(FRUIT) : c);
        draw_ellipse(0, 0, 17 + m, 20 + m, c);
        draw_round_polygon((Vec2[]){{-16, 0}, {16, 0}, {23, 21}, {-23, 21}}, 4, m * 2 + .1f, c);
        if (k) {
            draw_line(-8, -6, -11, 13, 4, color_mix(col(YELLOW), col(WHITE), .7f));
            draw_line(-22, 20, 22, 20, 4, col(FRUIT));
        }
        transform_pop();
    }
}

void art_coin(float x, float y, float radius) {
    draw_circle(x, y, radius + 2.6f, outline());
    draw_circle(x, y, radius, col(YELLOW));
    draw_ring(x, y, radius * .66f, radius * .16f, col(FRUIT));
    draw_circle(x - radius * .35f, y - radius * .4f, radius * .2f, col(WHITE));
}

// ---------- the murals

/** @brief What goes around a mural: a flower in each tile. */
static void border(void) { // around: a flower in each tile
    for (int i = 0; i < 16; i++) {
        for (int k = 0; k < 9; k++) {
            if (i > 0 && i < 15 && k > 0 && k < 8) {
                continue;
            }
            float x = (float)i * 80 + 40, y = (float)k * 80 + 40;
            draw_rect(x - 40, y - 40, 80, 80, 0, col(WHITE));
            for (int q = 0; q < 4; q++) {
                transform_push();
                transform_move(x, y);
                transform_rotate((float)q * PI / 2);
                draw_polygon((Vec2[]){{-40, -40}, {-12, -40}, {-40, -12}}, 3, col(ROOF_LINE));
                draw_ellipse(0, -17, 8, 14, col(ROOF));
                draw_ellipse(0, -18, 3.5f, 8, col(WHITE));
                transform_rotate(PI / 4);
                draw_ellipse(0, -17, 4, 11, col(LEAF));
                transform_pop();
            }
            draw_circle(x, y, 8, col(YELLOW));
        }
    }
    draw_rect(80, 80, 1120, 5, 0, col(DARK));
    draw_rect(80, 635, 1120, 5, 0, col(DARK));
    draw_rect(80, 80, 5, 560, 0, col(DARK));
    draw_rect(1195, 80, 5, 560, 0, col(DARK));
}

/** @brief Something big, with an outline that is not bigger. */
static void big(float x, float y, float grow, void (*what)(float), float time) {
    transform_push();
    transform_move(x, y);
    transform_scale(grow, grow);
    outline_thick = 3.4f / grow;
    pass = PASS_LINE;
    what(time);
    pass = PASS_FILL;
    what(time);
    transform_pop();
}

/** @brief Him in his hammock, between two trees. */
static void lies(float time) {
    tree(-132, -12, 1.45f, 0);
    tree(140, -12, 1.45f, 0);
    grandpa(0, 0, settings.calm ? 0 : time);
}

/** @brief Has he been woken up? */
static bool angry;

/** @brief Him on his feet, happy or angry. */
static void stands(float time) {
    float arm = angry ? wob(time, 14, 3) : wob(time, 2, 2);
    bar(-10, -40, -11, -3, 16, GREY);
    bar(12, -40, 13, -3, 16, GREY);
    oval(-15, 0, 13, 6, FRUIT);
    oval(18, 0, 13, 6, FRUIT);
    poly((Vec2[]){{-20, -98}, {20, -98}, {29, -42}, {-29, -42}}, 4, WHITE);
    for (int k = -2; k <= 2; k++) {
        mark((float)k * 9, -97, (float)k * 12, -43, 3, BLUE);
    }
    if (angry) {
        bar(-20, -92, -38, -66, 12, SKIN);
        bar(-38, -66, -22, -54, 12, SKIN);
        bar(20, -92, 46, -118 + arm, 12, SKIN);
        slipper_shape(54, -134 + arm, -1, 1.9f);
    } else {
        bar(-20, -92, -48, -128 + arm, 12, SKIN);
        bar(20, -92, 48, -128 + arm, 12, SKIN);
    }
    oval(-25, -122, 6, 8, SKIN);
    oval(25, -122, 6, 8, SKIN);
    oval(0, -122, 25, 24, SKIN);
    oval(0, -110, 19, 7, WHITE);
    spot(0, -117, 7, 6, SKIN);
    spot(0, angry ? -100.f : -101.f, 8, angry ? 5.f : 6.f, DARK);
    if (angry) {
        mark(-15, -139, -4, -131, 4.4f, DARK);
        mark(15, -139, 4, -131, 4.4f, DARK);
        spot(-9, -125, 3.4f, 3.8f, DARK);
        spot(9, -125, 3.4f, 3.8f, DARK);
    } else {
        mark(-14, -125, -6, -125, 3, DARK);
        mark(6, -125, 14, -125, 3, DARK);
    }
}

/** @brief The village, far away. */
static void village(float time) {
    for (int i = 0; i < 5; i++) {
        house(-470 + (float)i * 236, (float)(i % 2) * 8, 150, 74, 70, i);
    }
    church(40, 14);
    (void)time;
}

void art_mural(Stage stage, int stars, float since, float time) {
    colors = TILES;
    outline_color = 0x1B3675;
    draw_rect(0, 0, 1280, 720, 0, col(GROUND));
    float turn = settings.calm ? 0 : time * .05f;
    Vec2 sun = {1000, 210};
    for (int i = 0; i < 20; i++) {
        float a = turn + (float)i * PI / 10;
        draw_polygon((Vec2[]){{sun.x + SDL_cosf(a - .055f) * 84, sun.y + SDL_sinf(a - .055f) * 84},
                         {sun.x + SDL_cosf(a + .055f) * 84, sun.y + SDL_sinf(a + .055f) * 84},
                         {sun.x + SDL_cosf(a) * (i % 2 ? 150 : 122), sun.y + SDL_sinf(a) * (i % 2 ? 150 : 122)}},
            3, col(YELLOW));
    }
    draw_circle(sun.x, sun.y, 76, col(DARK));
    draw_circle(sun.x, sun.y, 71, col(YELLOW));
    draw_line(sun.x - 32, sun.y - 6, sun.x - 14, sun.y - 6, 5, col(DARK)); // it is asleep too
    draw_line(sun.x + 14, sun.y - 6, sun.x + 32, sun.y - 6, 5, col(DARK));
    draw_ellipse(sun.x, sun.y + 24, 9, 7, col(DARK));
    for (int i = 0; i < 4; i++) { // hills
        draw_ellipse(120 + (float)i * 350, 520, 290, 108 + 24 * (float)(i % 2), col(DARK));
        draw_ellipse(120 + (float)i * 350, 524, 290, 108 + 24 * (float)(i % 2), color_mix(col(PATH), col(WHITE), .35f));
    }
    big(640, 486, .92f, village, time);
    draw_rect(0, 492, 1280, 228, 0, color_mix(col(PATH), col(WHITE), .15f));
    for (int i = 0; i < 60; i++) {
        draw_ellipse(90 + always(i) * 1100, 505 + always(i + 40) * 130, 9 + 8 * always(i + 8), 4, col(PATH_MARK));
    }
    angry = stage == ON_WOKEN;
    if (stage == ON_TITLE || stage == ON_COOL) {
        big(860, 590, 1.75f, lies, time);
    } else {
        big(880, 622, 1.95f, stands, time);
    }
    if (stage == ON_COOL) {
        transform_push();
        transform_move(96, 78);
        draw_rect(560, 196, 250, 92, 12, col(DARK));
        draw_rect(565, 201, 240, 82, 9, col(WHITE));
        draw_rect(585, 254, 200, 14, 7, col(DARK));
        for (int k = 0; k < 7; k++) {
            float go = settings.calm ? .5f : SDL_fmodf(time * .8f + (float)k * .143f, 1);
            draw_line(600 + (float)k * 28, 292 + go * 50, 596 + (float)k * 28, 306 + go * 50, 5, col(LEAF));
        }
        transform_pop();
    }
    border();
    for (int i = 0; i < 3 && stage != ON_TITLE && stage != ON_WOKEN; i++) { // the stars, in yellow
        float t = SDL_clamp((since - 1.3f - .35f * (float)i) / .25f, 0, 1),
              r = 31 * (i < stars ? t * (1.9f - .9f * t) : 1), x = 168 + (float)i * 80, y = 330;
        Vec2 p[2] = {{x, y}, {x, y}};
        for (int k = 0; k < 5; k++) {
            float a = -PI / 2 + (float)k * PI * 2 / 5, b = a + PI / 5, c = a - PI / 5;
            p[0] = (Vec2){x + SDL_cosf(a) * r, y + SDL_sinf(a) * r};
            Color paint = i < stars && t > 0 ? col(YELLOW) : col(PATH);
            draw_round_polygon((Vec2[]){{x, y}, {x + SDL_cosf(c) * r * .5f, y + SDL_sinf(c) * r * .5f}, p[0],
                                   {x + SDL_cosf(b) * r * .5f, y + SDL_sinf(b) * r * .5f}},
                4, 6, col(DARK));
            (void)paint;
        }
        for (int k = 0; k < 5; k++) {
            float a = -PI / 2 + (float)k * PI * 2 / 5, b = a + PI / 5, c = a - PI / 5;
            draw_polygon(
                (Vec2[]){{x, y}, {x + SDL_cosf(c) * r * .5f, y + SDL_sinf(c) * r * .5f},
                    {x + SDL_cosf(a) * r, y + SDL_sinf(a) * r}, {x + SDL_cosf(b) * r * .5f, y + SDL_sinf(b) * r * .5f}},
                4, i < stars && t > 0 ? col(YELLOW) : col(PATH));
        }
    }
    const char *big_text = text_get(stage == ON_TITLE   ? "title"
                                    : stage == ON_WOKEN ? "woken"
                                    : stage == ON_FIVE  ? "five"
                                                        : "cooled");
    float size = stage == ON_TITLE ? 158 : 78;
    while (text_width(FONT_BOLD, size, 0, big_text) > (stage == ON_TITLE ? 700 : 560)) {
        size -= 2;
    }
    text_draw(FONT_BOLD, size, 0, 126 + size * .035f, (stage == ON_TITLE ? 190 : 170) + size * .045f, ALIGN_LEFT,
        col(YELLOW), big_text);
    text_draw(FONT_BOLD, size, 0, 126, stage == ON_TITLE ? 190 : 170, ALIGN_LEFT, col(DARK), big_text);
    outline_thick = OUTLINE;
    outline_color = 0x2B1A22;
    colors = CARTOON;
}
