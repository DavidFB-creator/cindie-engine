/**
 * @file main.c
 * @brief Where a new game starts: something that moves, a sound and a text. It has no style on purpose: that is for you to choose.
 */
#include "base/settings.h"
#include "base/text.h"
#include "base/window.h"
#include "draw/prompts.h"
#include "draw/ui.h"
#include "run/door.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** How fast it moves, in units a second. */
#define SPEED 420.f
/** How big it is. */
#define RADIUS 34.f

/** @brief The effects, in the order of SOUNDS. */
enum { S_HOVER, S_PRESS, S_CHEER };

/** The files of the effects, in assets/sfx. */
static const SoundFile SOUNDS[] = {{"hover"}, {"press", .vary = .05f}, {"cheer"}};

static Vec2 at = {640, 360}; ///< where whoever plays is
static Spring size; ///< how much it grows when it is pressed
static int presses; ///< how many times

/** @brief Once, when everything is open: the place to load images. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    door_number("x", &at.x); // what is shown here can be read and changed by an agent: see run/door.h
    door_number("y", &at.y);
    door_whole("presses", &presses);
}

/** @brief What happens. */
static void step(float dt) {
    Vec2 way = input_move(); // the arrows, WASD, a finger or any gamepad
    at.x = SDL_clamp(at.x + way.x * SPEED * dt, RADIUS, 1280 - RADIUS);
    at.y = SDL_clamp(at.y + way.y * SPEED * dt, RADIUS, 720 - RADIUS);
    if (input.ok) {
        presses++;
        size.speed += 9;
        sound_play(S_PRESS, .7f, 1);
    }
    spring_move(&size, 0, 420, 24, dt);
    game_quit = game_quit || input.back;
}

/** @brief How it looks. */
static void draw(void) {
    draw_circle(at.x, at.y, RADIUS * (1 + size.value * .3f), COLOR_INK);
    text_draw(FONT_BOLD, 34, 0, 640, 80, ALIGN_CENTER, COLOR_INK, text_get("title"));
    prompt_text(
        FONT_REGULAR, 26, 640, 140, ALIGN_CENTER, COLOR_INK, text_get("how")); // the buttons, drawn: see draw/prompts.h
}

/** @brief Every picture. */
static void frame(void) {
    step(SDL_min(input.dt, 1 / 30.f)); // after a pause, nobody jumps ahead
    draw();
}

/** @brief The colour behind everything. */
static Color background(void) {
    return COLOR_PAPER;
}

/** What the engine has to know about this game. */
static const Game BLANK = {
    .name = "Blank",
    .id = "dev.cindie.blank",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .audio = {.sounds = SOUNDS, .sound_count = SDL_arraysize(SOUNDS)},
    .start = start,
    .frame = frame,
    .background = background,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    return engine_run(&BLANK, argc, argv);
}
