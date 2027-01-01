/**
 * @file main.c
 * @brief One corner of a street in many styles, to choose one by looking. The left and right arrows go from one to another, and a click also
 * does. What is drawn is in src/corner.c, and what changes, in src/looks.c.
 */
#include "base/settings.h"
#include "base/text.h"
#include "draw/prompts.h"
#include "draw/transition.h"
#include "graphics/screen.h"
#include "run/door.h"
#include "run/engine.h"
#include "draw/ui.h"
#include "src/looks.h"
#include <SDL3/SDL_main.h>

static int which; ///< the style that is seen
static int next; ///< the one that is coming

/** @brief The new one is seen from now on. */
static void arrive(void) {
    which = next;
}

/** @brief Once, when everything is open. */
static void start(void) {
    door_whole("which", &which);
}

/** @brief The name of the style, and which one of them it is. */
static void label(void) {
    char says[24];
    SDL_snprintf(says, sizeof says, "%d / %d", which + 1, LOOK_COUNT);
    Rect v = view_area;
    draw_rect(v.x, v.y + v.h - 44, v.w, 44, 0, COLOR_INK);
    text_draw(FONT_BOLD, 20, 0, v.x + 28, v.y + v.h - 32, ALIGN_LEFT, COLOR_WHITE, text_get(LOOKS[which].name));
    prompt_text(FONT_REGULAR, 20, v.x + v.w / 2, v.y + v.h - 32, ALIGN_CENTER, COLOR_WHITE, "{across}");
    text_draw(FONT_REGULAR, 20, 0, v.x + v.w - 28, v.y + v.h - 32, ALIGN_RIGHT, COLOR_WHITE, says);
}

/** @brief Every picture. */
static void frame(void) {
    int step = input.step_x ? input.step_x : input.click ? 1 : 0;
    if (step) {
        next = (which + step + LOOK_COUNT) % LOOK_COUNT;
        transition_start(step > 0 ? TRANSITION_BANDS : TRANSITION_BACK, input.mouse, COLOR_INK, arrive);
    }
    which = SDL_clamp(which, 0, LOOK_COUNT - 1);
    const Look *look = &LOOKS[which];
    float time = settings.calm ? 0 : input.time;
    screen_effects.bloom = look->bloom;
    screen_effects.grain = look->grain;
    screen_effects.corners = look->corners;
    if (look->finish == NO_FINISH) {
        corner_draw(look, text_get(look->name), time);
    } else {
        layer_begin(1280, 720);
        corner_draw(look, text_get(look->name), time);
        image_draw_as(
            layer_end(), (Rect){0, 0, 1280, 720}, (ImageStyle){.effect = EFFECT_OWN + look->finish, .amount = 1});
    }
    label();
    transition_draw();
}

/** @brief The colour behind everything. */
static Color background(void) {
    return COLOR_INK;
}

/** @brief What the engine has to know about this example. */
static const Game STYLES = {
    .name = "Styles",
    .id = "dev.cindie.styles",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"},
        .effects = &own_effects,
        .triangles = 200000},
    .start = start,
    .frame = frame,
    .background = background,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    return engine_run(&STYLES, argc, argv);
}
