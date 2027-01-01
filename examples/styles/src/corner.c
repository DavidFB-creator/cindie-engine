/**
 * @file corner.c
 * @brief Each thing is a function that is called several times: for its shadow, for its outline and for its colour. So a style only says how.
 */
#include "corner.h"
#include "draw/lights.h"

/** Where the street begins. */
#define FLOOR 560.f
/** The most corners that a shape can have here. */
#define MOST_CORNERS 24

static const Look *look; ///< the style that is being drawn

static enum { SHADOW, LINE, FILL } pass; ///< which of the three times this is

static float base; ///< where what is being drawn touches the floor: its shadow begins there
static int away; ///< how many planes it is from the front
static bool edge; ///< the pale edge of a sheet is being drawn

/** @brief The colour of something, with the air that there is in front of it. */
static Color col(int role) {
    Color own = color_mix(color_hex(look->color[role]), color_hex(look->color[DARK]), look->solid);
    return color_mix(own, color_hex(look->color[SKY]), SDL_clamp(look->haze * (float)away, 0, .92f));
}

/** @brief The colour of the outline of something. */
static Color outline(int role) {
    Color own =
        look->way == HOLLOW ? color_hex(look->color[role]) : color_hex(edge ? look->color[LIGHT] : look->line_color);
    return color_mix(own, color_hex(look->color[SKY]), SDL_clamp(look->haze * (float)away, 0, .92f));
}

/** @brief The colour inside of something: in HOLLOW there is nothing. */
static Color inside(int role) {
    return look->way == HOLLOW ? color_hex(look->color[SKY]) : col(role);
}

/** @brief A number from 0 to 1 that looks like chance, always the same for the same one. */
static float always(int i) {
    float v = SDL_sinf((float)i * 127.1f) * 43758.5f;
    return v - SDL_floorf(v);
}

/** @brief Where the shadow of a point falls. */
static Vec2 cast(float x, float y) {
    float high = base - y;
    return (Vec2){x + high * look->falls.x, base + high * look->falls.y};
}

/** @brief A shape without dents. */
static void shape(const Vec2 *p, int n, int role) {
    if (pass == SHADOW) {
        Vec2 q[MOST_CORNERS];
        for (int i = 0; i < n; i++) {
            q[i] = cast(p[i].x, p[i].y);
        }
        draw_round_polygon(q, n, 2, COLOR_WHITE);
    } else if (pass == LINE) {
        draw_round_polygon(p, n, look->line * 2, outline(role));
    } else {
        if (look->way == HOLLOW) { // its line goes with it, so that it is also seen over the thing that is behind
            draw_round_polygon(p, n, look->line * 2, outline(role));
        }
        draw_polygon(p, n, inside(role));
    }
}

/** @brief A rectangle. */
static void box(float x, float y, float w, float h, float r, int role) {
    float line = look->line;
    if (pass == SHADOW) {
        shape((Vec2[]){{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}, 4, role);
    } else if (pass == LINE) {
        draw_rect(x - line, y - line, w + 2 * line, h + 2 * line, r + line, outline(role));
    } else {
        draw_rect(x, y, w, h, r, inside(role));
    }
}

/** @brief An ellipse. */
static void oval(float x, float y, float rx, float ry, int role) {
    if (pass == SHADOW) {
        Vec2 at = cast(x, y);
        draw_ellipse(at.x, at.y, rx, SDL_max(ry * SDL_fabsf(look->falls.y) * 1.2f, 3), COLOR_WHITE);
    } else if (pass == LINE) {
        draw_ellipse(x, y, rx + look->line, ry + look->line, outline(role));
    } else {
        if (look->way == HOLLOW) {
            draw_ellipse(x, y, rx + look->line, ry + look->line, outline(role));
        }
        draw_ellipse(x, y, rx, ry, inside(role));
    }
}

/** @brief A thick line, with round ends. */
static void bar(float x0, float y0, float x1, float y1, float thick, int role) {
    if (pass == SHADOW) {
        Vec2 a = cast(x0, y0), b = cast(x1, y1);
        draw_line(a.x, a.y, b.x, b.y, thick * .8f, COLOR_WHITE);
    } else {
        draw_line(
            x0, y0, x1, y1, thick + (pass == LINE ? 2 * look->line : 0), pass == LINE ? outline(role) : inside(role));
    }
}

/** @brief Are the things that are seen inside of others drawn now? */
static bool details(void) {
    return pass == FILL;
}

/** @brief A line inside of something: it has neither outline nor shadow. */
static void mark(float x0, float y0, float x1, float y1, float thick, int role) {
    if (details() && !look->bare) {
        draw_line(x0, y0, x1, y1, look->way == HOLLOW ? SDL_min(thick, 2) : thick, col(role));
    }
}

/** @brief The same with a rectangle. */
static void patch(float x, float y, float w, float h, float r, int role) {
    if (!details()) {
        return;
    }
    bool lit = look->solid >= 1 && role == LIGHT; // of a silhouette, only its light is seen
    draw_rect(x, y, w, h, r, lit ? color_hex(look->color[SUN]) : col(role));
    if (look->way == HOLLOW) {
        draw_rect(x + 2, y + 2, w - 4, h - 4, SDL_max(r - 2, 0), inside(role));
    }
}

/** @brief The same with an ellipse. */
static void spot(float x, float y, float rx, float ry, int role) {
    if (details()) {
        draw_ellipse(x, y, rx, ry, col(role));
    }
}

/** @brief Hills, which are columns under a wave. */
static void hills(float high, float wide, float up, int role) {
    for (float x = -80; x < 1360; x += 16) {
        float a = high - up * (SDL_sinf(x / wide) + .5f * SDL_sinf(x / wide * 2.3f + up)),
              b = high - up * (SDL_sinf((x + 16) / wide) + .5f * SDL_sinf((x + 16) / wide * 2.3f + up));
        draw_polygon((Vec2[]){{x, a}, {x + 16.5f, b}, {x + 16.5f, FLOOR}, {x, FLOOR}}, 4, inside(role));
        if (look->line > 0) {
            draw_line(x, a, x + 16, b, look->line, outline(role));
        }
    }
}

/** @brief What is behind: the sun, the clouds and the hills. */
static void sky(float time) {
    Rect v = view_area;
    draw_rect(v.x - 80, v.y - 80, v.w + 160, v.h + 160, 0, color_hex(look->color[SKY]));
    draw_circle(1040, 150, 58, color_hex(look->color[SUN]));
    if (look->way == HOLLOW) {
        draw_circle(1040, 150, 55, color_hex(look->color[SKY]));
    }
    pass = FILL;
    for (int i = 0; i < 3; i++) {
        float x = SDL_fmodf(140 + (float)i * 470 + time * 5, 1560) - 140, y = 96 + 46 * always(i + 3);
        static const float PUFF[][3] = {{-46, 6, 30}, {-8, -10, 40}, {36, 2, 32}};
        for (int k = 0; k < 3 && look->way != HOLLOW && !look->bare; k++) {
            draw_ellipse(
                x + PUFF[k][0], y + PUFF[k][1], PUFF[k][2] * 1.3f, PUFF[k][2] * .7f, color_hex(look->color[CLOUD]));
        }
    }
    away = 4;
    hills(390, 210, 46, FAR);
    away = 3;
    hills(470, 150, 30, NEAR);
}

/** @brief The street, and the edge of its pavement. */
static void street(void) {
    away = 1;
    draw_rect(-120, FLOOR, 1520, 240, 0, inside(GROUND));
    away = 0;
    draw_rect(-120, 648, 1520, 160, 0, inside(ROAD));
    draw_rect(-120, 644, 1520, SDL_max(look->line, 4), 0, col(SHADE));
    for (int i = 0; i < 17 && !look->bare; i++) {
        draw_line((float)i * 90 - 60, FLOOR + 4, (float)i * 90 - 100, 642, 1.5f, col(SHADE));
    }
}

/** @brief A house of those behind. */
static void behind(float x, float w, float h, int kind) {
    box(x, FLOOR - h, w, h, 0, kind % 2 ? WALL : SHADE);
    shape((Vec2[]){{x - 8, FLOOR - h}, {x + w + 8, FLOOR - h}, {x + w - 20, FLOOR - h - 36}, {x + 20, FLOOR - h - 36}},
        4, kind % 2 ? MAIN : SECOND);
    for (float wy = FLOOR - h + 24; wy < FLOOR - 50; wy += 62) {
        for (float wx = x + 20; wx < x + w - 30; wx += 46) {
            patch(wx, wy, 24, 34, 2, DARK);
            patch(wx + 3, wy + 3, 18, 14, 1, LIGHT);
        }
    }
}

/** @brief A window of the floor over the shop, with its shutters and its flowers. */
static void window(float x, float y) {
    patch(x - 4, y - 4, 60, 82, 2, SHADE);
    patch(x, y, 52, 74, 1, DARK);
    for (int side = 0; side < 2; side++) {
        float sx = x - 26 + (float)side * 78;
        patch(sx, y - 2, 24, 78, 1, SECOND);
        for (int i = 0; i < 6; i++) {
            mark(sx + 4, y + 8 + (float)i * 12, sx + 20, y + 8 + (float)i * 12, 2, SHADE);
        }
    }
    mark(x + 26, y + 2, x + 26, y + 72, 3, LIGHT);
    patch(x - 6, y + 74, 64, 12, 2, MAIN);
    for (int i = 0; i < 6; i++) {
        spot(x + (float)i * 11 - 1, y + 72 - 5 * always(i), 8, 7, LEAF);
        spot(x + (float)i * 11 + 1, y + 68 - 6 * always(i + 4), 4, 4, i % 2 ? ACCENT : SUN);
    }
}

/** @brief The shop: its wall, its door, its glass and its awning. */
static void shop(const char *sign) {
    box(390, 176, 430, FLOOR - 176, 0, WALL);
    box(376, 160, 458, 20, 3, MAIN);
    patch(390, 180, 430, 8, 0, SHADE);
    patch(780, 188, 40, FLOOR - 188, 0, SHADE);
    for (int i = 0; i < 3; i++) {
        window(436 + (float)i * 128, 206);
    }
    patch(412, 424, 226, 116, 3, DARK);
    patch(420, 432, 210, 92, 2, LIGHT);
    mark(524, 432, 524, 524, 5, DARK);
    for (int i = 0; i < 14; i++) { // what is for sale, in two shelves
        spot(434 + (float)(i % 7) * 31, 474 + (float)(i / 7) * 44, 12, 12,
            (const int[]){ACCENT, LEAF, SUN, MAIN}[(i * 5 + i / 7) % 4]);
    }
    mark(422, 487, 628, 487, 4, SECOND);
    patch(664, 424, 92, FLOOR - 424, 3, SECOND);
    patch(674, 436, 72, 62, 2, LIGHT);
    spot(744, 510, 4, 4, SUN);
    box(430, 318, 350, 46, 5, SECOND);
    if (details()) {
        float wide = text_width(FONT_BOLD, 30, 1, sign);
        text_draw(FONT_BOLD, 30 * SDL_min(1, 320 / wide), 1, 605, 330, ALIGN_CENTER,
            look->solid >= 1 ? color_hex(look->color[SUN]) : col(LIGHT), sign);
    }
    for (int i = 0; i < 10; i++) { // the awning, strip by strip
        float a = 404 + (float)i * 40, b = 386 + (float)i * 44;
        int role = i % 2 ? LIGHT : MAIN;
        shape((Vec2[]){{a, 372}, {a + 40, 372}, {b + 44, 420}, {b, 420}}, 4, role);
        oval(b + 22, 421, 21, 12, role);
    }
}

/** @brief A box of fruit, tilted to the street. */
static void crate(float x, float y, int fruit) {
    for (int i = 0; i < 9; i++) {
        oval(x + 14 + (float)(i % 5) * 15 + (float)(i / 5) * 7, y - 36 - (float)(i / 5) * 11, 10, 10, fruit);
    }
    shape((Vec2[]){{x, y - 36}, {x + 88, y - 36}, {x + 82, y}, {x + 6, y}}, 4, SHADE);
    mark(x + 4, y - 24, x + 84, y - 24, 3, DARK);
    mark(x + 6, y - 11, x + 82, y - 11, 3, DARK);
}

/** @brief The tree. */
static void tree(float x, float y, float time) {
    float sway = SDL_sinf(time * .8f) * 3;
    bar(x, y, x + 6, y - 150, 20, DARK);
    bar(x + 3, y - 96, x + 46, y - 166, 11, DARK);
    static const float AT[][3] = {
        {-62, -190, 54}, {60, -186, 56}, {0, -244, 66}, {-36, -226, 54}, {44, -236, 52}, {0, -176, 56}};
    for (int i = 0; i < 6; i++) {
        oval(x + AT[i][0] + sway, y + AT[i][1], AT[i][2], AT[i][2] * .88f, LEAF);
    }
    for (int i = 0; i < 16; i++) { // some of its leaves, and its oranges
        float turn = always(i) * 2 * PI, far = 30 + 64 * always(i + 40);
        float lx = x + sway + SDL_cosf(turn) * far, ly = y - 212 + SDL_sinf(turn) * far * .7f;
        if (i % 3) {
            mark(lx - 7, ly + 3, lx + 7, ly - 3, 3, NEAR);
        } else {
            spot(lx, ly, 9, 9, SUN);
        }
    }
}

/** @brief The lamp post. */
static void lamp(float x, float y) {
    box(x - 14, y - 12, 28, 12, 3, DARK);
    bar(x, y - 8, x, y - 232, 8, DARK);
    bar(x - 20, y - 196, x + 20, y - 196, 5, DARK);
    shape((Vec2[]){{x - 15, y - 274}, {x + 15, y - 274}, {x + 10, y - 234}, {x - 10, y - 234}}, 4, SUN);
    shape((Vec2[]){{x - 20, y - 274}, {x + 20, y - 274}, {x, y - 296}}, 3, DARK);
}

/** @brief A bicycle that leans on nothing, as in all drawings. */
static void bicycle(float x, float y) {
    for (int k = 0; k < 2; k++) {
        float wx = x + (float)k * 104;
        if (pass == SHADOW) {
            oval(wx, y - 32, 30, 30, DARK);
        } else {
            draw_ring(wx, y - 32, 32 + (pass == LINE ? look->line : 0), 5 + (pass == LINE ? 2 * look->line : 0),
                pass == LINE          ? outline(SECOND)
                : look->way == HOLLOW ? col(SECOND)
                                      : col(DARK));
        }
        for (int i = 0; i < 6; i++) {
            float turn = (float)i * PI / 3 + .3f;
            mark(wx, y - 32, wx + SDL_cosf(turn) * 29, y - 32 + SDL_sinf(turn) * 29, 1.2f, SHADE);
        }
    }
    static const float TUBE[][4] = {{0, -32, 30, -76}, {30, -76, 84, -80}, {30, -76, 48, -30}, {48, -30, 84, -80},
        {0, -32, 48, -30}, {104, -32, 80, -94}, {30, -76, 26, -88}};
    for (int i = 0; i < 7; i++) {
        bar(x + TUBE[i][0], y + TUBE[i][1], x + TUBE[i][2], y + TUBE[i][3], 6, MAIN);
    }
    bar(x + 14, y - 90, x + 38, y - 90, 8, DARK);
    bar(x + 80, y - 94, x + 96, y - 98, 6, DARK);
    box(x + 84, y - 90, 38, 28, 4, SHADE);
    spot(x + 48, y - 30, 7, 7, DARK);
}

/** @brief Whoever goes shopping, with a hat and a basket. */
static void shopper(float x, float y, float time) {
    float step = SDL_sinf(time * 4) * 9, bounce = SDL_fabsf(SDL_cosf(time * 4)) * 3;
    y -= bounce;
    bar(x - 4, y - 40, x - 6 - step, y - 4 + bounce, 9, SKIN);
    bar(x + 6, y - 40, x + 6 + step, y - 4 + bounce, 9, SKIN);
    oval(x - 2 - step, y - 3 + bounce, 10, 5, DARK);
    oval(x + 10 + step, y - 3 + bounce, 10, 5, DARK);
    bar(x + 12, y - 98, x + 27 - step * .4f, y - 64, 8, SKIN);
    shape((Vec2[]){{x - 13, y - 108}, {x + 14, y - 108}, {x + 31, y - 36}, {x - 29, y - 36}}, 4, ACCENT);
    for (int i = 0; i < 6; i++) {
        spot(x - 12 + (float)(i % 3) * 13 + (float)(i / 3) * 5, y - 52 - (float)(i / 3) * 20, 3, 3, LIGHT);
    }
    shape((Vec2[]){{x + 10, y - 62}, {x + 50, y - 62}, {x + 44, y - 36}, {x + 16, y - 36}}, 4, SHADE);
    oval(x + 24, y - 66, 8, 7, MAIN);
    oval(x + 37, y - 67, 7, 8, LEAF);
    oval(x - 6, y - 128, 17, 20, DARK);
    oval(x + 2, y - 126, 16, 17, SKIN);
    spot(x + 8, y - 126, 2, 3, DARK);
    mark(x + 6, y - 117, x + 12, y - 118, 2, ACCENT);
    oval(x - 1, y - 139, 32, 7, SUN);
    oval(x - 3, y - 146, 17, 12, SUN);
    patch(x - 20, y - 146, 34, 5, 2, MAIN);
}

/** @brief The dog, who goes first. */
static void dog(float x, float y, float time) {
    float step = SDL_sinf(time * 9) * 6, wag = SDL_sinf(time * 12) * 6;
    for (int i = 0; i < 4; i++) {
        float lx = x - 20 + (float)(i % 2) * 7 + (float)(i / 2) * 32;
        bar(lx, y - 20, lx + (i % 2 ? step : -step), y - 3, 6, LIGHT);
    }
    bar(x - 24, y - 32, x - 40, y - 48 + wag, 6, LIGHT);
    oval(x - 2, y - 28, 28, 14, LIGHT);
    oval(x + 28, y - 42, 15, 13, LIGHT);
    oval(x + 41, y - 38, 9, 7, LIGHT);
    oval(x + 20, y - 42, 6, 12, MAIN);
    spot(x - 10, y - 30, 11, 8, MAIN);
    spot(x + 48, y - 40, 4, 3, DARK);
    spot(x + 32, y - 45, 2.4f, 3, DARK);
}

/** @brief What is nearest: some leaves that come out of a pot. */
static void plant(float x, float y, float time) {
    for (int i = 0; i < 7; i++) {
        float turn = -PI / 2 + ((float)i - 3) * .36f + .03f * SDL_sinf(time + (float)i),
              far = 128 - 9 * SDL_fabsf((float)i - 3);
        float ex = x + SDL_cosf(turn) * far, ey = y - 40 + SDL_sinf(turn) * far, sx = -SDL_sinf(turn) * 15,
              sy = SDL_cosf(turn) * 15;
        float mx = (x + ex) / 2, my = (y - 40 + ey) / 2;
        shape((Vec2[]){{x, y - 40}, {mx + sx, my + sy}, {ex, ey}, {mx - sx, my - sy}}, 4, LEAF);
        mark(x, y - 40, ex, ey, 1.6f, NEAR);
    }
    shape((Vec2[]){{x - 40, y - 50}, {x + 40, y - 50}, {x + 29, y + 20}, {x - 29, y + 20}}, 4, MAIN);
}

/** @brief Gets ready for each of the times that a thing is drawn. False if this style does not have that one. */
static bool begin_turn(int turn, bool only_shadows) {
    edge = false;
    if (only_shadows) {
        pass = SHADOW;
        transform_push();
        return turn == 0 || (transform_pop(), false);
    }
    bool sheet = look->way == CUT;
    if ((turn == 0 && !sheet) || (turn == 1 && look->line <= 0)) {
        return false;
    }
    transform_push();
    pass = turn == 2 ? FILL : LINE;
    edge = sheet && turn == 1;
    if (sheet && turn < 2) {
        transform_move(turn ? -1 : 4, turn ? -1 : 6); // the shadow of the sheet, and its pale edge
    }
    return true;
}

/** @brief Draws one thing as the style asks: its edge, its line and its colour. */
#define THING(FLOOR_AT, AWAY, WHAT)                                                                                    \
    for (int turn = 0; turn < 3; turn++) {                                                                             \
        base = (FLOOR_AT);                                                                                             \
        away = (AWAY);                                                                                                 \
        if (begin_turn(turn, only_shadows)) {                                                                          \
            WHAT;                                                                                                      \
            transform_pop();                                                                                           \
        }                                                                                                              \
    }

/** @brief All that stands in the street, from the back to the front. */
static void things(const char *sign, float time, bool only_shadows) {
    if (!look->bare) {
        THING(FLOOR, 2, behind(-40, 190, 250, 0));
        THING(FLOOR, 2, behind(166, 214, 204, 1));
        THING(FLOOR, 2, behind(834, 190, 226, 1));
        THING(FLOOR, 2, behind(1036, 268, 286, 2));
    }
    THING(FLOOR, 1, shop(sign));
    if (!look->bare) {
        THING(588, 1, crate(404, 588, ACCENT));
        THING(588, 1, crate(500, 588, SUN));
        THING(592, 1, crate(572, 592, LEAF));
    }
    THING(600, 0, tree(226, 600, time));
    THING(604, 0, lamp(884, 604));
    THING(622, 0, bicycle(1000, 622));
    THING(634, 0, shopper(752, 634, time));
    THING(640, 0, dog(850, 640, time));
    if (!look->bare) {
        THING(712, 0, plant(86, 704, time));
        THING(712, 0, plant(1216, 716, time + 2));
    }
}

/** @brief Darkens it all, except around the lamp and the glass of the shop. */
static void lamps(void) {
    lights_begin(color_hex(look->shadow));
    lights_add((Light){.at = {884, 352}, .color = color_hex(look->color[SUN]), .reach = 330, .size = 8, .glow = .3f});
    lights_add((Light){.at = {524, 478}, .color = color_hex(look->color[SUN]), .reach = 260, .size = 20, .glow = .12f});
    lights_add((Light){.at = {710, 468}, .color = color_hex(look->color[SUN]), .reach = 200, .size = 14, .glow = .1f});
    lights_end();
}

void corner_draw(const Look *style, const char *sign, float time) {
    look = style;
    transform_push();
    if (look->way == TILTED) {
        transform_move(640, 380);
        transform_rotate(-.14f);
        transform_scale(1.12f, 1.12f);
        transform_move(-640, -380);
    }
    sky(time);
    street();
    if (look->shade > 0) {
        layer_begin(1280, 720);
        things(sign, time, true);
        Image fallen = layer_end();
        image_draw_as(
            fallen, (Rect){0, 0, 1280, 720}, (ImageStyle){.tint = color_hex(look->shadow), .opacity = look->shade});
    }
    things(sign, time, false);
    transform_pop();
    if (look->night) {
        lamps();
    }
}
