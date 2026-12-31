/**
 * @file main.c
 * @brief A score played with instruments. Each musician can be sent away and called back, it can go faster or higher, and the marimba
 * below plays along: its notes are always those that go well with the tune.
 */
#include "base/text.h"
#include "draw/ui.h"
#include "graphics/images.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** @brief The instruments, in the order of INSTRUMENTS. */
enum { I_HARP, I_BASS, I_MARIMBA, I_STRINGS, I_FLUTE, I_DRUMS, I_COUNT };

/** Their files, with the numbers that they have in the score. */
static const InstrumentFile INSTRUMENTS[I_COUNT] = {
    {"harp", 46}, {"bass", 45}, {"marimba", 12}, {"strings", 48}, {"flute", 73}, {"drums", DRUMS}};
/** The tune. */
static const SongFile SONGS[] = {{"evening", .score = true}};

/** @brief A musician: a part of the score. */
typedef struct {
    int part; ///< which one: its channel
    Uint32 color; ///< of its face
    bool away; ///< it is not playing
    Spring here; ///< how much it is here, from 0 to 1
} Musician;

static Musician musicians[I_COUNT] = {{0, 0xFFC94D, false, {1, 0}}, {1, 0xFF6B45, false, {1, 0}},
    {2, 0xF2789F, false, {1, 0}}, {3, 0xF7F1E3, false, {1, 0}}, {4, 0x4DB6E2, false, {1, 0}},
    {9, 0x7BD6A8, false, {1, 0}}}; ///< in the order of INSTRUMENTS

/** The bars of the marimba: the notes of a scale without any that goes badly. */
static const int BARS[10] = {60, 62, 65, 67, 69, 72, 74, 77, 79, 81};
static float hits[10]; ///< how much each bar is still moving
static int speed = 100; ///< in hundredths
static int key; ///< in semitones

/** @brief One of the musicians: a round face that bounces with the beat. */
static void draw_musician(int k, float beat) {
    Musician *m = &musicians[k];
    float x = 640 + ((float)k - 2.5f) * 186, hot, press,
          bounce = SDL_powf(1 - SDL_fmodf(beat + (float)(k % 2) * .5f, 1), 3);
    if (ui_area(10 + k, (Rect){x - 80, 150, 160, 210}, &hot, &press)) {
        m->away = !m->away;
        music_part(m->part, m->away ? 0.f : 1.f);
    }
    spring_move(&m->here, m->away ? 0.f : 1.f, 160, 15, input.dt);
    float here = SDL_clamp(m->here.value, 0, 1.2f), size = (.8f + .2f * here) * (1 + .05f * hot - .07f * press);
    layer_begin(160, 160);
    draw_circle(80, 80, 62, color_hex(m->color));
    draw_circle(62, 68, 7, COLOR_INK);
    draw_circle(98, 68, 7, COLOR_INK);
    Vec2 mouth[16];
    draw_stroke(
        mouth, curve_quadratic(mouth, (Vec2){60, 92}, (Vec2){80, 92 + 24 * here}, (Vec2){100, 92}, 14), 6, COLOR_INK);
    Image face = layer_end();
    float up = 18 * bounce * here, flat = 1 - .08f * bounce * here;
    draw_ellipse(x, 330, 50 * size * (1 - up / 90), 9 * size, color_fade(COLOR_INK, .35f));
    Rect area = {x - 80 * size, 250 - 80 * size - up, 160 * size, 160 * size * (2 - flat)};
    if (here < .5f) {
        image_draw_as(face, area, (ImageStyle){.effect = EFFECT_GRAY, .amount = 1 - here, .opacity = .45f + here});
    } else {
        image_draw_as(face, area,
            (ImageStyle){
                .effect = EFFECT_GLOW, .color = color_hex(m->color), .size = 16, .amount = .25f + .75f * bounce});
    }
    text_draw(FONT_BOLD, 17, 0, x, 372, ALIGN_CENTER, color_fade(COLOR_WHITE, .4f + .6f * SDL_min(here, 1)),
        text_get(INSTRUMENTS[k].name));
}

/** @brief A setting with its two buttons. True if it has changed. */
static bool draw_setting(int id, float x, const char *name, const char *says, int *value, int step, int low, int high) {
    int before = *value;
    text_draw(FONT_SEMIBOLD, 16, 0, x, 92, ALIGN_CENTER, color_hex(0xA9D6C9), text_get(name));
    text_draw(FONT_BOLD, 22, 0, x, 118, ALIGN_CENTER, COLOR_WHITE, says);
    if (ui_button(id, (Rect){x - 116, 84, 46, 46}, 16, color_hex(0x23706A), COLOR_WHITE, 22, "-", 1)) {
        *value = SDL_max(*value - step, low);
    }
    if (ui_button(id + 1, (Rect){x + 70, 84, 46, 46}, 16, color_hex(0x23706A), COLOR_WHITE, 22, "+", 1)) {
        *value = SDL_min(*value + step, high);
    }
    return *value != before;
}

/** @brief The marimba: bars that are shorter as they are higher. */
static void draw_marimba(void) {
    static const Uint32 COLOURS[5] = {0xF2789F, 0xFF6B45, 0xFFC94D, 0x7BD6A8, 0x4DB6E2};
    draw_round_polygon((Vec2[]){{196, 482}, {1084, 512}, {1084, 522}, {196, 492}}, 4, 6, color_hex(0x6B4A2F));
    draw_round_polygon((Vec2[]){{196, 648}, {1084, 618}, {1084, 608}, {196, 638}}, 4, 6, color_hex(0x6B4A2F));
    for (int i = 0; i < 10; i++) {
        float x = 640 + ((float)i - 4.5f) * 94, high = 236 - (float)i * 11, hot, press;
        Rect area = {x - 38, 565 - high / 2, 76, high};
        if (ui_area(30 + i, area, &hot, &press)) {
            note_play(I_MARIMBA, BARS[i] + key, .85f, .5f);
            hits[i] = 1;
        }
        hits[i] = SDL_max(hits[i] - input.dt * 3, 0);
        float down = 7 * hits[i] * SDL_sinf(hits[i] * 14);
        Color color = color_mix(color_hex(COLOURS[i % 5]), COLOR_WHITE, .25f * hot + .35f * hits[i]);
        draw_rect(area.x, area.y + 7, area.w, area.h, 14, color_fade(COLOR_INK, .4f));
        draw_rect(area.x, area.y + down - 3 * hot, area.w, area.h, 14, color);
        draw_circle(x, area.y + 22 + down - 3 * hot, 5, color_fade(COLOR_INK, .5f));
        draw_circle(x, area.y + area.h - 22 + down - 3 * hot, 5, color_fade(COLOR_INK, .5f));
    }
}

/** @brief Every picture. */
static void frame(void) {
    char says[16];
    text_draw(FONT_BOLD, 34, 0, 640, 44, ALIGN_CENTER, COLOR_WHITE, text_get("title"));
    SDL_snprintf(says, sizeof says, "%d %%", speed);
    if (draw_setting(1, 460, "speed", says, &speed, 10, 50, 200)) {
        music_speed((float)speed / 100);
    }
    SDL_snprintf(says, sizeof says, "%+d", key);
    if (draw_setting(3, 820, "key", says, &key, 1, -12, 12)) {
        music_shift(key);
    }
    float beat = (float)SDL_fmod(music_beat(), 64);
    for (int k = 0; k < I_COUNT; k++) {
        draw_musician(k, beat);
    }
    draw_marimba();
    if (input.back) {
        game_quit = true;
    }
}

/** @brief The colour behind everything. */
static Color background(void) {
    return color_hex(0x12403D);
}

/** What the engine has to know about this example. */
static const Game MUSIC = {
    .name = "C-Indie Engine",
    .id = "dev.cindie.music",
    .version = "0.1.0",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .audio = {.songs = SONGS,
        .song_count = SDL_arraysize(SONGS),
        .instruments = INSTRUMENTS,
        .instrument_count = I_COUNT},
    .frame = frame,
    .background = background,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    return engine_run(&MUSIC, argc, argv);
}
