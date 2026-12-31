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
    Uint32 color; ///< of its light
    bool away; ///< it is not playing
    Spring here; ///< how much it is here, from 0 to 1
    Image face; ///< its drawing
} Musician;

static Musician musicians[I_COUNT] = {{0, 0xFFC93C, false, {1, 0}, {0}}, {1, 0xFF5A4D, false, {1, 0}, {0}},
    {2, 0xFF6F9C, false, {1, 0}, {0}}, {3, 0xE9EEFA, false, {1, 0}, {0}}, {4, 0x4B8BF5, false, {1, 0}, {0}},
    {9, 0x5FD068, false, {1, 0}, {0}}}; ///< in the order of INSTRUMENTS

/** The bars of the marimba: the notes of a scale without any that goes badly. */
static const int BARS[10] = {60, 62, 65, 67, 69, 72, 74, 77, 79, 81};
static float hits[10]; ///< how much each bar is still moving
static int speed = 100; ///< in hundredths
static int key; ///< in semitones

/** @brief Once, when everything is open. */
static void start(void) {
    for (int k = 0; k < I_COUNT; k++) {
        char name[40];
        SDL_snprintf(name, sizeof name, "art/%s.png", INSTRUMENTS[k].name);
        musicians[k].face = image_load(name, true);
    }
}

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
    Image face = m->face;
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
    text_draw(FONT_BOLD, 24, 0, x, 376, ALIGN_CENTER, color_fade(COLOR_WHITE, .4f + .6f * SDL_min(here, 1)),
        text_get(INSTRUMENTS[k].name));
}

/** @brief A setting with its two buttons. True if it has changed. */
static bool draw_setting(int id, float x, const char *name, const char *says, int *value, int step, int low, int high) {
    int before = *value;
    text_draw(FONT_REGULAR, 20, 0, x, 92, ALIGN_CENTER, color_hex(0xB9C3E4), text_get(name));
    text_draw(FONT_BOLD, 28, 0, x, 120, ALIGN_CENTER, COLOR_WHITE, says);
    if (ui_pixel_button(id, (Rect){x - 116, 80, 48, 52}, 4, color_hex(0x4A3F9F), COLOR_WHITE, 22, "-", 1)) {
        *value = SDL_max(*value - step, low);
    }
    if (ui_pixel_button(id + 1, (Rect){x + 68, 80, 48, 52}, 4, color_hex(0x4A3F9F), COLOR_WHITE, 22, "+", 1)) {
        *value = SDL_min(*value + step, high);
    }
    return *value != before;
}

/** @brief The marimba: bars that are shorter as they are higher. */
static void draw_marimba(void) {
    static const Uint32 COLOURS[5] = {0xFF6F9C, 0xFF5A4D, 0xFFC93C, 0x5FD068, 0x4B8BF5};
    draw_sharp_rect(190, 508, 900, 16, color_hex(0x9A4F16)); // what holds them
    draw_sharp_rect(190, 608, 900, 16, color_hex(0x9A4F16));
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
        float top = area.y + down - 4 * hot;
        draw_pixel_rect(area.x - 4, top - 4, area.w + 8, area.h + 16, 4, COLOR_INK);
        draw_pixel_rect(area.x, top, area.w, area.h + 8, 4, color_mix(color, COLOR_INK, .45f));
        draw_pixel_rect(area.x, top, area.w, area.h, 4, color);
        draw_sharp_rect(area.x + 4, top, area.w - 8, 4, color_mix(color, COLOR_WHITE, .5f));
        draw_pixel_rect(x - 6, top + 16, 12, 12, 4, COLOR_INK);
        draw_pixel_rect(x - 6, top + area.h - 28, 12, 12, 4, COLOR_INK);
    }
}

/** @brief Every picture. */
static void frame(void) {
    char says[16];
    text_draw(FONT_BOLD, 50, 0, 640, 42, ALIGN_CENTER, COLOR_WHITE, text_get("title"));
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
    return color_hex(0x232B57);
}

/** What the engine has to know about this example. */
static const Game MUSIC = {
    .name = "C-Indie Engine",
    .id = "dev.cindie.music",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/CindiePixel-Regular.ttf", "fonts/CindiePixel-Bold.ttf"}},
    .audio = {.songs = SONGS,
        .song_count = SDL_arraysize(SONGS),
        .instruments = INSTRUMENTS,
        .instrument_count = I_COUNT},
    .start = start,
    .frame = frame,
    .background = background,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    return engine_run(&MUSIC, argc, argv);
}
