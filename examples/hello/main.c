/**
 * @file main.c
 * @brief The smallest game with everything: a window, texts in three languages, buttons, sound, music and
 *   settings. To start a new one,
 * copy this folder.
 */
#include "base/settings.h"
#include "base/text.h"
#include "draw/confetti.h"
#include "draw/ui.h"
#include "run/door.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** @brief The effects, in the order of SOUNDS. */
enum { S_HOVER, S_PRESS, S_CHEER };

/** The files of the effects, in the order of the list above. */
static const SoundFile SOUNDS[] = {{"hover", .tuned = true}, {"press", .tuned = true}, {"cheer"}};
/** The songs: only one, so it always plays. */
static const SongFile SONGS[] = {{"evening", .tempo = 84}};

/** @brief The buttons. */
enum { B_CHEER = 1, B_LANGUAGE, B_MUSIC, B_QUIT };

static int count; ///< how many times the button has been pressed: a setting of this game, which is kept

/** @brief Once, when everything is open. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    ui_select(B_CHEER);
}

/** @brief Hills that go by slowly behind everything. */
static void draw_hills(void) {
    enum { STEP = 8, MOST = 400 };

    static const Uint32 COLOURS[3] = {0x1F6B66, 0x18534F, 0x12403D};
    static Vec2 top[MOST];
    for (int k = 0; k < 3; k++) {
        float slide = settings.calm ? 0 : input.time * (6 + 7 * (float)k), base = 520 + 70 * (float)k;
        int count = 0;
        for (float x = view_area.x - STEP; x < view_area.x + view_area.w + STEP && count < MOST; x += STEP) {
            float far = x + slide;
            top[count++] =
                (Vec2){x, base - 46 * SDL_sinf(far * .006f + (float)k * 2) - 20 * SDL_sinf(far * .013f + (float)k)};
        }
        Color color = color_hex(COLOURS[k]);
        for (int i = 0; i + 1 < count; i++) {
            float low = SDL_max(top[i].y, top[i + 1].y);
            draw_sharp_rect(top[i].x, low, STEP, 720, color);
        }
        draw_stroke(top, count, 12, color); // over the steps, so that the edge is smooth
    }
}

/** @brief Every picture: what the player has pressed, and how it looks. */
static void frame(void) {
    char presses[64];
    float time = input.time;
    draw_circle(980, 210, 92, COLOR_YELLOW);
    draw_hills();
    text_draw(FONT_BOLD, 92, -2, 120, 190, ALIGN_LEFT, COLOR_PAPER, text_get("hello"));
    SDL_snprintf(presses, sizeof presses, "%s: %d", text_get("times"), count);
    text_draw(FONT_SEMIBOLD, 26, 0, 124, 280, ALIGN_LEFT, COLOR_PAPER, presses);

    if (ui_button(B_CHEER, (Rect){120, 340, 420, 92}, 18, COLOR_ORANGE, COLOR_WHITE, 30, text_get("press"),
            appear(time, .1f, .4f))) {
        count++;
        confetti_throw(330, 380, 60, 900);
        sound_play(S_CHEER, .8f, 1);
        settings_save();
    }
    if (ui_button(B_LANGUAGE, (Rect){120, 452, 202, 66}, 18, COLOR_PAPER, COLOR_INK, 19,
            language_name(settings.language), appear(time, .2f, .4f))) {
        language_set((settings.language + 1) % LANG_COUNT);
        sound_play(S_PRESS, .8f, 1);
        settings_save();
    }
    if (ui_button(B_MUSIC, (Rect){338, 452, 202, 66}, 18, COLOR_PAPER, COLOR_INK, 19,
            text_get(settings.music_volume ? "music_on" : "music_off"), appear(time, .3f, .4f))) {
        settings.music_volume = settings.music_volume ? 0 : 5;
        audio_volume((float)settings.effects_volume / 10, (float)settings.music_volume / 10);
        sound_play(S_PRESS, .8f, 1);
        settings_save();
    }
    if (ui_button(B_QUIT, (Rect){120, 538, 202, 58}, 18, color_hex(0x0D2F2D), COLOR_PAPER, 19, text_get("quit"),
            appear(time, .4f, .4f)) ||
        input.back) {
        game_quit = true;
    }
    confetti_update(input.dt);
    confetti_draw();
}

/** @brief The colour behind everything. */
static Color background(void) {
    return color_hex(0x2C8C84);
}

/** What the engine has to know about this game. */
static const Game HELLO = {
    .name = "Hello",
    .id = "dev.cindie.hello",
    .version = "0.1.0",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .audio = {.sounds = SOUNDS,
        .sound_count = SDL_arraysize(SOUNDS),
        .songs = SONGS,
        .song_count = SDL_arraysize(SONGS)},
    .start = start,
    .frame = frame,
    .background = background,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    settings_add("count", &count, 0, 1000000);
    door_whole("count", &count); // an agent can read it and change it: see door.h
    return engine_run(&HELLO, argc, argv);
}
