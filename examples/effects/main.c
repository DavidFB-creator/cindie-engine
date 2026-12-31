/**
 * @file main.c
 * @brief All that can be done to an image and to the whole screen, at once. The stamps follow the mouse, and the buttons below turn the
 * effects of the screen on and off.
 */
#include "base/settings.h"
#include "base/text.h"
#include "draw/ui.h"
#include "graphics/images.h"
#include "graphics/screen.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** Size of a stamp. */
#define STAMP_W 150.f
/** The same, downwards. */
#define STAMP_H 186.f

/** @brief The effects of sound, in the order of SOUNDS. */
enum { S_HOVER, S_PRESS };

/** Their files. */
static const SoundFile SOUNDS[] = {{"hover", .tuned = true}, {"press", .tuned = true}};

/** Seen through water: the first effect of effects.h, which are only of this example. */
#define OWN_WATER (EFFECT_OWN + 0)
/** A bad signal: the second one. */
#define OWN_SIGNAL (EFFECT_OWN + 1)

/** @brief A stamp of the wall. */
typedef struct {
    const char *name; ///< key of its text
    Effect effect; ///< what is done to it
    Uint32 color; ///< colour of the effect, or 0 for the usual one
} Stamp;

/** The stamps, by rows. The first one is an image that comes from a file. */
static const Stamp STAMPS[] = {{"png", EFFECT_NONE, 0}, {"shine", EFFECT_SHINE, 0}, {"holo", EFFECT_HOLO, 0},
    {"foil", EFFECT_FOIL, 0xFFD48A}, {"dissolve", EFFECT_DISSOLVE, 0xFF7A1F}, {"glow", EFFECT_GLOW, 0x8FC0FF},
    {"outline", EFFECT_OUTLINE, 0xFFC93C}, {"flash", EFFECT_FLASH, 0}, {"gray", EFFECT_GRAY, 0},
    {"wave", EFFECT_WAVE, 0}, {"water", OWN_WATER, 0}, {"signal", OWN_SIGNAL, 0}};

/** @brief A button of the effects of the screen. */
typedef struct {
    const char *name; ///< key of its text
    float *value; ///< what it changes
    float most; ///< how much it is when it is on
    Spring now; ///< how much there is now: it comes and goes little by little
    bool on; ///< is it on?
} Switch;

static Switch switches[] = {{"curve", &screen_effects.curve, 1}, {"lines", &screen_effects.lines, .7f},
    {"split", &screen_effects.split, .6f}, {"bloom", &screen_effects.bloom, .8f},
    {"corners", &screen_effects.corners, .8f}, {"grain", &screen_effects.grain, .7f},
    {"blur", &screen_effects.blur, 1}}; ///< the buttons, from left to right

static Image ghost; ///< the drawing of the file
static Image stamp_image; ///< the picture of the stamps
static Image spark; ///< a soft point of light, made with numbers
static int first_on; ///< for tests: which switches are on at the start, one bit for each

/** @brief Makes a point of light: brighter in the middle. */
static Image make_spark(void) {
    static Uint8 pixels[64 * 64 * 4];
    for (int i = 0; i < 64 * 64; i++) {
        float x = ((float)(i % 64) - 31.5f) / 32, y = ((float)i / 64 - 31.5f) / 32,
              light = SDL_max(1 - SDL_sqrtf(x * x + y * y), 0);
        pixels[i * 4] = pixels[i * 4 + 1] = pixels[i * 4 + 2] = 255;
        pixels[i * 4 + 3] = (Uint8)(255 * light * light);
    }
    return image_from_pixels(pixels, 64, 64, false);
}

/** @brief Once, when everything is open. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    ghost = image_load("art/ghost.png", true);
    stamp_image = image_load("art/stamp.png", true);
    spark = make_spark();
    const char *on = SDL_getenv("EFFECTS_ON");
    first_on = on ? SDL_atoi(on) : 0;
    for (size_t i = 0; i < SDL_arraysize(switches); i++) {
        switches[i].on = first_on >> i & 1;
        switches[i].now.value = switches[i].on ? 1 : 0;
    }
}

/** @brief How much there is of an effect now, so that it is seen moving. */
static float amount_of(Effect effect) {
    float t = input.time;
    switch (effect) {
        case EFFECT_SHINE:
            return SDL_fmodf(t, 2.4f) / 2.4f;
        case EFFECT_DISSOLVE:
            return SDL_clamp(.45f - .6f * SDL_cosf(t * .9f), 0, 1);
        case EFFECT_FLASH: // with less motion there are no flashes
            return settings.calm ? .3f : .02f + .9f * SDL_powf(.5f + .5f * SDL_sinf(t * 2.2f), 8);
        case EFFECT_GLOW:
            return .8f + .2f * SDL_sinf(t * 3);
        default:
            return 1;
    }
}

/** @brief One of the stamps, tilted towards the mouse, with its shadow and its name. */
static void draw_one(int k, Image picture) {
    const Stamp *stamp = &STAMPS[k];
    float x = 640 + ((float)(k % 6) - 2.5f) * 202, y = k < 6 ? 196 : 446,
          in_ = appear(input.time, .05f * (float)k, .5f);
    if (in_ <= 0) {
        return;
    }
    bool follow = !input.using_keys && input.mouse.x > -900;
    Vec2 to = follow ? (Vec2){(input.mouse.x - x) / 500, (input.mouse.y - y) / 420}
                     : (Vec2){.6f * SDL_sinf(input.time * .9f + (float)k), .5f * SDL_cosf(input.time * .7f + (float)k)};
    float tilt_x = -SDL_clamp(to.x, -1, 1) * .5f, tilt_y = -SDL_clamp(to.y, -1, 1) * .4f;
    Image image = stamp->effect == EFFECT_NONE ? ghost : picture;
    float height = STAMP_H, width = stamp->effect == EFFECT_NONE ? STAMP_H : STAMP_W;
    transform_push();
    transform_move(x, y + 5 * SDL_sinf(input.time * 1.6f + (float)k * .9f) * (settings.calm ? 0.f : 1.f));
    transform_scale(in_, in_);
    Rect area = {-width / 2, -height / 2, width, height}, under = area;
    if (stamp->effect != EFFECT_DISSOLVE) {
        under.x -= tilt_x * 16;
        under.y += 12 - tilt_y * 10;
        image_draw_as(
            image, under, (ImageStyle){.tint = {0, 0, 0, 255}, .opacity = .28f, .tilt_x = tilt_x, .tilt_y = tilt_y});
    }
    image_draw_as(image, area,
        (ImageStyle){.effect = stamp->effect,
            .amount = amount_of(stamp->effect),
            .color = stamp->color ? color_hex(stamp->color) : COLOR_WHITE,
            .size = stamp->effect == EFFECT_GLOW ? 20 : 5,
            .tilt_x = tilt_x,
            .tilt_y = tilt_y,
            .seed = (float)k * .37f});
    transform_pop();
    text_draw(FONT_BOLD, 24, 0, x, y + 122, ALIGN_CENTER, color_fade(COLOR_WHITE, in_), text_get(stamp->name));
}

/** @brief The buttons of the effects of the screen. */
static void draw_switches(void) {
    const int many = (int)SDL_arraysize(switches);
    for (int i = 0; i < many; i++) {
        Switch *s = &switches[i];
        Rect area = {640 + ((float)i - (float)many / 2) * 172 + 5, 626, 162, 58};
        if (ui_pixel_button(10 + i, area, 4, s->on ? COLOR_YELLOW : color_hex(0x4A3F9F),
                s->on ? COLOR_INK : COLOR_WHITE, 20, text_get(s->name),
                appear(input.time, .4f + .05f * (float)i, .4f))) {
            s->on = !s->on;
            sound_play(S_PRESS, .8f, 1);
        }
        spring_move(&s->now, s->on ? 1.f : 0.f, 90, 18, input.dt);
        *s->value = SDL_max(s->now.value, 0) < .002f ? 0 : s->most * s->now.value;
    }
}

/** @brief Every picture: the wall of stamps, the buttons and a light under the mouse. */
static void frame(void) {
    for (int i = 0; i < 40; i++) { // stars, always in the same places
        float x = view_area.x + SDL_fmodf((float)i * 397.3f, view_area.w), y = SDL_fmodf((float)i * 211.7f, 720);
        draw_circle(
            x, y, 1.2f + (float)(i % 3) * .6f, color_fade(COLOR_WHITE, .25f + .2f * SDL_sinf(input.time + (float)i)));
    }
    text_draw(FONT_BOLD, 50, 0, 640, 46, ALIGN_CENTER, COLOR_WHITE, text_get("title"));
    for (int k = 0; k < (int)SDL_arraysize(STAMPS); k++) {
        draw_one(k, stamp_image);
    }
    draw_switches();
    if (!input.using_keys) {
        image_draw_as(spark, (Rect){input.mouse.x - 90, input.mouse.y - 90, 180, 180},
            (ImageStyle){.light = true, .tint = {120, 150, 255, 255}, .opacity = .55f});
    }
    if (input.back) {
        game_quit = true;
    }
}

/** @brief The colour behind everything. */
static Color background(void) {
    return color_hex(0x232B57);
}

/** What the engine has to know about this example. */
static const Game EFFECTS = {
    .name = "C-Indie Engine",
    .id = "dev.cindie.effects",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/CindiePixel-Regular.ttf", "fonts/CindiePixel-Bold.ttf"}, .effects = &own_effects},
    .audio = {.sounds = SOUNDS, .sound_count = SDL_arraysize(SOUNDS)},
    .start = start,
    .frame = frame,
    .background = background,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    return engine_run(&EFFECTS, argc, argv);
}
