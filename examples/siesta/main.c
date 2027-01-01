/**
 * @file main.c
 * @brief Siesta: three in the afternoon, in August. Grandpa sleeps, and the whole village makes noise.
 */
#include "art.h"
#include "base/layout.h"
#include "base/random.h"
#include "base/settings.h"
#include "base/text.h"
#include "base/window.h"
#include "draw/particles.h"
#include "draw/prompts.h"
#include "draw/widgets.h"
#include "graphics/screen.h"
#include "run/door.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** @brief The effects, in the order of SOUNDS. */
enum {
    S_HOVER,
    S_PRESS,
    S_THROW,
    S_SLAP,
    S_POT,
    S_HUSH,
    S_COIN,
    S_SPLASH,
    S_CHAT,
    S_MEOW,
    S_GUST,
    S_BELLS,
    S_WAKE,
    S_HORN,
    S_BUILD,
    S_NO,
    S_PIPES,
    S_TILES,
    S_WIN,
    S_LOSE,
    S_CICADAS
};

/** @brief The files of the effects. */
static const SoundFile SOUNDS[] = {{"hover"}, {"press", .vary = .05f}, {"throw", .vary = .12f}, {"slap", .vary = .14f},
    {"pot", .vary = .08f}, {"hush", .vary = .12f}, {"coin", .vary = .03f}, {"splash", .vary = .12f},
    {"chat", .vary = .15f}, {"meow", .vary = .1f}, {"gust", .vary = .08f}, {"bells"}, {"wake", .vary = .1f},
    {"horn", .vary = .04f}, {"build"}, {"no"}, {"pipes", .vary = .03f}, {"tiles"}, {"win"}, {"lose"}, {"cicadas"}};

/** @brief The songs: while he sleeps, and the one of the band. */
enum { SONG_QUIET, SONG_BAND };

/** @brief The files of the songs: they are made by sounds.py. */
static const SongFile SONGS[] = {{"siesta", .score = true}, {"band", .score = true}};
/** @brief What plays them. */
static const InstrumentFile INSTRUMENTS[] = {
    {"guitar", 24}, {"trumpet", 56}, {"clarinet", 71}, {"tuba", 58}, {"cymbals", 120}, {"drums", DRUMS}};
/** Which part of the song each musician plays, in the order in which they are drawn: the drum, the trumpet, the tuba, the cymbals and the clarinet. */
static const int PLAYS[MUSICIANS] = {9, 1, 3, 4, 2};

enum {
    B_PLAY = 1,
    B_OPTIONS,
    B_AGAIN,
    B_HOME,
    B_LEFT,
    B_RIGHT,
    B_COOL,
    B_FAST,
    B_PAUSE,
    B_CAT,
    B_BELLS,
    B_PLACE = 20,
    B_RING = 40,
    B_VAN = 50,
    B_SETTINGS = 160
};

/** While somebody is choosing, time nearly stops. */
#define SLOWLY .12f
/** How long the tiles take to fall. */
#define FALL_S 1.15f
/** How far the choices are from the place. */
#define RING 88.f

/** @brief The guards, in assets/lang. */
static const char *const NAMES[GUARDS] = {"granny", "fan", "sprinkler", "chairs"};
/** @brief Their trades. */
static const char *const TRADES[GUARDS][2] = {
    {"granny1", "granny2"}, {"fan1", "fan2"}, {"sprinkler1", "sprinkler2"}, {"chairs1", "chairs2"}};
/** @brief Those who make noise. */
static const char *const WHO[NOISES] = {"kid", "pot", "mosquito", "scooter", "melons_who", "grinder", "band"};

static int open_place = -1; ///< the one that is being looked at
static float since_open; ///< seconds since it was opened
static float falling = FALL_S; ///< seconds since the tiles began to fall
static int fast = 1; ///< how many steps in each picture
static int hovered = -1; ///< the place that is under the mouse
static int ring_shown; ///< the guard whose reach is seen
static Stage falls_from; ///< which mural is falling
static bool options; ///< the options are open
static bool paused; ///< the game is stopped
static bool aiming; ///< a cat is in the hand
static float since_aim; ///< so that the press that takes the cat does not leave it as well
static float coins_shown; ///< the number of coins, which runs to where it has to be
static float coin_jump; ///< how much the coin jumps
static float sleep_shown = 1; ///< the bar of his sleep, which does the same
static float banner; ///< seconds that the sign of a wave is still seen
static int met; ///< the noises that have already been seen, one for each bit
static int test_place; ///< for tests: a place
static int test_kind; ///< for tests: a guard
static int test_trade = 1; ///< for tests: a trade
static int test_x; ///< for tests: where a cat goes
static int test_y; ///< the same, downwards
static Rect marker[2]; ///< where each way in is called from

/** @brief What goes up when somebody is put, or leaves. */
static const ParticleKind DUST = {.spread = 2 * PI,
    .speed_low = 40,
    .speed_high = 150,
    .drag = .93f,
    .life_low = .25f,
    .life_high = .55f,
    .size_from = 13,
    .size_to = 3,
    .from = {255, 246, 224, 255},
    .to = {255, 246, 224, 0}};
/** @brief Water. */
static const ParticleKind DROPS = {.spread = 2 * PI,
    .speed_low = 70,
    .speed_high = 230,
    .gravity = 420,
    .drag = .5f,
    .life_low = .25f,
    .life_high = .55f,
    .size_from = 8,
    .size_to = 3,
    .from = {79, 169, 220, 255},
    .to = {190, 232, 255, 40}};
/** @brief Foam. */
static const ParticleKind FOAM = {.spread = 2 * PI,
    .speed_low = 30,
    .speed_high = 190,
    .gravity = -40,
    .drag = .9f,
    .life_low = .4f,
    .life_high = .9f,
    .size_from = 6,
    .size_to = 15,
    .from = {255, 255, 255, 230},
    .to = {214, 240, 255, 0}};
/** @brief Wind. */
static const ParticleKind WIND = {.angle = 0,
    .spread = 2 * PI,
    .speed_low = 180,
    .speed_high = 380,
    .drag = .9f,
    .life_low = .2f,
    .life_high = .45f,
    .size_from = 5,
    .size_to = 2,
    .from = {255, 255, 255, 220},
    .to = {255, 255, 255, 0}};

/** @brief Somebody is quiet: what is left of them is the joke. */
static void quiet_now(Vec2 at, int which, Noise kind, bool bought) {
    for (int i = 0; i < MOST_GONE; i++) {
        if (!art_gone[i].here) {
            art_gone[i] = (Gone){.here = true, .bought = bought, .kind = kind, .which = which, .at = at};
            break;
        }
    }
    particles_throw(&DUST, at.x, at.y - 10, kind == MELONS ? 18 : 7);
}

/** @brief What happens is heard and seen. */
static void told(Did what, Vec2 where, int which, int more) {
    switch (what) {
        case DID_THROW:
            sound_play(S_THROW, .3f, 1);
            break;
        case DID_HIT:
            sound_play(S_SLAP, .3f, 1);
            break;
        case DID_POT:
            sound_play(S_POT, .55f, 1);
            particles_throw(&WIND, where.x, where.y - 46, 8);
            break;
        case DID_STOP:
            sound_play(S_HUSH, .42f, more == MELONS || more == MUSICIAN ? .6f : 1);
            sound_play(S_COIN, .16f, 1);
            coin_jump = 1;
            quiet_now(where, now.noises[which].which, (Noise)more, false);
            break;
        case DID_BUY:
            sound_play(S_COIN, .6f, .8f);
            quiet_now(where, 0, MELONS, true);
            break;
        case DID_WET: {
            const Place *p = &now.places[which];
            sound_play(S_SPLASH, p->step == 2 ? .1f : .24f, p->step == 2 ? 1.5f : 1);
            if (p->step == 2) {
                sound_play(S_SPLASH, p->step == 2 ? .12f : .25f, p->step == 2 ? 1.5f : 1);
                particles_throw(&DROPS, now.noises[more].at.x, now.noises[more].at.y - 14, 6);
            } else {
                particles_throw(p->step == 3 ? &FOAM : &DROPS, where.x, where.y - 52, p->step == 3 ? 14 : 16);
            }
            break;
        }
        case DID_CHAT:
            sound_play(S_CHAT, .4f, 1);
            break;
        case DID_STROKE:
            sound_play(S_MEOW, .22f, 1.35f);
            break;
        case DID_EAT:
            sound_play(S_SLAP, .25f, 1.7f);
            break;
        case DID_WAKE:
            art_jolt = 1;
            screen_effects.shake = more == MUSICIAN || more == MELONS ? 9.f : 4.f;
            sound_play(S_WAKE, .8f, more == MOSQUITO ? 1.3f : 1);
            particles_throw(&DUST, where.x, where.y - 20, 8);
            break;
        case DID_HUSH:
            particles_throw(&DUST, where.x, where.y - 20, 6);
            break;
        case DID_WAVE:
            banner = 2.4f;
            sound_play(S_HORN, .4f, which == WAVES ? .7f : 1);
            door_note(which == WAVES ? "the band is coming" : "a wave");
            break;
        case DID_CAT:
            sound_play(S_MEOW, .5f, 1);
            particles_throw(&DUST, where.x, where.y, 8);
            break;
        case DID_BELLS:
            sound_play(S_BELLS, .8f, 1);
            screen_effects.shake = 5;
            break;
        case DID_GUST:
            sound_play(S_GUST, .5f, 1);
            particles_throw(&WIND, where.x, where.y - 60, 22);
            break;
        case DID_END:
            open_place = -1;
            aiming = false;
            sound_play(which == ON_WOKEN ? S_LOSE : S_WIN, .7f, 1);
            sound_play(S_TILES, .5f, 1);
            door_note(which == ON_WOKEN ? "he woke up" : which == ON_COOL ? "the air is on" : "it is five");
            ui_select(B_AGAIN);
            break;
    }
}

/** @brief A new game: the mural falls, and the village is behind it. */
static void begin(void) {
    falls_from = now.stage;
    siesta_begin();
    open_place = -1;
    falling = 0;
    fast = 1;
    paused = aiming = false;
    art_jolt = 0;
    sleep_shown = 1;
    coins_shown = (float)now.coins;
    SDL_zeroa(art_gone);
    particles_clear();
    ui_select(B_PLACE + 1);
    sound_play(S_TILES, .6f, 1);
}

/** @brief For tests: builds. */
static void test_build(void) {
    door_note(siesta_build(test_place, (Guard)test_kind) ? "built" : "not built");
}

/** @brief For tests: improves. */
static void test_improve(void) {
    door_note(siesta_improve(test_place, test_trade) ? "better" : "no better");
}

/** @brief For tests: leaves a cat. */
static void test_cat(void) {
    siesta_cat((Vec2){(float)test_x, (float)test_y});
}

/** @brief For tests: rings the bells. */
static void test_bells(void) {
    siesta_bells();
}

/** @brief For tests: buys the cold air. */
static void test_cool(void) {
    siesta_cool();
}

/** @brief For tests: the tiles have already fallen. */
static void skip_fall(void) {
    falling = FALL_S;
}

/** @brief Once, when everything is open. */
static void start(void) {
    rules_tell = told;
    ui_hover_sound = S_HOVER;
    ui_style = ui_style_from(art_color(WHITE), art_color(DARK), art_color(RED), art_color(YELLOW));
    ui_style.size = 24;
    siesta_begin();
    now.stage = ON_TITLE;
    door_whole("coins", &now.coins);
    door_whole("sleep", &now.sleep);
    door_whole("wave", &now.wave);
    door_whole("stage", (int *)&now.stage);
    door_whole("stars", &now.stars);
    door_whole("stopped", &now.stopped);
    door_number("until_next", &now.until_next);
    door_number("cat_in", &now.cat_in);
    door_number("bells_in", &now.bells_in);
    door_number("played", &now.played);
    door_whole("place", &test_place);
    door_whole("kind", &test_kind);
    door_whole("trade", &test_trade);
    door_whole("x", &test_x);
    door_whole("y", &test_y);
    door_action("begin", begin);
    door_action("build", test_build);
    door_action("improve", test_improve);
    door_action("call", siesta_call);
    door_action("cat", test_cat);
    door_action("bells", test_bells);
    door_action("cool", test_cool);
    door_action("skip", skip_fall);
    ui_select(B_PLAY);
}

/** @brief A round button. */
static void disc(float x, float y, float r, Color back, bool looked) {
    draw_circle(x + 1, y + 4, r + 4, color_fade(art_color(DARK), .35f));
    draw_circle(x, y, r + 3.5f, art_color(DARK));
    draw_circle(x, y, r, looked ? art_color(YELLOW) : back);
}

/** @brief A price on its label. */
static void price(float x, float y, int coins, bool enough) {
    char says[16];
    SDL_snprintf(says, sizeof says, "%d", coins);
    float w = text_width(FONT_BOLD, 20, 0, says) + 36;
    draw_rect(x - w / 2 - 3, y - 15, w + 6, 30, 11, art_color(DARK));
    draw_rect(
        x - w / 2, y - 12, w, 24, 8, enough ? art_color(WHITE) : color_mix(art_color(RED), art_color(WHITE), .55f));
    art_coin(x - w / 2 + 14, y, 6.5f);
    text_draw(FONT_BOLD, 20, 0, x - w / 2 + 26, y + 1, ALIGN_LEFT, art_color(DARK), says);
}

/** @brief Part of a disc that is still dark: how much is left until it can be used. */
static void left_of_it(float x, float y, float r, float part) {
    Vec2 p[3] = {{x, y}};
    int pieces = (int)(part * 40) + (part > 0);
    for (int i = 0; i < pieces; i++) {
        float a = -PI / 2 + 2 * PI * (float)i / 40, b = -PI / 2 + 2 * PI * (float)(i + 1) / 40 + .01f;
        p[1] = (Vec2){x + SDL_cosf(a) * r, y + SDL_sinf(a) * r};
        p[2] = (Vec2){x + SDL_cosf(b) * r, y + SDL_sinf(b) * r};
        draw_polygon(p, 3, color_fade(art_color(DARK), .55f));
    }
}

/** @brief Two lines at the bottom: what it is called, and what it does. */
static void explain(const char *name, const char *what) {
    float w = SDL_max(text_width(FONT_BOLD, 25, 0, name), text_width(FONT_REGULAR, 21, 0, what)) + 56, x = 640 - w / 2;
    draw_rect(x - 4, 634, w + 8, 76, 18, art_color(DARK));
    draw_rect(x, 638, w, 68, 15, art_color(WHITE));
    text_draw(FONT_BOLD, 25, 0, 640, 657, ALIGN_CENTER, art_color(RED), name);
    text_draw(FONT_REGULAR, 21, 0, 640, 687, ALIGN_CENTER, art_color(DARK), what);
}

/** @brief Closes the choices. What is selected goes back to its place, or the arrows would be lost. */
static void close_ring(void) {
    ui_select(B_PLACE + open_place);
    open_place = -1;
}

/** @brief What something does: in assets/lang it has the same name, and _is. */
static const char *is(const char *name) { // what something does is in its name with _is
    char key[48];
    SDL_snprintf(key, sizeof key, "%s_is", name);
    return text_get(key);
}

/** @brief How far somebody gets. */
static void draw_range(Vec2 at, float reach) {
    draw_circle(at.x, at.y, reach, color_fade(art_color(WHITE), .16f));
    draw_ring(at.x, at.y, reach, 6, color_fade(art_color(DARK), .5f));
    draw_ring(at.x, at.y, reach - .5f, 3, art_color(WHITE));
}

/** @brief How far the choices have come out. */
static float ring_far(void) {
    float open = SDL_min(since_open / .12f, 1);
    return RING * open * (1.25f - .25f * open);
}

/** @brief One of the choices around a place. */
static bool choice(int which, Vec2 middle, float angle, const char *name, int cost, bool *looked) {
    float far = ring_far(), x = middle.x + SDL_cosf(angle) * far, y = middle.y + SDL_sinf(angle) * far;
    float hot, press;
    bool pressed = ui_area(B_RING + which, (Rect){x - 38, y - 38, 76, 90}, &hot, &press);
    ui_name(B_RING + which, name);
    *looked = hot > .5f;
    disc(x, y - 3 * hot, 36 + 3 * hot - 3 * press, art_color(WHITE), hot > .5f);
    (void)cost;
    return pressed && since_open > .05f;
}

/** @brief The choices of the place that is open. */
static void ring(void) {
    Place *p = &now.places[open_place];
    Vec2 at = SPOTS[open_place], middle = {SDL_clamp(at.x, 150, 1130), SDL_clamp(at.y - 26, 168, 510)};
    bool looked;
    static const float ROUND[] = {-PI * .75f, -PI * .25f, PI * .75f, PI * .25f};
    if (!p->here) {
        for (int i = 0; i < GUARDS; i++) {
            bool enough = now.coins >= STEPS[i][0].price,
                 pressed = choice(i, middle, ROUND[i], text_get(NAMES[i]), 0, &looked);
            float x = middle.x + SDL_cosf(ROUND[i]) * ring_far(), y = middle.y + SDL_sinf(ROUND[i]) * ring_far();
            art_guard_icon(
                (Guard)i, 0, x, y + (i == FAN ? 24 : 23), i == CHAIRS ? .46f : .55f, looked ? input.time : .4f);
            price(x, y + 42, STEPS[i][0].price, enough);
            ring_shown = looked ? i : ring_shown;
            if (pressed && siesta_build(open_place, (Guard)i)) {
                sound_play(S_BUILD, .6f, 1);
                particles_throw(&DUST, at.x, at.y, 14);
                close_ring();
                return;
            }
            if (pressed) {
                sound_play(S_NO, .5f, 1);
            }
        }
        explain(text_get(NAMES[ring_shown]), is(NAMES[ring_shown]));
        return;
    }
    int ways = p->step == 0 ? 1 : p->step == 1 ? 2 : 0;
    const char *name = text_get(p->step < 2 ? NAMES[p->kind] : TRADES[p->kind][p->step - 2]),
               *what = is(p->step < 2 ? NAMES[p->kind] : TRADES[p->kind][p->step - 2]);
    for (int i = 0; i < ways; i++) {
        float angle = ways == 1 ? -PI / 2 : i ? -PI * .22f : -PI * .78f;
        int cost = siesta_cost(open_place, i + 1), next = p->step == 0 ? 1 : 2 + i;
        bool pressed = choice(i, middle, angle, text_get(ways == 1 ? "better" : TRADES[p->kind][i]), 0, &looked);
        float x = middle.x + SDL_cosf(angle) * ring_far(), y = middle.y + SDL_sinf(angle) * ring_far();
        art_guard_icon(p->kind, next, x, y + 23, p->kind == CHAIRS ? .46f : .52f, looked ? input.time : .4f);
        price(x, y + 42, cost, now.coins >= cost);
        if (looked) {
            name = text_get(ways == 1 ? "better" : TRADES[p->kind][i]);
            what = ways == 1 ? text_get("better_is") : is(TRADES[p->kind][i]);
        }
        if (pressed && siesta_improve(open_place, i + 1)) {
            sound_play(S_BUILD, .6f, 1.25f);
            particles_throw(&DUST, at.x, at.y - 30, 18);
            close_ring();
            return;
        }
        if (pressed) {
            sound_play(S_NO, .5f, 1);
        }
    }
    bool pressed = choice(3, middle, PI / 2, text_get("goodbye"), 0, &looked);
    float x = middle.x, y = middle.y + ring_far();
    draw_line(x - 11, y - 14, x + 11, y + 8, 7, art_color(RED));
    draw_line(x + 11, y - 14, x - 11, y + 8, 7, art_color(RED));
    price(x, y + 42, siesta_back(open_place), true);
    if (looked) {
        name = text_get("goodbye");
        what = text_get(now.wave == 0 ? "goodbye_all" : "goodbye_is");
    }
    if (pressed) {
        siesta_sell(open_place);
        sound_play(S_COIN, .5f, .7f);
        particles_throw(&DUST, at.x, at.y - 10, 14);
        close_ring();
        return;
    }
    explain(name, what);
}

/** @brief Is there nothing open on top? */
static bool free_hands(void) {
    return open_place < 0 && !paused && !aiming && falling >= FALL_S;
}

/** @brief The places, as buttons. */
static void places(void) {
    hovered = -1;
    for (int i = 0; i < PLACES && free_hands(); i++) {
        float hot;
        bool here = now.places[i].here;
        if (ui_area(
                B_PLACE + i, (Rect){SPOTS[i].x - 42, SPOTS[i].y - (here ? 84 : 54), 84, here ? 104 : 76}, &hot, NULL)) {
            open_place = i;
            since_open = 0;
            ring_shown = 0;
            sound_play(S_PRESS, .5f, 1.2f);
            ui_select(B_RING);
        }
        ui_name(B_PLACE + i, here ? text_get(NAMES[now.places[i].kind]) : "+");
        hovered = hot > .5f ? i : hovered;
    }
    int looked = open_place >= 0 ? open_place : hovered;
    if (looked >= 0 && (open_place >= 0 || now.places[looked].here)) {
        const Place *p = &now.places[looked];
        draw_range(SPOTS[looked], p->here ? STEPS[p->kind][p->step].reach : STEPS[ring_shown][0].reach);
    }
}

/** @brief Who comes next, and from where: a horn at each way in. Pressing it calls them. */
static void markers(void) {
    for (int w = 0; w < 2; w++) {
        bool any = false;
        for (int k = 0; k < NOISES && siesta_can_call(); k++) {
            any = any || wave_count(now.wave, (Noise)k, w);
        }
        if (!any) {
            continue;
        }
        float x = w ? view_area.x + view_area.w - 52 : view_area.x + 52, y = w ? 226 : 178, hot = 0,
              beat = now.until_next > 0 && now.until_next < 5 && !settings.calm
                         ? SDL_fabsf(SDL_sinf(input.time * 6)) * 4
                         : 0;
        marker[w] = (Rect){x - 36, y - 36, 72, 72};
        bool pressed = free_hands() && ui_area(B_LEFT + w, marker[w], &hot, NULL);
        if (free_hands()) {
            ui_name(B_LEFT + w, text_get("call"));
        }
        disc(x, y, 30 + beat + 2 * hot, art_color(RED), hot > .5f);
        float s = w ? -1.f : 1.f;
        draw_polygon((Vec2[]){{x - s * 13, y - 6}, {x - s * 13, y + 6}, {x + s * 11, y + 15}, {x + s * 11, y - 15}}, 4,
            art_color(WHITE));
        draw_ellipse(x + s * 11, y, 4.5f, 15, art_color(YELLOW));
        if (now.until_next > 0) {
            left_of_it(x, y, 30 + beat + 2 * hot, 1 - now.until_next / WAIT_S);
            char says[8];
            SDL_snprintf(says, sizeof says, "+%d", (int)now.until_next);
            art_words(22, x, y + 42, ALIGN_CENTER, art_color(WHITE), says);
        }
        float at = x + s * 52;
        for (int k = 0; k < NOISES; k++) {
            int count = wave_count(now.wave, (Noise)k, w);
            if (!count) {
                continue;
            }
            static const float GROW[] = {.74f, .62f, .85f, .58f, .42f, .56f, .46f};
            char says[8];
            SDL_snprintf(says, sizeof says, "%d", count);
            art_noise_icon((Noise)k, at + (k == MOSQUITO ? 0 : -2), y + 15, GROW[k], settings.calm ? 0 : input.time);
            art_words(21, at + 13, y + 20, ALIGN_LEFT, art_color(WHITE), says);
            at += s * (k == MELONS ? 72 : 54);
        }
        if (pressed) {
            siesta_call();
            sound_play(S_COIN, .5f, 1.2f);
        }
    }
}

/** @brief A help: a round button that fills up. True if it has been pressed when it was ready. */
static bool help(int id, float x, float y, const char *name, float left, float all, float *hot) {
    *hot = 0;
    bool pressed = free_hands() && ui_area(id, (Rect){x - 40, y - 40, 80, 80}, hot, NULL);
    if (free_hands()) {
        ui_name(id, name);
    }
    bool ready = left <= 0;
    float beat = ready && !settings.calm ? SDL_sinf(input.time * 4) * 1.2f : 0;
    disc(x, y, 35 + beat + 2 * *hot, ready ? art_color(WHITE) : art_color(GREY), *hot > .5f && ready);
    (void)all;
    return pressed && ready;
}

/** @brief The cat and the bells. */
static void helps(void) {
    float x = safe_area.x + 58, y = 720 - 58, hot;
    bool cat = help(B_CAT, x, y, text_get("cat"), now.cat_in, CAT_RESTS_S, &hot);
    art_cat_icon(x - 1, y + 24, .78f, input.time);
    left_of_it(x, y, 35, now.cat_in / CAT_RESTS_S);
    if (hot > .5f) {
        explain(text_get("cat"), text_get("cat_is"));
    }
    bool bells = help(B_BELLS, x + 88, y, text_get("bells"), now.bells_in, BELLS_REST_S, &hot);
    art_bell(x + 88, y - 9, .88f, now.bells > 0 ? SDL_sinf(input.time * 14) * .5f : 0);
    left_of_it(x + 88, y, 35, now.bells_in / BELLS_REST_S);
    if (hot > .5f) {
        explain(text_get("bells"), text_get("bells_is"));
    }
    if (cat && input.using_keys) { // without a mouse, it goes to whoever is nearest to the bed
        int best = -1;
        for (int i = 0; i < MOST; i++) {
            const Someone *s = &now.noises[i];
            best = s->here && s->kind != MOSQUITO &&
                           (best < 0 ||
                               way_length(s->way) - s->far < way_length(now.noises[best].way) - now.noises[best].far)
                       ? i
                       : best;
        }
        if (best >= 0) {
            siesta_cat(way_at(now.noises[best].way, now.noises[best].far + 50));
        }
    } else if (cat) {
        aiming = true;
        since_aim = 0;
        sound_play(S_PRESS, .5f, 1.3f);
    }
    if (bells) {
        siesta_bells();
    }
}

/** @brief Where the cat is going to be left. */
static void aim_cat(void) {
    int w = 0;
    float off, far = way_nearest(input.mouse, &w, &off);
    Vec2 at = way_at(w, far);
    draw_ellipse(at.x, at.y + 4, 46, 24, color_fade(art_color(WHITE), .5f));
    draw_ring(at.x, at.y + 4, 30 + (settings.calm ? 0 : SDL_sinf(input.time * 6) * 3), 4, art_color(WHITE));
    art_cat_icon(at.x, at.y + 4, 1, input.time);
    explain(text_get("cat"), text_get("cat_where"));
    since_aim += input.dt;
    if (since_aim < .1f) {
        return;
    }
    if (input.click && off < 90) {
        siesta_cat(at);
        aiming = false;
        ui_select(B_CAT);
    } else if (input.click || input.back || input.right_click) {
        aiming = false;
        ui_select(B_CAT);
    }
}

/** @brief Whoever sells melons can be paid to leave. */
static void vans(void) { // he can be paid to leave
    for (int i = 0; i < MOST; i++) {
        const Someone *s = &now.noises[i];
        if (!s->here || s->kind != MELONS || s->at.x < 30 || s->at.x > 1250 || !free_hands()) {
            continue;
        }
        float hot;
        bool pressed = ui_area(B_VAN + i, (Rect){s->at.x - 66, s->at.y - 70, 132, 86}, &hot, NULL);
        ui_name(B_VAN + i, text_get("buy"));
        float y = s->at.y + 34;
        char says[32];
        SDL_snprintf(says, sizeof says, "%s %d", text_get("buy"), MELON_PRICE);
        float w = text_width(FONT_BOLD, 20, 0, says) + 50,
              x = SDL_clamp(s->at.x, view_area.x + w / 2 + 8, view_area.x + view_area.w - w / 2 - 8);
        draw_rect(x - w / 2 - 4 - 2 * hot, y - 19 - 2 * hot, w + 8 + 4 * hot, 40 + 4 * hot, 14, art_color(DARK));
        draw_rect(x - w / 2, y - 15, w, 32, 11, hot > .5f ? art_color(YELLOW) : art_color(LEAF_LIGHT));
        text_draw(FONT_BOLD, 20, 0, x - w / 2 + 14, y + 2, ALIGN_LEFT, art_color(DARK), says);
        art_coin(x + w / 2 - 18, y + 1, 7.5f);
        if (pressed && !siesta_melon(i)) {
            sound_play(S_NO, .5f, 1);
        }
    }
}

/** @brief What is behind a number. */
static void pill(float x, float y, float w, float h) {
    draw_rect(x - 3, y - 3, w + 6, h + 7, h / 2 + 3, art_color(DARK));
    draw_rect(x, y, w, h, h / 2, art_color(WHITE));
}

/** @brief The coins, the wave, the speed, and what is being saved for. */
static void top(float dt) {
    float x = safe_area.x + 18;
    char says[24];
    coin_jump = SDL_max(coin_jump - dt * 6, 0);
    pill(x, 16, 136, 44);
    art_coin(x + 24, 38, 13 + 3 * coin_jump);
    SDL_snprintf(says, sizeof says, "%d", count_to(&coins_shown, now.coins, dt));
    text_draw(FONT_BOLD, 28, 0, x + 46, 39, ALIGN_LEFT, art_color(DARK), says);
    pill(x + 152, 16, 142, 44);
    draw_ellipse(x + 178, 38, 7, 12, art_color(YELLOW)); // a horn
    draw_polygon((Vec2[]){{x + 162, 34}, {x + 162, 42}, {x + 178, 49}, {x + 178, 27}}, 4, art_color(RED));
    SDL_snprintf(says, sizeof says, "%d/%d", now.wave, WAVES);
    text_draw(FONT_BOLD, 26, 0, x + 194, 39, ALIGN_LEFT, art_color(DARK), says);
    float right = view_area.x + view_area.w - 18, hot = 0;
    if (free_hands() && ui_area(B_PAUSE, (Rect){right - 50, 12, 52, 52}, &hot, NULL)) {
        paused = true;
        ui_select(B_AGAIN);
    }
    if (free_hands()) {
        ui_name(B_PAUSE, text_get("pause"));
    }
    disc(right - 24, 38, 22, art_color(WHITE), hot > .5f);
    draw_rect(right - 32, 28, 6, 20, 2, art_color(DARK));
    draw_rect(right - 22, 28, 6, 20, 2, art_color(DARK));
    hot = 0;
    if (free_hands() && ui_area(B_FAST, (Rect){right - 108, 12, 52, 52}, &hot, NULL)) {
        fast = fast == 1 ? 2 : fast == 2 ? 3 : 1;
        sound_play(S_PRESS, .5f, 1 + .2f * (float)fast);
    }
    if (free_hands()) {
        ui_name(B_FAST, text_get("faster"));
    }
    disc(right - 82, 38, 22, fast > 1 ? art_color(LEAF_LIGHT) : art_color(WHITE), hot > .5f);
    for (int i = 0; i < fast; i++) {
        float a = right - 82 + ((float)i - (float)(fast - 1) / 2) * 9 - 5;
        draw_polygon((Vec2[]){{a, 29}, {a + 12, 38}, {a, 47}}, 3, art_color(DARK));
    }
    // what is being saved for: it fills up with cold air
    float cx = view_area.x + view_area.w - 62, cy = 720 - 62, part = SDL_min((float)now.coins / COOL_PRICE, 1);
    bool enough = now.coins >= COOL_PRICE;
    hot = 0;
    bool pressed = free_hands() && ui_area(B_COOL, (Rect){cx - 44, cy - 44, 88, 100}, &hot, NULL);
    if (free_hands()) {
        ui_name(B_COOL, text_get("cool"));
    }
    float beat = enough && !settings.calm ? SDL_fabsf(SDL_sinf(input.time * 5)) * 5 : 0;
    disc(cx, cy, 38 + beat, art_color(WHITE), hot > .5f);
    if (part > .02f) {
        clip_begin(cx - 50, cy + 38 - 76 * part, 100, 76 * part + 8);
        draw_circle(cx, cy, 38 + beat, color_hex(0x9AD3EF));
        clip_end();
    }
    for (int k = 0; k < 3; k++) { // a flake
        float a = (float)k * PI / 3 + PI / 6, c = SDL_cosf(a), s = SDL_sinf(a);
        draw_line(cx - c * 21, cy - 5 - s * 21, cx + c * 21, cy - 5 + s * 21, 5, art_color(BLUE));
        for (int e = -1; e <= 1; e += 2) {
            for (int q = -1; q <= 1; q += 2) {
                float b = a + (float)q * .6f;
                draw_line(cx + c * 12 * (float)e, cy - 5 + s * 12 * (float)e,
                    cx + (c * 12 + SDL_cosf(b) * 9) * (float)e, cy - 5 + (s * 12 + SDL_sinf(b) * 9) * (float)e, 4,
                    art_color(BLUE));
            }
        }
    }
    price(cx, cy + 36, COOL_PRICE, enough);
    if (hot > .5f) {
        explain(text_get("cool"), text_get("cool_is"));
    }
    if (pressed && !siesta_cool()) {
        sound_play(S_NO, .5f, 1);
    }
}

/** @brief How much of his sleep is left. */
static void sleep_bar(float dt) {
    sleep_shown += ((float)now.sleep / 100 - sleep_shown) * SDL_min(dt * 5, 1);
    float x = 578, y = 498, w = 164;
    bool low = now.sleep <= 35;
    draw_rect(x - 4, y - 4, w + 8, 26, 13, art_color(DARK));
    draw_rect(x, y, w, 18, 9, color_mix(art_color(WHITE), art_color(GREY), .5f));
    if (sleep_shown > .03f) {
        draw_rect(x, y, w * sleep_shown, 18, 9, low ? art_color(RED) : art_color(BLUE));
        draw_rect(x + 7, y + 3, SDL_max(w * sleep_shown - 14, 1), 4, 2, color_fade(art_color(WHITE), .5f));
    }
    art_words(25, x - 6, y + 9, ALIGN_CENTER, low ? art_color(RED) : art_color(WHITE), low ? "!" : "Z");
}

/** @brief Who comes for the first time, and what they are like. */
static void banner_of_wave(float dt) {
    banner -= dt;
    if (banner <= 0 || !now.wave) {
        return;
    }
    Noise first = KID; // the one that had not been seen is the one that is told
    bool is_new = false;
    for (int k = 0; k < NOISES; k++) {
        if (wave_count(now.wave - 1, (Noise)k, -1) && !(met & (1 << k))) {
            first = (Noise)k;
            is_new = true;
        }
    }
    float in = SDL_min((2.4f - banner) / .25f, 1), out = SDL_min(banner / .25f, 1),
          y = 104 - 130 * (1 - in * (2 - in)) - 130 * (1 - out);
    if (!is_new) {
        return;
    }
    const char *name = text_get(WHO[first]), *what = is(WHO[first]);
    float w = SDL_max(text_width(FONT_BOLD, 28, 0, name), text_width(FONT_REGULAR, 21, 0, what)) + 150, x = 640 - w / 2;
    draw_rect(x - 4, y - 42, w + 8, 88, 20, art_color(DARK));
    draw_rect(x, y - 38, w, 80, 17, art_color(YELLOW));
    art_noise_icon(first, x + 56, y + 32, first == MELONS ? .62f : first == MUSICIAN ? .68f : .95f, input.time);
    text_draw(FONT_BOLD, 28, 0, x + 112, y - 14, ALIGN_LEFT, art_color(DARK), name);
    text_draw(FONT_REGULAR, 21, 0, x + 112, y + 18, ALIGN_LEFT, art_color(DARK), what);
    if (banner - dt <= 0) {
        for (int k = 0; k < NOISES; k++) {
            met |= wave_count(now.wave - 1, (Noise)k, -1) ? 1 << k : 0;
        }
    }
}

/** @brief A mural, painted on its tiles; they fall one by one, from 0, all in their place, to 1. */
static void mural(Stage stage, float gone, float since) {
    layer_begin(1280, 720);
    art_mural(stage, now.stars, since, input.time);
    Image drawn = layer_end();
    layer_begin(1280, 720);
    image_draw_as(drawn, (Rect){0, 0, 1280, 720}, (ImageStyle){.effect = EFFECT_OWN, .amount = 1});
    Image painted = layer_end();
    if (gone <= 0) {
        draw_rect(view_area.x, view_area.y, view_area.w, view_area.h, 0, color_hex(0xB8B09E));
        for (float y = SDL_floorf(view_area.y / 80) * 80; y < view_area.y + view_area.h;
            y += 80) { // the rest of the wall, plain
            for (float x = SDL_floorf(view_area.x / 80) * 80; x < view_area.x + view_area.w; x += 80) {
                float tone = SDL_sinf(x * 1.3f + y * 2.1f) * .5f + .5f;
                draw_rect(x + 1, y + 1, 78, 78, 1, color_mix(color_hex(0xF4F4EE), color_hex(0xE6E8E6), tone));
            }
        }
        image_draw(painted, (Rect){0, 0, 1280, 720});
        return;
    }
    for (int j = 0; j < 9; j++) {
        for (int i = 0; i < 16; i++) {
            float wait = (float)((i * 7 + j * 13) % 23) / 23 * .35f + (float)(8 - j) * .045f,
                  t = SDL_clamp((gone - wait) / .32f, 0, 1);
            if (t >= 1) {
                continue;
            }
            float grow = settings.calm ? 1 : 1 - t * .5f;
            Rect to = {(float)i * 80 + 40 * (1 - grow),
                (float)j * 80 + (settings.calm ? 0 : t * t * 260) + 40 * (1 - grow), 80 * grow, 80 * grow};
            image_draw_part(painted, (Rect){(float)i * 80, (float)j * 80, 80, 80}, to,
                (ImageStyle){.opacity = 1 - t * t, .tilt_x = settings.calm ? 0 : t * (i % 2 ? .9f : -.9f)});
        }
    }
}

/** @brief A button over a mural: a plaque of glazed clay. */
static bool plaque(int id, Rect r, const char *text, bool main) {
    float hot, press;
    bool pressed = ui_area(id, r, &hot, &press);
    ui_name(id, text);
    float grow = 1 + .04f * hot - .05f * press, size = main ? 36 : 27;
    Color blue = color_hex(0x1D3F8F), face = main ? color_hex(0xF2B233) : color_hex(0xF6F5EE);
    transform_push();
    transform_move(r.x + r.w / 2, r.y + r.h / 2);
    transform_scale(grow, grow);
    draw_rect(-r.w / 2 + 2, -r.h / 2 + 6, r.w, r.h, 9, color_fade(blue, .45f));
    draw_rect(-r.w / 2, -r.h / 2, r.w, r.h, 9, blue);
    draw_rect(-r.w / 2 + 4, -r.h / 2 + 4, r.w - 8, r.h - 8, 6, hot > .5f ? color_mix(face, COLOR_WHITE, .35f) : face);
    draw_rect(-r.w / 2 + 9, -r.h / 2 + 9, r.w - 18, 2.5f, 1, color_fade(COLOR_WHITE, .7f));
    for (int k = -1; k <= 1; k += 2) { // a flower at each side
        float x = (float)k * (r.w / 2 - 27);
        for (int q = 0; q < 4; q++) {
            float a = (float)q * PI / 2 + PI / 4;
            draw_circle(x + SDL_cosf(a) * 6, SDL_sinf(a) * 6, 4.6f, blue);
        }
        draw_circle(x, 0, 3.4f, face);
    }
    while (size > 18 && text_width(FONT_BOLD, size, 0, text) > r.w - 96) {
        size -= 1;
    }
    text_draw(FONT_BOLD, size, 0, 0, 1, ALIGN_CENTER, blue, text);
    transform_pop();
    if (pressed) {
        sound_play(S_PRESS, .6f, 1);
    }
    return pressed;
}

/** @brief The first screen. */
static void title(void) {
    art_ready();
    mural(ON_TITLE, 0, 9);
    if (plaque(B_PLAY, (Rect){128, 306, 330, 86}, text_get("play"), true)) {
        begin();
    }
    if (plaque(B_OPTIONS, (Rect){128, 412, 330, 64}, text_get("options"), false)) {
        options = true;
    }
}

/** @brief The last one. */
static void ending(float dt) {
    now.since_stage += dt;
    float t = now.since_stage;
    if (t < FALL_S) { // the tiles come up, and cover the village
        mural(now.stage, FALL_S - t, 0);
        return;
    }
    mural(now.stage, 0, t);
    int minutes = (int)(120 * SDL_max((float)(now.wave - 1) / WAVES, 0));
    char clock[16], says[160];
    SDL_snprintf(clock, sizeof clock, "%d:%02d", 3 + minutes / 60, minutes % 60);
    SDL_snprintf(says, sizeof says,
        text_get(now.stage == ON_WOKEN  ? "woken_is"
                 : now.stage == ON_FIVE ? "five_is"
                                        : "cooled_is"),
        clock);
    text_block(FONT_BOLD, 27, 128, 218, 470, ALIGN_LEFT, color_hex(0x1D3F8F), says, -1);
    if (t > FALL_S + .5f) {
        if (plaque(B_AGAIN, (Rect){128, 412, 330, 84}, text_get("again"), true)) {
            begin();
        }
        if (plaque(B_HOME, (Rect){128, 514, 330, 64}, text_get("home"), false)) {
            now.stage = ON_TITLE;
            ui_select(B_PLAY);
        }
    }
}

/** @brief The claps come in with the trouble and go little by little; in the last wave, each musician who is left is still heard. */
static void music(float dt) {
    static float trouble, piping;
    int out = 0, playing = 0;
    bool grinds = false;
    for (int i = 0; i < MOST; i++) {
        const Someone *s = &now.noises[i];
        out += s->here;
        playing |= s->here && s->kind == MUSICIAN ? 1 << s->which % MUSICIANS : 0;
        grinds = grinds || (s->here && s->kind == GRINDER && s->held <= 0);
    }
    bool band = now.stage == ON_PLAY && now.wave == WAVES &&
                (playing || now.out < MUSICIANS); // without any, the guitar is back
    trouble = now.stage != ON_PLAY ? 0 : out > 5 ? 1 : SDL_max(trouble - dt / 5, 0);
    music_play(band ? SONG_BAND : SONG_QUIET);
    for (int i = 0; i < MUSICIANS && band; i++) {
        music_part(PLAYS[i], playing & 1 << i || now.out < MUSICIANS ? 1 : 0);
    }
    if (!band) {
        music_part(9, trouble);
    }
    music_lower(paused || now.bells > 0);
    sound_stay(S_CICADAS, 0, 640, 360, now.stage == ON_PLAY && now.bells <= 0 && !paused ? .05f : .02f, 1);
    piping -= dt;
    if (grinds && piping <= 0 && !paused) {
        sound_play(S_PIPES, .3f, 1);
        piping = 4.5f;
    }
}

/** @brief The game. */
static void play(float dt) {
    if (falling >= FALL_S && (input.pause || (input.back && open_place < 0 && !aiming))) {
        paused = !paused;
        ui_select(paused ? B_AGAIN : B_PLACE);
    } else if (open_place >= 0 && since_open > .15f &&
               (input.back || input.right_click ||
                   (input.click && distance(input.mouse, SPOTS[open_place]) > RING + 62))) {
        close_ring();
    }
    if (falling <= 0 && !art_ready()) { // the tiles wait until there is something behind them
        mural(falls_from == ON_PLAY ? ON_TITLE : falls_from, 0, 9);
        return;
    }
    since_open += input.dt;
    falling += dt;
    if (!paused && falling >= FALL_S) {
        bool slow = open_place >= 0 || aiming;
        for (int i = 0; i < (slow ? 1 : fast) && now.stage == ON_PLAY; i++) {
            siesta_step(slow ? dt * SLOWLY : dt);
        }
        particles_update(dt);
        for (int i = 0; i < MOST_GONE; i++) {
            art_gone[i].since += dt * (slow ? .4f : 1);
            art_gone[i].here = art_gone[i].here && art_gone[i].since < .95f;
        }
    }
    art_jolt = SDL_max(art_jolt - dt * 1.3f, 0);
    screen_effects.shake = SDL_max(screen_effects.shake - dt * 26, 0);
    art_ground();
    places();
    art_people(input.time, hovered);
    particles_draw();
    art_over(input.time);
    vans();
    sleep_bar(dt);
    markers();
    top(dt);
    helps();
    banner_of_wave(dt * (open_place >= 0 ? 0 : 1));
    if (now.stage == ON_PLAY && open_place >= 0 && since_open > 0) {
        ring();
    }
    if (aiming) {
        aim_cat();
    }
    if (paused) {
        draw_rect(view_area.x, view_area.y, view_area.w, view_area.h, 0, color_fade(art_color(DARK), .6f));
        if (plaque(B_AGAIN, (Rect){475, 260, 330, 84}, text_get("again"), true)) {
            begin();
        }
        if (plaque(B_HOME, (Rect){475, 364, 330, 64}, text_get("home"), false)) {
            now.stage = ON_TITLE;
            paused = false;
            ui_select(B_PLAY);
        }
    }
    if (falling < FALL_S) {
        mural(falls_from == ON_PLAY ? ON_TITLE : falls_from, SDL_max(falling, .001f), 9);
    }
}

/** @brief Every picture. */
static void frame(void) {
    float dt = SDL_min(input.dt, 1 / 30.f);
    music(dt);
    if (options) {
        mural(ON_TITLE, 0, 9);
        draw_rect(view_area.x, view_area.y, view_area.w, view_area.h, 0, color_fade(color_hex(0x1D3F8F), .7f));
        if (input.back || ui_options(B_SETTINGS, layout_screen(24))) {
            options = false;
            ui_select(B_OPTIONS);
        }
    } else if (now.stage == ON_TITLE) {
        title();
        game_quit = game_quit || input.back;
    } else if (now.stage == ON_PLAY) {
        play(dt);
    } else {
        if (now.since_stage < FALL_S) { // what was there, still, until it is covered
            art_ground();
            art_people(input.time, -1);
            art_over(input.time);
        }
        ending(dt);
    }
}

/** @brief The colour behind everything. */
static Color background(void) {
    return art_color(GROUND);
}

/** @brief What the engine has to know about this game. */
static const Game SIESTA = {.name = "Siesta",
    .id = "dev.cindie.siesta",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"},
        .effects = &own_effects,
        .triangles = 360000},
    .audio = {.sounds = SOUNDS,
        .sound_count = SDL_arraysize(SOUNDS),
        .songs = SONGS,
        .song_count = SDL_arraysize(SONGS),
        .instruments = INSTRUMENTS,
        .instrument_count = SDL_arraysize(INSTRUMENTS)},
    .start = start,
    .frame = frame,
    .background = background};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    return engine_run(&SIESTA, argc, argv);
}
