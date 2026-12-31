/**
 * @file main.c
 * @brief A small but whole game: a ghost that catches coins and runs away from bombs. It moves with the arrows, WASD or a gamepad.
 *
 * It is also an example for agents: all that matters is shown with door.h, so one can play it, move the ghost or go to the end.
 */
#include "base/settings.h"
#include "base/text.h"
#include "base/window.h"
#include "draw/ui.h"
#include "graphics/images.h"
#include "graphics/screen.h"
#include "rules/chance.h"
#include "run/door.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** The most things that fall at once. */
#define MAX_THINGS 24
/** Where the floor is. */
#define FLOOR 616.f
/** How big a pixel of the drawings is. */
#define PIXEL 5.f
/** How fast the ghost goes, in units a second. */
#define SPEED 620.f
/** Seconds without being hurt again after a bomb. */
#define SAFE_S 1.4f

/** @brief The effects of sound, in the order of SOUNDS. */
enum { S_HOVER, S_PRESS, S_COIN, S_BOOM, S_CHEER };

/** Their files. */
static const SoundFile SOUNDS[] = {{"hover"}, {"press"}, {"coin"}, {"boom", .vary = .1f}, {"cheer"}};
/** The songs. */
static const SongFile SONGS[] = {{"evening", .tempo = 84}};

/** @brief What the game is doing. */
typedef enum { ON_TITLE, ON_PLAY, ON_OVER } Stage;

/** @brief Something that falls. */
typedef struct {
    bool here; ///< this place is taken
    bool bomb; ///< a bomb, and not a coin
    float x; ///< its middle
    float y; ///< the same, downwards
    float speed; ///< units a second
} Thing;

static Stage stage; ///< what the game is doing
static Image sheet; ///< all the drawings
static Image cloud; ///< the clouds
static Thing things[MAX_THINGS]; ///< what is falling
static float ghost_x = 640; ///< the middle of the ghost
static float ghost_speed; ///< how fast it goes now: it takes a moment to turn round
static float safe; ///< seconds left without being hurt
static float next_in; ///< seconds until something else falls
static float played; ///< seconds of this game
static int points; ///< coins caught
static int combo; ///< coins in a row: each one sounds higher
static int lives; ///< hearts left
static int best; ///< the most points ever, which is kept
static unsigned seed = 1; ///< where chance is
static int test_seed = 7; ///< where it starts in a test: always the same, unless whoever tests changes it
static float since_screen; ///< seconds since the title, or the end, came out

/** @brief A new game. */
static void begin(void) {
    SDL_zeroa(things);
    stage = ON_PLAY;
    points = combo = 0;
    lives = 3;
    ghost_x = 640;
    ghost_speed = safe = played = 0;
    next_in = .6f;
    seed = game_testing ? (unsigned)test_seed : (unsigned)SDL_rand_bits();
}

/** @brief Once, when everything is open. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    ui_select(1);
    sheet = image_load("art/sheet.png", true);
    cloud = image_load("art/cloud.png", true);
    door_number("ghost.x", &ghost_x);
    door_whole("points", &points);
    door_whole("lives", &lives);
    door_number("seconds", &played);
    door_whole("test_seed", &test_seed);
    door_action("begin", begin);
}

/** @brief Something else falls. The longer it lasts, the sooner, the faster and with more bombs. */
static void drop(void) {
    for (int i = 0; i < MAX_THINGS; i++) {
        if (!things[i].here) {
            things[i] = (Thing){true, chance_yes(&seed, .28f + SDL_min(played * .005f, .3f)),
                chance_between(&seed, 120, 1160), -40, chance_between(&seed, 250, 340) + SDL_min(played * 5, 300)};
            break;
        }
    }
    next_in = SDL_max(.75f - played * .009f, .24f);
}

/** @brief A bomb. */
static void hurt(void) {
    lives--;
    combo = 0;
    safe = SAFE_S;
    screen_effects.shake = settings.calm ? 0.f : 16.f;
    screen_effects.split = settings.calm ? 0.f : 1.f;
    sound_play(S_BOOM, .9f, 1);
    if (lives <= 0) {
        stage = ON_OVER;
        door_note("the game is over");
        if (points > best) {
            best = points;
            settings_save();
            sound_play(S_CHEER, .8f, 1);
        }
    }
}

/** @brief What happens in this picture while playing. */
static void step(void) {
    float to = input_move().x * SPEED, dt = input.dt;
    ghost_speed += (to - ghost_speed) * SDL_min(dt * 14, 1);
    ghost_x = SDL_clamp(ghost_x + ghost_speed * dt, 60, 1220);
    played += dt;
    safe = SDL_max(safe - dt, 0);
    if ((next_in -= dt) <= 0) {
        drop();
    }
    for (int i = 0; i < MAX_THINGS && stage == ON_PLAY; i++) { // after the last heart, nothing else counts
        Thing *t = &things[i];
        if (!t->here) {
            continue;
        }
        t->y += t->speed * dt;
        bool touches = SDL_fabsf(t->x - ghost_x) < 58 && t->y > FLOOR - 92 && t->y < FLOOR;
        if (touches && t->bomb && safe <= 0) {
            t->here = false;
            hurt();
        } else if (touches && !t->bomb) {
            t->here = false;
            points++;
            sound_play(S_COIN, .7f, SDL_powf(2, (float)SDL_min(combo++, 12) / 12));
        } else if (t->y > FLOOR + 20) {
            combo = t->bomb ? combo : 0;
            t->here = false;
        }
    }
}

/** @brief One of the drawings of the sheet, with its middle at a place. */
static void draw_piece(Rect piece, float x, float y, ImageStyle style) {
    float w = piece.w * PIXEL, h = piece.h * PIXEL;
    image_draw_part(sheet, piece, (Rect){x - w / 2, y - h / 2, w, h}, style);
}

/** @brief The sky, the clouds and the floor. */
static void draw_place(void) {
    static const Uint32 SKY[6] = {0x1B1F5A, 0x2C2F80, 0x4A3F9F, 0x7A4FB0, 0xB45FB0, 0xE8799C};
    float left = view_area.x, wide = view_area.w;
    for (int i = 0; i < 6; i++) {
        draw_sharp_rect(left, view_area.y + (float)i * 112, wide, 2000, color_hex(SKY[i]));
    }
    for (int i = 0; i < 5; i++) {
        float slide = settings.calm ? 0 : input.time * (8 + 4 * (float)(i % 3));
        float x = left + SDL_fmodf((float)i * 331 + slide, wide + 280) - 220;
        image_draw_as(
            cloud, (Rect){SDL_floorf(x / 5) * 5, 90 + 74 * (float)(i * 2 % 5), 170, 65}, (ImageStyle){.opacity = .35f});
    }
    draw_sharp_rect(left, FLOOR, wide, 2000, color_hex(0x232B57));
    draw_sharp_rect(left, FLOOR, wide, 10, COLOR_GREEN);
    draw_sharp_rect(left, FLOOR + 10, wide, 10, color_hex(0x2C9A62));
    for (float x = SDL_floorf(left / 40) * 40; x < left + wide; x += 40) {
        draw_sharp_rect(x, FLOOR + 20, 20, 5, color_hex(0x2C9A62));
    }
}

/** @brief What falls, and the ghost. */
static void draw_things(void) {
    for (int i = 0; i < MAX_THINGS; i++) {
        const Thing *t = &things[i];
        if (t->here) {
            int turn = (int)(input.time * 9 + (float)i) % 4;
            draw_piece(t->bomb ? (Rect){33, 0, 14, 16} : (Rect){2 + 16 * (float)turn, 18, 12, 12}, t->x, t->y,
                (ImageStyle){0});
        }
    }
    bool blinks = safe > 0 && SDL_fmodf(safe, .2f) < .1f;
    float up = SDL_floorf(SDL_fabsf(SDL_sinf(input.time * 6)) * 2) * PIXEL;
    if (stage != ON_OVER && !blinks) {
        int leg = (int)(input.time * 7) % 2;
        transform_push();
        transform_move(ghost_x, FLOOR - 42 - up);
        transform_scale(ghost_speed < -20 ? -1 : 1, 1);
        draw_piece((Rect){1 + 16 * (float)leg, 0, 14, 16}, 0, 0,
            (ImageStyle){.effect = safe > 0 ? EFFECT_FLASH : EFFECT_NONE, .amount = .4f});
        transform_pop();
    }
}

/** @brief A title with its shadow. */
static void draw_title(const char *text, float size, float y) {
    text_draw(FONT_BOLD, size, 0, 640 + size / 14, y + size / 14, ALIGN_CENTER, COLOR_INK, text);
    text_draw(FONT_BOLD, size, 0, 640, y, ALIGN_CENTER, COLOR_WHITE, text);
}

/** @brief Every picture. */
static void frame(void) {
    char says[64];
    since_screen = stage == ON_PLAY ? 0 : since_screen + input.dt;
    if (stage == ON_PLAY) {
        step();
    }
    screen_effects.shake = SDL_max(screen_effects.shake - input.dt * 40, 0);
    screen_effects.split = SDL_max(screen_effects.split - input.dt * 2.4f, 0);
    draw_place();
    draw_things();
    if (stage != ON_TITLE) {
        SDL_snprintf(says, sizeof says, "%s: %d", text_get("points"), points);
        text_draw(FONT_BOLD, 34, 0, 48, 48, ALIGN_LEFT, COLOR_WHITE, says);
        for (int i = 0; i < 3; i++) {
            draw_piece((Rect){50, 3, 11, 10}, 1090 + 66 * (float)i, 48,
                (ImageStyle){.effect = i < lives ? EFFECT_NONE : EFFECT_GRAY, .opacity = i < lives ? 1.f : .35f});
        }
    }
    if (stage != ON_PLAY) {
        draw_title(stage == ON_TITLE ? text_get("title") : says, stage == ON_TITLE ? 130 : 90, 200);
        SDL_snprintf(says, sizeof says, "%s: %d", text_get("best"), best);
        text_draw(FONT_REGULAR, 30, 0, 640, 300, ALIGN_CENTER, COLOR_WHITE, stage == ON_TITLE ? text_get("how") : says);
        if (ui_pixel_button(1, (Rect){500, 356, 280, 92}, 5, COLOR_ORANGE, COLOR_WHITE, 40,
                text_get(stage == ON_TITLE ? "play" : "again"), appear(since_screen, .3f, .4f))) {
            sound_play(S_PRESS, .8f, 1);
            begin();
        }
    }
    if (input.back) {
        game_quit = true;
    }
}

/** What the engine has to know about this game. */
static const Game GHOST = {
    .name = "Ghost",
    .id = "dev.cindie.ghost",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/CindiePixel-Regular.ttf", "fonts/CindiePixel-Bold.ttf"}},
    .audio = {.sounds = SOUNDS,
        .sound_count = SDL_arraysize(SOUNDS),
        .songs = SONGS,
        .song_count = SDL_arraysize(SONGS)},
    .start = start,
    .frame = frame,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    settings_add("best", &best, 0, 1000000);
    return engine_run(&GHOST, argc, argv);
}
