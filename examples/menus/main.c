/**
 * @file main.c
 * @brief Six first screens, for six games that do not exist. The same four things can be chosen in all of them, and none is a list of boxes.
 *
 * Each one has a single idea, that comes from its game: a cable car, a poster, a board of trains, a hand of cards, the dial of a safe and,
 * the last one, the look of the engine itself. Take the idea of one, and not its colours. All of them are used with anything, because under
 * each choice there is an ui_area(): how it looks is only what is drawn over it.
 */
#include "base/settings.h"
#include "base/text.h"
#include "base/layout.h"
#include "draw/prompts.h"
#include "draw/transition.h"
#include "draw/widgets.h"
#include "graphics/images.h"
#include "rules/chance.h"
#include "run/door.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** How many things can be chosen. */
#define CHOICES 4
/** How many menus there are. */
#define MENUS 6

/** @brief The effects, in the order of SOUNDS. */
enum { S_HOVER, S_PRESS, S_CHEER };

/** The files of the effects. */
static const SoundFile SOUNDS[] = {{"hover"}, {"press", .vary = .05f}, {"cheer"}};

/** @brief The buttons. */
enum { B_CHOICE = 1, B_OPTIONS_IN = 20, B_MENU = 40 };

/** What can be chosen, as keys of assets/lang. */
static const char *const SAYS[CHOICES] = {"continue", "new", "options", "quit"};

static int menu; ///< which one is seen
static int next_menu; ///< the one that is coming
static float since; ///< seconds since it came out
static bool in_options; ///< the options are open
static float since_options; ///< seconds since then
static float hot[CHOICES]; ///< how selected each one is, from 0 to 1; it goes a little too far
static float press[CHOICES]; ///< how pushed in, the same
static float slides; ///< what goes after the one that is selected: the cabin, or the dial
static Image logo; ///< that of the engine

/** @brief Which one is selected. */
static int selected(void) {
    return SDL_clamp(ui_focus() - B_CHOICE, 0, CHOICES - 1);
}

/** @brief What is under each choice: it can be pressed there. What is drawn is up to each menu. */
static void choice(int which, Rect area) {
    if (ui_area(B_CHOICE + which, area, &hot[which], &press[which])) {
        sound_play(which < 2 ? S_CHEER : S_PRESS, .7f, 1);
        in_options = which == 2;
        since_options = 0;
        game_quit = game_quit || which == 3;
        if (in_options) {
            ui_select(B_OPTIONS_IN);
        }
    }
    ui_name(B_CHOICE + which, text_get(SAYS[which]));
}

/** @brief How far something has come in, from 0 to 1: each one a bit after the one before. */
static float comes(int which) {
    return motion(EASE_OUT, since, .1f + motion_turn(which, CHOICES), .35f);
}

/** @brief Something that sways slowly, from -1 to 1. Quiet, it does not. */
static float sway(float speed, float from) {
    return settings.calm ? 0 : SDL_sinf(input.time * speed + from);
}

/** @brief What is behind everything, from one colour to another downwards. */
static void draw_sky(Uint32 top, Uint32 bottom) {
    for (int i = 0; i < 24; i++) {
        draw_sharp_rect(view_area.x, view_area.y + view_area.h * (float)i / 24, view_area.w, view_area.h / 24 + 1,
            color_mix(color_hex(top), color_hex(bottom), (float)i / 23));
    }
}

// ---------- 1. A place: the choices are somewhere in the world of the game

/** @brief A hill, with its top at a height, and firs on it. */
static void draw_hill(float base, float high, float wide, float from, Color color, int trees) {
    Vec2 at[34];
    int n = curve_cubic(at, (Vec2){view_area.x - 20, base}, (Vec2){from, base - high * 1.7f},
        (Vec2){from + wide, base - high * .1f}, (Vec2){view_area.x + view_area.w + 20, base - high}, 30);
    for (int i = 0; i + 1 < n; i++) {
        draw_polygon((Vec2[]){{at[i].x - 1, at[i].y}, {at[i + 1].x + 1, at[i + 1].y}, {at[i + 1].x + 1, 800},
                         {at[i].x - 1, 800}},
            4, color); // each piece goes over the last one a bit, and no line is seen between them
        if (trees && i % trees == 1) {
            draw_polygon(
                (Vec2[]){{at[i].x - 13, at[i].y + 6}, {at[i].x, at[i].y - 44}, {at[i].x + 13, at[i].y + 6}}, 3, color);
        }
    }
}

/** @brief A cable car goes up a mountain, and stops at what is selected. */
static void menu_place(void) {
    const Vec2 low = {150, 640}, high = {1190, 150};
    draw_sky(0xFFB48A, 0xFFF0CF);
    draw_circle(930, 330, 84, color_hex(0xFFF7E0));
    draw_hill(560, 330, 500, 560, color_hex(0xE8937D), 0);
    draw_hill(640, 260, 420, 700, color_hex(0xB9667A), 5);
    draw_hill(740, 210, 300, 820, color_hex(0x6B3F63), 3);
    slides = follow(slides, (float)selected(), 5, input.dt);
    draw_line(low.x - 300, low.y + 141, high.x + 300, high.y - 141, 4, color_hex(0x3B2340));
    for (int i = 0; i < CHOICES; i++) {
        float t = .1f + .25f * (float)i, x = low.x + (high.x - low.x) * t, y = low.y + (high.y - low.y) * t,
              big = SDL_clamp(hot[i], 0, 1), shown = comes(i);
        choice(i, (Rect){x - 46, y + 24, 300, 74});
        draw_line(x, y, x, 800, 9, color_hex(0x3B2340)); // the pylon that holds it
        draw_circle(x, y, 9, color_hex(0x3B2340));
        const char *says = text_get(SAYS[i]);
        float wide = text_width(FONT_BOLD, 26, 0, says) + 36,
              left = x + 14 + 44 * SDL_clamp(1 - SDL_fabsf((float)i - slides), 0, 1),
              up = y + 36 + (1 - shown) * 30 + 3 * press[i];
        draw_rect(left, up, wide, 48, 8,
            color_fade(color_mix(color_hex(0xFFF3D9), color_hex(0x3B2340), big),
                shown)); // a sign: on a mountain, letters alone are not read
        text_draw(FONT_BOLD, 26, 0, left + 18, up + 24, ALIGN_LEFT,
            color_fade(color_mix(color_hex(0x3B2340), COLOR_WHITE, big), shown), says);
    }
    float t = .1f + .25f * slides, x = low.x + (high.x - low.x) * t, y = low.y + (high.y - low.y) * t;
    transform_push();
    transform_move(x, y);
    transform_rotate(sway(1.7f, 0) * .05f + ((float)selected() - slides) * .16f);
    draw_line(0, 0, 0, -8, 8, color_hex(0x3B2340));
    draw_line(0, 0, 0, 34, 5, color_hex(0x3B2340));
    draw_rect(-44, 30, 88, 62, 16, color_hex(0xF2503B));
    draw_rect(-35, 38, 32, 26, 7, color_hex(0xFFE9B8));
    draw_rect(3, 38, 32, 26, 7, color_hex(0xFFE9B8));
    draw_rect(-44, 72, 88, 6, 0, color_hex(0xB93327));
    transform_pop();
    text_draw(FONT_BOLD, 84, -2, 70, 110, ALIGN_LEFT, color_hex(0x3B2340), "Upper");
    text_draw(FONT_BOLD, 84, -2, 70, 190, ALIGN_LEFT, color_hex(0x3B2340), "Station");
}

// ---------- 2. A poster: only letters, very big, and two colours

/** @brief All of it leans, and what is selected is cut out in white. */
static void menu_poster(void) {
    static const float SIZE[CHOICES] = {92, 104, 82, 82};
    draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h, color_hex(0xE4172E));
    float in = motion(EASE_OUT, since, 0, .3f);
    draw_polygon((Vec2[]){{view_area.x, view_area.y}, {850 * in, view_area.y}, {520 * in, 740}, {view_area.x, 740}}, 4,
        color_hex(0x0E0B0D));
    draw_polygon((Vec2[]){{880 * in, view_area.y}, {912 * in, view_area.y}, {582 * in, 740}, {550 * in, 740}}, 4,
        color_hex(0x0E0B0D));
    transform_push();
    transform_move(1190, 330);
    transform_rotate(PI / 2 - .11f);
    text_draw(FONT_BOLD, 208, -7, 0, 40, ALIGN_CENTER, color_hex(0x0E0B0D), "RIOT");
    text_draw(FONT_BOLD, 104, -3, -10, 204, ALIGN_CENTER, COLOR_WHITE, "RADIO");
    transform_pop();
    float y = 150;
    for (int i = 0; i < CHOICES; i++) {
        const char *says = text_get(SAYS[i]);
        float size =
            SIZE[i] * SDL_min(1, 540 / text_width(FONT_BOLD, SIZE[i], -3, says)); // in some languages it is longer
        float wide = text_width(FONT_BOLD, size, -3, says), big = SDL_clamp(hot[i], 0, 1.15f),
              x = 70 + 26 * (float)(i % 2) - (1 - comes(i)) * 700;
        choice(i, (Rect){60, y - 56, 600, 112});
        transform_push();
        transform_move(x, y);
        transform_rotate(-.09f + .05f * (float)(i % 2));
        transform_scale(1 - .05f * press[i], 1 - .05f * press[i]);
        if (big > .02f) {
            float w = (wide + 60) * big;
            draw_polygon((Vec2[]){{-34, -size * .52f}, {w, -size * .62f}, {w - 22, size * .5f}, {-14, size * .6f}}, 4,
                COLOR_WHITE);
        }
        text_draw(FONT_BOLD, size, -3, 0, 0, ALIGN_LEFT, color_mix(COLOR_WHITE, color_hex(0x0E0B0D), big), says);
        transform_pop();
        y += 138;
    }
}

// ---------- 3. A thing: the menu is an object of the game

/** @brief A line of the board, letter by letter: each one turns until it finds its own. */
static void draw_flaps(float x, float y, const char *says, int places, Color color, int row) {
    const char *at = says;
    for (int i = 0; i < places; i++) {
        char letter[5] = " ";
        Uint32 code = *at ? SDL_StepUTF8(&at, NULL) : ' ';
        bool turns = !settings.calm && since < .25f + .045f * (float)i + .16f * (float)row;
        if (turns) {
            unsigned seed = (unsigned)(i * 31 + row * 97) + (unsigned)(since * 22);
            chance_index(&seed, 2);
            code = (Uint32)('A' + chance_index(&seed, 26));
        }
        *SDL_UCS4ToUTF8(code, letter) = 0;
        draw_rect(x, y - 25, 31, 50, 5, color_hex(0x23262E));
        draw_sharp_rect(x, y - 25, 31, 25, color_hex(0x2B2F39)); // the upper half, which is what falls
        text_draw(FONT_BOLD, 30, 0, x + 15.5f, y, ALIGN_CENTER, turns ? color_fade(color, .6f) : color, letter);
        draw_sharp_rect(x, y - .5f, 31, 1, color_fade(color_hex(0x14161B), .7f)); // where it folds
        x += 34;
    }
}

/** @brief The board of a station: what is selected is the next train. */
static void menu_board(void) {
    static const char *const TIME[CHOICES] = {"08:15", "08:22", "08:40", "09:05"};
    draw_sky(0xC9D3D6, 0xE6E2D6);
    for (float x = SDL_floorf(view_area.x / 90) * 90; x < view_area.x + view_area.w; x += 90) { // tiles
        draw_sharp_rect(x, view_area.y, 2, view_area.h, color_hex(0xBAC3C2));
    }
    draw_rect(200, view_area.y - 20, 14, 130, 0, color_hex(0x3A3F4A));
    draw_rect(1066, view_area.y - 20, 14, 130, 0, color_hex(0x3A3F4A));
    draw_rect(90, 84, 1100, 500, 14, color_hex(0x3A3F4A));
    draw_rect(102, 96, 1076, 476, 8, color_hex(0x14161B));
    text_draw(FONT_BOLD, 60, -1, 132, 146, ALIGN_LEFT, color_hex(0xFFD23F), "Platform 3");
    draw_circle(1116, 146, 27, COLOR_WHITE);
    draw_line(1116, 146, 1116, 128, 4, COLOR_INK);
    float turn = input.time * .1f;
    draw_line(1116, 146, 1116 + 14 * SDL_cosf(turn), 146 + 14 * SDL_sinf(turn), 4, COLOR_INK);
    for (int i = 0; i < CHOICES; i++) {
        char says[64];
        float y = 240 + 84 * (float)i, big = SDL_clamp(hot[i], 0, 1);
        choice(i, (Rect){116, y - 38, 1048, 76});
        draw_rect(116, y - 38 + 2 * press[i], 1048, 76, 8, color_fade(color_hex(0xFFD23F), big));
        SDL_strlcpy(says, text_get(SAYS[i]), sizeof says);
        SDL_strupr(says);
        draw_flaps(136, y, TIME[i], 5, color_hex(0xFFD23F), i);
        draw_flaps(352, y, says, 18, COLOR_WHITE, i);
        bool now = selected() == i && !settings.calm ? SDL_fmodf(input.time, 1) < .6f : selected() == i;
        draw_circle(1062, y, 15, color_hex(now ? 0x3DDC84 : 0x2F343D));
        draw_circle(1118, y, 15, color_hex(0x2F343D));
    }
}

// ---------- 4. A hand: each choice is a piece that is played with

/** @brief The drawing of each card, with its middle at 0, 0. */
static void draw_suit(int which, Color color) {
    if (which == 0) { // to go on
        draw_round_polygon((Vec2[]){{-26, -34}, {34, 0}, {-26, 34}}, 3, 12, color);
    } else if (which == 1) { // something new
        for (int i = 0; i < 4; i++) {
            float turn = (float)i * PI / 4;
            draw_line(-38 * SDL_cosf(turn), -38 * SDL_sinf(turn), 38 * SDL_cosf(turn), 38 * SDL_sinf(turn), 13, color);
        }
    } else if (which == 2) { // what can be moved
        for (int i = -1; i <= 1; i++) {
            draw_line(-40, 26 * (float)i, 40, 26 * (float)i, 8, color);
            draw_circle(i ? 18 * (float)i : -20, 26 * (float)i, 12, color);
        }
    } else { // out
        draw_line(-28, -28, 28, 28, 15, color);
        draw_line(28, -28, -28, 28, 15, color);
    }
}

/** @brief Four cards in a hand, and the one that is selected comes up. */
static void menu_cards(void) {
    static const Uint32 INKS[CHOICES] = {0xE0393E, 0x1F6FEB, 0x2A9D6B, 0x3A2E39};
    draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h, color_hex(0x1E6B52));
    draw_ellipse(640, 330, 700, 330, color_hex(0x1F7455));
    draw_ellipse(640, 330, 520, 230, color_hex(0x237D5E));
    text_draw(FONT_BOLD, 108, -3, 640, 108, ALIGN_CENTER, color_hex(0xFFF3D6), "Double");
    text_draw(FONT_BOLD, 50, 0, 640, 184, ALIGN_CENTER, color_hex(0xFFC857), "or nothing");
    for (int turn = 0; turn < CHOICES; turn++) {
        int i = turn < selected()     ? turn
                : turn == CHOICES - 1 ? selected()
                                      : turn + 1; // the one that is selected goes over the others
        float from = (float)i - 1.5f, big = SDL_clamp(hot[i], 0, 1.2f), in = comes(i);
        choice(i, (Rect){640 + from * 206 - 98, 300, 196, 330});
        transform_push();
        transform_move(640 + from * 206,
            462 + SDL_fabsf(from) * SDL_fabsf(from) * 16 - 62 * big + (1 - in) * 420 + sway(1.3f, from) * 4);
        transform_rotate(from * .1f * (1 - SDL_min(big, 1)));
        transform_scale(1 + .1f * big - .06f * press[i], 1 + .1f * big - .06f * press[i]);
        draw_rect(-100, -146, 208, 306, 20, color_fade(COLOR_INK, .25f));
        draw_rect(-104, -152, 208, 304, 20, color_hex(0xFFF9EC));
        draw_rect(-90, -138, 180, 214, 12, color_mix(color_hex(INKS[i]), COLOR_WHITE, .82f));
        transform_push();
        transform_move(0, -31);
        draw_suit(i, color_hex(INKS[i]));
        transform_pop();
        text_draw(FONT_BOLD, 24, -.3f, 0, 114, ALIGN_CENTER, color_hex(INKS[i]), text_get(SAYS[i]));
        transform_pop();
    }
}

// ---------- 5. A gesture: to choose is to do something of the game

/** @brief The dial of a safe turns until what is selected is under the mark. */
static void menu_dial(void) {
    const Vec2 middle = {1010, 372};
    const float apart = .36f;
    draw_sky(0x20242C, 0x2C323D);
    for (int i = 0; i < 5; i++) { // the door
        draw_circle(view_area.x + 40, 60 + 150 * (float)i, 13, color_hex(0x454D5C));
    }
    slides = follow(slides, (float)selected(), 9, input.dt);
    draw_circle(middle.x, middle.y + 12, 452, color_hex(0x171A20));
    draw_circle(middle.x, middle.y, 452, color_hex(0x8A93A3));
    draw_circle(middle.x, middle.y, 436, color_hex(0xD5DAE2));
    for (int i = 0; i < 100; i++) {
        float turn = PI + ((float)i * PI / 50) - slides * apart, in = i % 5 ? 416 : 400;
        draw_line(middle.x + SDL_cosf(turn) * in, middle.y + SDL_sinf(turn) * in, middle.x + SDL_cosf(turn) * 428,
            middle.y + SDL_sinf(turn) * 428, i % 5 ? 2 : 5, color_hex(0x3A4150));
    }
    for (int i = 0; i < CHOICES; i++) {
        float turn = ((float)i - slides) * apart, big = SDL_clamp(1 - SDL_fabsf((float)i - slides), 0, 1);
        choice(i, (Rect){middle.x - 400, middle.y - 45 + ((float)i - (float)selected()) * 128, 300, 90});
        transform_push();
        transform_move(middle.x, middle.y);
        transform_rotate(-turn); // the first one is over the others
        text_draw(FONT_BOLD, 28 + 10 * big, -.5f, -376, 0, ALIGN_LEFT,
            color_fade(color_mix(color_hex(0x59616F), color_hex(0xC8102E), big), comes(i)), text_get(SAYS[i]));
        transform_pop();
    }
    draw_circle(middle.x + 30, middle.y + 8, 118, color_hex(0x9AA3B2));
    draw_circle(middle.x + 30, middle.y, 118, color_hex(0x2C323D));
    draw_circle(middle.x + 30, middle.y, 96, color_hex(0x3A4150));
    draw_line(middle.x + 30, middle.y - 62, middle.x + 30, middle.y + 62, 26, color_hex(0x8A93A3));
    draw_round_polygon(
        (Vec2[]){{516, middle.y - 20}, {548, middle.y}, {516, middle.y + 20}}, 3, 6, color_hex(0xC8102E)); // the mark
    text_draw(FONT_BOLD, 92, -3, 86, 320, ALIGN_LEFT, color_hex(0xF1F3F7), "Quiet");
    text_draw(FONT_BOLD, 92, -3, 86, 410, ALIGN_LEFT, color_hex(0xF1F3F7), "Money");
}

// ---------- 6. The engine: pixels, its blue, and its logo

/** @brief The look of C-Indie Engine: everything goes in steps of 4. */
static void menu_engine(void) {
    draw_sky(0x1B1F5A, 0x3B6FE0);
    for (int i = 0; i < 40; i++) { // hills made of blocks
        float x = view_area.x + (float)i * view_area.w / 40, far = 44 + SDL_floorf(SDL_sinf((float)i * .5f) * 7) * 4,
              near = 24 + SDL_floorf(SDL_sinf((float)i * .33f + 2) * 5) * 4;
        draw_sharp_rect(x, 600 - far, view_area.w / 40 + 1, 400, color_hex(0x2B4FB8));
        draw_sharp_rect(x, 664 - near, view_area.w / 40 + 1, 400, color_hex(0x1B1F5A));
    }
    float jump = SDL_floorf(sway(2.2f, 0) * 2 + .5f) * 4;
    image_draw(logo, (Rect){780, 150 + jump, 320, 320});
    text_draw(FONT_REGULAR, 80, 0, 116, 150, ALIGN_LEFT, color_hex(0x10133D), "C-Indie");
    text_draw(FONT_REGULAR, 80, 0, 112, 144, ALIGN_LEFT, COLOR_WHITE, "C-Indie");
    for (int i = 0; i < CHOICES; i++) {
        float y = 232 + 88 * (float)i, x = 112 + SDL_floorf((1 - comes(i)) * -140) * 4, big = SDL_clamp(hot[i], 0, 1);
        choice(i, (Rect){112, y, 420, 72});
        float down = press[i] > .4f ? 4 : 0;
        bool on = big > .5f;
        draw_pixel_rect(x - 4, y - 4, 428, 84, 4, color_hex(0x10133D));
        draw_pixel_rect(x, y + 4, 420, 72, 4, color_hex(on ? 0xB9402F : 0x24317F));
        draw_pixel_rect(x, y + down, 420, 68 - down, 4, color_hex(on ? 0xFF6A4D : 0x3F63D8));
        draw_sharp_rect(x + 8, y + 4 + down, 404, 4, color_hex(on ? 0xFFA58F : 0x7FA0FF));
        text_draw(FONT_REGULAR, 32, 0, x + 60, y + 34 + down, ALIGN_LEFT, COLOR_WHITE, text_get(SAYS[i]));
        for (int k = 0; k < 4 && on; k++) { // an arrow, by columns
            draw_sharp_rect(x + 24 + 4 * (float)k, y + 22 + down + 4 * (float)k, 4, 28 - 8 * (float)k, COLOR_YELLOW);
        }
    }
}

// ---------- all of them

/** The six. */
static void (*const DRAW[MENUS])(void) = {menu_place, menu_poster, menu_board, menu_cards, menu_dial, menu_engine};

/** @brief When nothing is seen, the other one is put. */
static void change_menu(void) {
    menu = next_menu;
    since = 0;
    slides = 0;
    ui_select(B_CHOICE);
}

/** @brief Goes to another one. */
static void go_to(int which) {
    if (!transition_busy() && !in_options) {
        next_menu = (which + MENUS) % MENUS;
        transition_start(TRANSITION_BANDS, (Vec2){640, 360}, COLOR_INK, change_menu);
    }
}

/** @brief Q and E go to the others. */
static bool on_key(const SDL_KeyboardEvent *key) {
    int way = key->key == SDLK_E ? 1 : key->key == SDLK_Q ? -1 : 0;
    if (way) {
        go_to(menu + way);
    }
    return way != 0;
}

/** @brief And the upper buttons of a gamepad. */
static bool on_pad_button(int dev, int button) {
    int way = button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER ? 1 : button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER ? -1 : 0;
    if (way) {
        go_to(menu + way);
    }
    return way != 0;
}

/** @brief Once, when everything is open. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    ui_style = ui_style_from(color_hex(0x1D2233), color_hex(0xF3F5FB), color_hex(0xFFC93C), COLOR_WHITE);
    logo = image_load("art/logo.png", true);
    ui_select(B_CHOICE);
    door_whole("menu", &menu);
}

/** @brief Which one it is, down in a corner. It can be pressed with the mouse, and the arrows do not stop there. */
static void draw_which(void) {
    draw_rect(886, 662, 370, 44, 22, color_fade(COLOR_INK, .72f));
    ui_mouse_only(true);
    for (int i = 0; i < MENUS; i++) {
        float x = 912 + 22 * (float)i;
        if (ui_area(B_MENU + i, (Rect){x - 11, 662, 22, 44}, NULL, NULL)) {
            go_to(i);
        }
        draw_circle(x, 684, i == menu ? 7 : 4.5f, i == menu ? COLOR_YELLOW : COLOR_WHITE);
    }
    ui_mouse_only(false);
    prompt_text(FONT_BOLD, 17, 1240, 684, ALIGN_RIGHT, COLOR_WHITE, text_get("other"));
}

/** @brief Every picture. */
static void frame(void) {
    menu = SDL_clamp(menu, 0, MENUS - 1); // somebody can change it through the door
    since += input.dt;
    ui_block(in_options || transition_busy());
    DRAW[menu]();
    draw_which();
    ui_block(false);
    if (in_options) {
        float shown = motion(EASE_OUT, since_options += input.dt, 0, .2f);
        Rect area = rect_place(safe_area, 580, 540, .5f, .5f);
        draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h, color_fade(COLOR_INK, .6f * shown));
        come_begin(COME_GROW, area, shown);
        if (ui_options(B_OPTIONS_IN, area)) {
            in_options = false;
            ui_select(B_CHOICE + 2); // back to where they were
        }
        come_end();
    }
    transition_draw();
    game_quit = game_quit || input.back;
}

/** What the engine has to know about this game. */
static const Game GAME = {
    .name = "Menus",
    .id = "dev.cindie.menus",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/CindiePixel-Bold.ttf",
                "fonts/Archivo-ExtraBold.ttf"}}, // the first one is only for the last menu
    .audio = {.sounds = SOUNDS, .sound_count = SDL_arraysize(SOUNDS)},
    .start = start,
    .frame = frame,
    .on_key = on_key,
    .on_pad_button = on_pad_button,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    return engine_run(&GAME, argc, argv);
}
