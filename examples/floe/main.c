/**
 * @file main.c
 * @brief Sumo on a piece of ice that melts, for up to eight, each one with their own phone.
 *
 * The big screen is what everybody looks at; a phone only has a stick, a button and one sentence, which change with what is going on. To try
 * it without a phone, open its address in a browser of this computer, in several tabs, with #1, #2... at its end.
 */
#include "base/settings.h"
#include "base/text.h"
#include "draw/motion.h"
#include "draw/particles.h"
#include "draw/widgets.h"
#include "phones/phones.h"
#include "run/door.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** How many can play. */
#define PLAYERS 8
/** How big each one is. */
#define BODY 34.f
/** How fast the stick pushes, in units a second, every second. */
#define PUSH 760.f
/** How much of their speed is left after a second: it is ice. */
#define SLIDES .32f
/** The speed that a dash gives. */
#define DASH 520.f
/** Seconds between two dashes. */
#define DASH_S 1.4f
/** How big the ice is at first. */
#define ICE 280.f
/** What it loses in a second. */
#define MELTS 4.2f
/** The smallest that it gets. */
#define ICE_LEAST 90.f
/** Seconds that the winner is seen. */
#define WIN_S 6.f

/** @brief The effects, in the order of SOUNDS. */
enum { S_HOVER, S_PRESS, S_HIT, S_FALL, S_DASH, S_WIN };

/** The files of the effects. */
static const SoundFile SOUNDS[] = {{"hover"}, {"press", .vary = .05f}, {"hit", .vary = .12f}, {"lose", .vary = .05f},
    {"power", .vary = .08f}, {"cheer"}};

/** @brief The buttons. */
enum { B_START = 1 };

/** @brief What is going on. */
typedef enum { WAITING, PLAYING, WON } Stage;

/** @brief A penguin. */
typedef struct {
    bool in; ///< it is in this round
    bool fallen; ///< it is in the water
    Vec2 at; ///< where it is
    Vec2 speed; ///< how fast it goes
    float turn; ///< where it looks, in radians
    float next_dash; ///< seconds until it can do another one
    float since_fall; ///< seconds since it fell
    int wins; ///< rounds that it has won
} Penguin;

/** Their scarves: the same colour as their phones. */
static const Uint32 COLORS[PLAYERS] = {0xE5484D, 0x2F7DE1, 0xF2A900, 0x8E4EC6, 0x00A37A, 0xE8609A, 0xD9622B, 0x12A5B8};

static Phones *phones; ///< all of them; NULL if there is no network
static Stage stage; ///< what is going on
static Penguin penguins[PLAYERS]; ///< each one has the number of their phone
static float ice; ///< how big it is now
static float since; ///< seconds since this began
static int winner; ///< who has won
static int playing; ///< how many there are, for the door
static int standing; ///< how many are still on the ice, for the door
static Vec2 test_at; ///< where the first one is, for the door

/** What is thrown up by somebody who falls. */
static const ParticleKind splash = {.angle = -PI / 2,
    .spread = 2.2f,
    .speed_low = 120,
    .speed_high = 420,
    .gravity = 700,
    .life_low = .4f,
    .life_high = .8f,
    .size_from = 12,
    .size_to = 3,
    .from = {214, 240, 247, 255},
    .to = {160, 215, 230, 0}};

/** @brief What somebody is called. */
static const char *name_of(int i) {
    static char text[32];
    const char *name = phones_player(phones, i)->name;
    if (!*name) {
        SDL_snprintf(text, sizeof text, text_get("player"), i + 1);
        return text;
    }
    return name;
}

/** @brief Everybody on the ice, in a circle. */
static void begin(void) {
    int count = phones_count(phones), place = 0;
    ice = ICE;
    since = 0;
    stage = PLAYING;
    winner = -1;
    for (int i = 0; i < PLAYERS; i++) {
        Penguin *p = &penguins[i];
        *p = (Penguin){.in = phones_player(phones, i)->here, .wins = p->wins};
        if (p->in) {
            float turn = 2 * PI * (float)place++ / (float)SDL_max(count, 1) - PI / 2;
            p->at = (Vec2){640 + SDL_cosf(turn) * ICE * .62f, 390 + SDL_sinf(turn) * ICE * .62f};
            p->turn = turn + PI;
        }
    }
    sound_play(S_WIN, .5f, .8f);
}

/** @brief Once, when everything is open. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    ui_style = ui_style_from(color_hex(0xF7FBFC), color_hex(0x17384A), color_hex(0xE5484D), color_hex(0x17384A));
    ui_style.radius = 16;
    phones = phones_new(&(PhonesSetup){.title = text_get("title"), .most = PLAYERS, .only_here = game_testing});
    ice = ICE;
    door_whole("players", &playing);
    door_whole("standing", &standing);
    door_whole("winner", &winner);
    door_number("ice", &ice);
    door_number("first.x", &test_at.x);
    door_number("first.y", &test_at.y);
    if (phones) {
        door_note(phones_address(phones)); // whoever tests it has to know where to go
    }
}

/** @brief Once, before closing: the phones are told. */
static void stop(void) {
    phones_free(phones);
}

/** @brief What each phone shows now. It is only sent when it changes. */
static void show_phones(void) {
    for (int i = 0; i < PLAYERS; i++) {
        PhoneScreen screen = {0};
        if (stage == WAITING) {
            screen.says = text_get(playing > 1 ? "push" : "more"); // what cannot be done yet is not there: only why
            screen.choices[0] = playing > 1 ? text_get("start") : NULL;
        } else if (stage == WON) {
            screen.says = i == winner ? text_get("won") : "";
        } else if (penguins[i].in && !penguins[i].fallen) {
            screen = (PhoneScreen){.stick = true, .buttons = {text_get("dash")}};
        } else {
            screen.says = penguins[i].in ? text_get("out") : "";
        }
        phones_show(phones, i, &screen);
        phones_color(phones, i, color_hex(COLORS[i]));
    }
}

// ---------- the rules

/** @brief Somebody falls into the water. */
static void fall(int i) {
    penguins[i].fallen = true;
    penguins[i].since_fall = 0;
    particles_throw(&splash, penguins[i].at.x, penguins[i].at.y, 40);
    sound_play(S_FALL, .5f, 1.3f);
    phones_buzz(phones, i, 300);
}

/** @brief Two that touch: they give each other the speed that they had towards each other, and a bit more, because it is fun. */
static void bump(int i, int k) {
    Penguin *a = &penguins[i], *b = &penguins[k];
    float x = b->at.x - a->at.x, y = b->at.y - a->at.y, gap = SDL_sqrtf(x * x + y * y);
    if (gap >= 2 * BODY || gap < .01f) {
        return;
    }
    x /= gap;
    y /= gap;
    float deep = (2 * BODY - gap) / 2, hit = (a->speed.x - b->speed.x) * x + (a->speed.y - b->speed.y) * y;
    a->at = (Vec2){a->at.x - x * deep, a->at.y - y * deep};
    b->at = (Vec2){b->at.x + x * deep, b->at.y + y * deep};
    if (hit > 0) {
        hit *= 1.15f;
        a->speed = (Vec2){a->speed.x - x * hit, a->speed.y - y * hit};
        b->speed = (Vec2){b->speed.x + x * hit, b->speed.y + y * hit};
        sound_play(S_HIT, SDL_min(hit / 500, 1), 1);
        if (hit > 150) {
            phones_buzz(phones, i, 40);
            phones_buzz(phones, k, 80);
        }
    }
}

/** @brief One of them moves. */
static void move(int i, float dt) {
    Penguin *p = &penguins[i];
    const Phone *phone = phones_player(phones, i);
    float push = SDL_sqrtf(phone->stick.x * phone->stick.x + phone->stick.y * phone->stick.y),
          slows = SDL_powf(SLIDES, dt);
    if (push > .1f) {
        p->turn = SDL_atan2f(phone->stick.y, phone->stick.x);
    }
    p->next_dash -= dt;
    p->speed =
        (Vec2){(p->speed.x + phone->stick.x * PUSH * dt) * slows, (p->speed.y + phone->stick.y * PUSH * dt) * slows};
    if (phone->pressed[0] && p->next_dash <= 0) {
        p->next_dash = DASH_S;
        p->speed = (Vec2){p->speed.x + SDL_cosf(p->turn) * DASH, p->speed.y + SDL_sinf(p->turn) * DASH};
        sound_play(S_DASH, .4f, 1.2f);
    }
    p->at = (Vec2){p->at.x + p->speed.x * dt, p->at.y + p->speed.y * dt};
    float x = p->at.x - 640, y = p->at.y - 390;
    if (x * x + y * y > ice * ice) {
        fall(i);
    }
}

/** @brief A bit of time of a round. */
static void step(float dt) {
    int last = -1;
    ice = SDL_max(ice - MELTS * dt, ICE_LEAST);
    for (int i = 0; i < PLAYERS; i++) {
        if (penguins[i].in && !penguins[i].fallen && since > .8f) { // a moment to find oneself
            move(i, dt);
        }
    }
    for (int i = 0; i < PLAYERS; i++) {
        for (int k = i + 1; k < PLAYERS; k++) {
            if (penguins[i].in && penguins[k].in && !penguins[i].fallen && !penguins[k].fallen) {
                bump(i, k);
            }
        }
    }
    standing = 0;
    for (int i = 0; i < PLAYERS; i++) {
        if (penguins[i].in && !penguins[i].fallen) {
            standing++;
            last = i;
        }
    }
    if (standing < 2) {
        winner = last;
        stage = WON;
        since = 0;
        if (winner >= 0) {
            penguins[winner].wins++;
            sound_play(S_WIN, .8f, 1);
        }
    }
}

// ---------- how it looks

/** @brief The sea, with waves that go by. */
static void draw_sea(void) {
    float time = settings.calm ? 0 : input.time;
    for (int row = 0; row < 14; row++) {
        for (int i = -1; i < 16; i++) {
            float x = (float)i * 110 + (float)(row % 2) * 55 + SDL_sinf(time * .5f + (float)row) * 16,
                  y = (float)row * 56 + 20;
            draw_line(x, y, x + 30, y, 5, color_hex(0x2C8CA6));
        }
    }
}

/** @brief The ice: with a border that is under the water, and cracks where it is going to break. */
static void draw_ice(void) {
    Vec2 under[40], over[40];
    for (int i = 0; i < 40; i++) {
        float turn = 2 * PI * (float)i / 40,
              rough = 1 + .025f * SDL_sinf((float)i * 2.7f) + .02f * SDL_sinf((float)i * 1.3f);
        under[i] = (Vec2){640 + SDL_cosf(turn) * (ice + 22) * rough, 404 + SDL_sinf(turn) * (ice + 22) * rough};
        over[i] = (Vec2){640 + SDL_cosf(turn) * ice * rough, 390 + SDL_sinf(turn) * ice * rough};
    }
    draw_polygon(under, 40, color_hex(0x8FD3E0));
    draw_polygon(over, 40, color_hex(0xF2FAFB));
    draw_ring(640, 390, SDL_max(ice - 30, 20), 3, color_hex(0xD3ECF1));
}

/** @brief A penguin, seen from above, with a scarf. */
static void draw_penguin(int i) {
    const Penguin *p = &penguins[i];
    float size = p->fallen ? SDL_max(0, 1 - p->since_fall * 2.5f) : 1;
    if (!p->in || size <= 0) {
        return;
    }
    float walk = settings.calm
                     ? 0
                     : SDL_sinf(input.time * 14) * SDL_min((SDL_fabsf(p->speed.x) + SDL_fabsf(p->speed.y)) / 300, 1);
    transform_push();
    transform_move(p->at.x, p->at.y);
    transform_scale(size, size);
    draw_ellipse(0, 10, BODY + 2, BODY - 2, color_fade(COLOR_INK, .16f));
    transform_rotate(p->turn + walk * .1f);
    for (int side = -1; side <= 1; side += 2) {
        draw_ellipse(-4 + 7 * walk * (float)side, (float)side * (BODY - 2), 15, 8, color_hex(0x1D2B3A)); // the wings
    }
    draw_circle(0, 0, BODY - 2, color_hex(0x1D2B3A));
    draw_ring(0, 0, BODY - 7, 9, color_hex(COLORS[i]));
    draw_circle(3, 0, 21, color_hex(0x24374A));
    draw_ellipse(10, 0, 12, 15, COLOR_WHITE);
    draw_polygon((Vec2[]){{18, -7}, {35, 0}, {18, 7}}, 3, color_hex(0xF7A325));
    draw_circle(12, -8, 3.6f, COLOR_INK);
    draw_circle(12, 8, 3.6f, COLOR_INK);
    transform_pop();
    if (!p->fallen) {
        text_draw(FONT_BOLD, 19, 0, p->at.x, p->at.y - BODY - 18, ALIGN_CENTER, color_hex(0x17384A), name_of(i));
        if (p->next_dash > 0) {
            draw_line(p->at.x - 20, p->at.y + BODY + 10, p->at.x - 20 + 40 * (1 - p->next_dash / DASH_S),
                p->at.y + BODY + 10, 5, color_hex(COLORS[i]));
        }
    }
}

/** @brief Who plays, down on both sides, with what each one has won. */
static void draw_people(void) {
    for (int i = 0; i < PLAYERS; i++) {
        const Phone *phone = phones_player(phones, i);
        if (!phone->here) {
            continue;
        }
        char text[48];
        float x = i % 2 ? 1010 : 40, y = 150 + 66 * (float)(i / 2);
        SDL_snprintf(text, sizeof text, "%d", penguins[i].wins);
        draw_rect(x, y, 230, 52, 26, color_hex(phone->away ? 0x0F5A70 : 0xF7FBFC));
        draw_circle(x + 26, y + 26, 17, color_hex(COLORS[i]));
        Color letters = phone->away ? COLOR_WHITE : color_hex(0x17384A);
        clip_begin(x + 50, y, 136, 52);
        text_draw(FONT_BOLD, 20, 0, x + 54, y + 26, ALIGN_LEFT, letters, name_of(i));
        clip_end();
        text_draw(FONT_BOLD, 24, 0, x + 208, y + 26, ALIGN_RIGHT, letters, text);
    }
}

/** @brief Before playing: how to come in. The code is for the camera and, for whoever cannot use it, the address is under it. */
static void draw_waiting(void) {
    ui_panel((Rect){380, 116, 520, 560});
    text_draw(FONT_BOLD, 24, 0, 640, 150, ALIGN_CENTER, ui_style.letters, text_get("open"));
    phones_draw_code(phones, (Rect){480, 170, 320, 320});
    const char *address = phones_address(phones) + 7; // without http://, which nobody writes
    float size = SDL_min(30, 30 * 460 / text_width(FONT_BOLD, 30, 0, address));
    text_draw(FONT_BOLD, size, 0, 640, 510, ALIGN_CENTER, ui_style.letters, address);
    text_draw(FONT_REGULAR, 18, 0, 640, 544, ALIGN_CENTER, ui_style.letters, text_get("same"));
    if (playing < 2) {
        text_draw(FONT_BOLD, 24, 0, 640, 616, ALIGN_CENTER, ui_style.letters, text_get("more"));
    } else if (ui_press(B_START, (Rect){530, 578, 220, 70}, text_get("start"), true)) {
        begin();
    }
}

/** @brief Every picture. */
static void frame(void) {
    float dt = SDL_min(input.dt, 1 / 30.f);
    game_quit = game_quit || input.back;
    draw_sea();
    if (!phones) {
        text_draw(FONT_BOLD, 40, 0, 640, 360, ALIGN_CENTER, COLOR_WHITE, "No network");
        return;
    }
    phones_update(phones, input.dt);
    playing = phones_count(phones);
    since += dt;
    for (int i = 0; i < PLAYERS; i++) {
        penguins[i].since_fall += dt;
        penguins[i].in = penguins[i].in && phones_player(phones, i)->here;
        if (stage == WAITING && playing > 1 && phones_player(phones, i)->chosen == 0) { // anybody can start
            begin();
        }
    }
    if (stage == PLAYING) {
        step(dt);
    } else if (stage == WON && since > WIN_S) {
        playing > 1 ? begin() : (void)(stage = WAITING);
    }
    test_at = penguins[0].at;
    show_phones();
    draw_ice();
    particles_update(dt);
    for (int i = 0; i < PLAYERS; i++) {
        draw_penguin(i);
    }
    particles_draw();
    text_draw(FONT_BOLD, 58, 0, 640, 48, ALIGN_CENTER, COLOR_WHITE, text_get("title"));
    draw_people();
    if (stage == WAITING) {
        draw_waiting();
    } else if (stage == WON) {
        char text[80];
        SDL_snprintf(text, sizeof text, text_get("wins"), winner >= 0 ? name_of(winner) : "…");
        ui_panel((Rect){400, 300, 480, 140});
        text_draw(FONT_BOLD, 42, 0, 640, 352, ALIGN_CENTER, ui_style.letters, text);
        SDL_snprintf(text, sizeof text, text_get("again"), (int)SDL_ceilf(WIN_S - since));
        text_draw(FONT_REGULAR, 22, 0, 640, 404, ALIGN_CENTER, ui_style.letters, text);
    }
}

/** @brief The colour behind everything. */
static Color background(void) {
    return color_hex(0x1B7A94); // that of the sea of a school map
}

/** What the engine has to know about this game. */
static const Game FLOE = {
    .name = "Floe",
    .id = "dev.cindie.floe",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .audio = {.sounds = SOUNDS, .sound_count = SDL_arraysize(SOUNDS)},
    .start = start,
    .frame = frame,
    .stop = stop,
    .background = background,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    return engine_run(&FLOE, argc, argv);
}
