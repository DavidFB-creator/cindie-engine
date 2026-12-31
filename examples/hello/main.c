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
#include "graphics/images.h"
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

static Image cloud; ///< a cloud, from assets/art
static int count; ///< how many times the button has been pressed: a setting of this game, which is kept

/** @brief Once, when everything is open. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    ui_select(B_CHEER);
    cloud = image_load("art/cloud.png", true);
}

/** @brief The sky when the sun goes down, a pixel sun, clouds that go by and hills made of blocks. */
static void draw_scene(void) {
    static const Uint32 SKY[8] = {0x1B1F5A, 0x2C2F80, 0x4A3F9F, 0x7A4FB0, 0xB45FB0, 0xE8799C, 0xFFA27F, 0xFFC98A};
    static const Uint32 HILLS[3] = {0x4A3F9F, 0x2C2F80, 0x1B1F5A};
    float left = view_area.x, wide = view_area.w, slide = settings.calm ? 0 : input.time;
    for (int i = 0; i < 8; i++) {
        draw_sharp_rect(left, view_area.y + (float)i * 76, wide, 2000, color_hex(SKY[i]));
    }
    for (int i = 0; i < 12; i++) { // the sun, by rows of pixels
        float half = SDL_floorf(SDL_sqrtf(36 - ((float)i - 5.5f) * ((float)i - 5.5f)) + .5f) * 16;
        draw_sharp_rect(980 - half, 260 + (float)i * 16, half * 2, 16, i < 4 ? color_hex(0xFFF3B0) : COLOR_YELLOW);
    }
    for (int i = 0; i < 4; i++) {
        float x = left + SDL_fmodf((float)i * 397 + slide * (9 + 3 * (float)i), wide + 280) - 220;
        image_draw_as(
            cloud, (Rect){SDL_floorf(x / 4) * 4, 60 + 70 * (float)(i % 3), 204, 78}, (ImageStyle){.opacity = .8f});
    }
    for (int k = 0; k < 3; k++) {
        float far = SDL_floorf(slide * (5 + 6 * (float)k) / 16) * 16;
        for (float x = SDL_floorf(left / 16) * 16; x < left + wide; x += 16) {
            float at = x + far, high = 52 * SDL_sinf(at * .006f + (float)k * 2) + 22 * SDL_sinf(at * .013f + (float)k);
            draw_sharp_rect(x, SDL_floorf((540 + 64 * (float)k - high) / 16) * 16, 16, 720, color_hex(HILLS[k]));
        }
    }
}

/** @brief Every picture: what the player has pressed, and how it looks. */
static void frame(void) {
    char presses[64];
    float time = input.time;
    draw_scene();
    text_draw(FONT_BOLD, 120, 0, 128, 176, ALIGN_LEFT, COLOR_INK, text_get("hello")); // its shadow
    text_draw(FONT_BOLD, 120, 0, 120, 168, ALIGN_LEFT, COLOR_WHITE, text_get("hello"));
    SDL_snprintf(presses, sizeof presses, "%s: %d", text_get("times"), count);
    text_draw(FONT_REGULAR, 30, 0, 122, 268, ALIGN_LEFT, COLOR_WHITE, presses);

    if (ui_pixel_button(B_CHEER, (Rect){124, 328, 416, 96}, 4, COLOR_ORANGE, COLOR_WHITE, 40, text_get("press"),
            appear(time, .1f, .4f))) {
        count++;
        confetti_throw(330, 380, 60, 900);
        sound_play(S_CHEER, .8f, 1);
        settings_save();
    }
    if (ui_pixel_button(B_LANGUAGE, (Rect){124, 448, 200, 68}, 4, COLOR_BLUE, COLOR_WHITE, 25,
            language_name(settings.language), appear(time, .2f, .4f))) {
        language_set((settings.language + 1) % LANG_COUNT);
        sound_play(S_PRESS, .8f, 1);
        settings_save();
    }
    if (ui_pixel_button(B_MUSIC, (Rect){340, 448, 200, 68}, 4, COLOR_BLUE, COLOR_WHITE, 25,
            text_get(settings.music_volume ? "music_on" : "music_off"), appear(time, .3f, .4f))) {
        settings.music_volume = settings.music_volume ? 0 : 5;
        audio_volume((float)settings.effects_volume / 10, (float)settings.music_volume / 10);
        sound_play(S_PRESS, .8f, 1);
        settings_save();
    }
    if (ui_pixel_button(B_QUIT, (Rect){124, 540, 200, 68}, 4, color_hex(0x343F75), COLOR_WHITE, 25, text_get("quit"),
            appear(time, .4f, .4f)) ||
        input.back) {
        game_quit = true;
    }
    confetti_update(input.dt);
    confetti_draw();
}

/** @brief The colour behind everything. */
static Color background(void) {
    return color_hex(0x1B1F5A);
}

/** What the engine has to know about this game. */
static const Game HELLO = {
    .name = "Hello",
    .id = "dev.cindie.hello",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/CindiePixel-Regular.ttf", "fonts/CindiePixel-Bold.ttf"}},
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
