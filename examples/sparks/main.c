/**
 * @file main.c
 * @brief Twenty effects, one by one, to see what they are made of. Under the yard, how long each part lasts: it is announced, it happens, and
 * it goes away. How each one is made is in src/recipes.c, and who suffers them, in src/stage.c.
 */
#include "base/layout.h"
#include "base/settings.h"
#include "base/text.h"
#include "draw/particles.h"
#include "draw/widgets.h"
#include "graphics/screen.h"
#include "run/door.h"
#include "run/engine.h"
#include "src/recipes.h"
#include "src/stage.h"
#include <SDL3/SDL_main.h>

/** The first of the buttons of the effects. */
#define B_FIRST 100
/** The one that makes them slower. */
#define B_SLOWLY 50
/** Seconds of nothing between one time and the next. */
#define REST .7f
/** How fast time goes by when it is slow. */
#define SLOW .2f
/** How much nearer the yard is seen: what happens is small. */
#define ZOOM 1.5f
/** Where the list begins. */
#define LIST_Y 582.f
/** What matters on the screen. */
#define WARM_ACCENT color_hex(0xFFC145)

/** The files of the sounds. */
static const SoundFile SOUNDS[] = {{"jump", .vary = .05f}, {"land", .vary = .08f}, {"coin", .tuned = true},
    {"power", .tuned = true}, {"shoot", .vary = .05f}, {"hit", .vary = .1f}, {"hurt"}, {"boom", .vary = .06f},
    {"press", .tuned = true}, {"hover", .tuned = true}};

static int which; ///< the effect that is seen
static int seen = -1; ///< the one of the picture before: when it changes, it begins
static int slowly; ///< time goes by slowly, 0 or 1

/** @brief The effect again, from its start. */
static void again(void) {
    recipes_begin();
    particles_clear();
    dummy_lean = (Spring){0};
}

/** @brief Once, when everything is open. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    ui_style = ui_style_from(color_hex(0x26324B), color_hex(0xF1F5FB), WARM_ACCENT, COLOR_WHITE);
    ui_style.size = 18;
    ui_style.radius = 10;
    recipes_start();
    again();
    ui_select(B_FIRST);
    door_whole("which", &which);
    door_whole("slowly", &slowly);
    door_action("again", again);
}

/** @brief The yard, from what is behind to what goes over everybody. What gets in the way goes under. */
static void draw_yard(const Recipe *recipe) {
    transform_push();
    transform_move(640 + stage.push.x, FLOOR - 24 + stage.push.y);
    transform_scale(ZOOM, ZOOM);
    transform_move(-(HERO_X + DUMMY_X) / 2, -FLOOR);
    stage_behind();
    Rect v = view_area;
    draw_rect(v.x - 30, v.y, v.w + 60, v.h, 0, color_fade(color_hex(0x141B30), stage.dark));
    if (recipe->under) {
        recipe->under();
    }
    particles_draw();
    stage_dummy();
    stage_hero(HERO_X + stage.hero.x, FLOOR + stage.hero.y, stage.hero_seen, (Color){0});
    if (recipe->over) {
        recipe->over();
    }
    particles_draw_above();
    transform_pop();
}

/** @brief How long each part lasts, and where it is now. */
static void draw_times(const Recipe *recipe, Rect bar) {
    float whole = recipe->life, now = SDL_min(recipes_time(), whole) / whole;
    draw_rect(bar.x, bar.y, bar.w, bar.h, bar.h / 2, color_hex(0x54698C));
    if (recipe->hits > 0) {
        float warns = bar.w * recipe->warns / whole, hits = bar.w * recipe->hits / whole;
        draw_rect(bar.x, bar.y, warns, bar.h, SDL_min(bar.h, warns) / 2, color_hex(0x9FB4D3));
        draw_rect(bar.x + warns, bar.y - 4, hits - warns, bar.h + 8, 4, WARM_ACCENT);
    }
    draw_circle(bar.x + bar.w * now, bar.y + bar.h / 2, 11, color_hex(0x1B2438));
    draw_circle(bar.x + bar.w * now, bar.y + bar.h / 2, 7, COLOR_WHITE);
}

/** @brief The list of all of them, in two rows. The one that is selected is seen without having to press it. */
static void draw_list(Rect area) {
    for (int i = 0; i < RECIPE_COUNT; i++) {
        if (ui_press(B_FIRST + i, rect_cell(area, RECIPE_COUNT / 2, 2, 8, i), text_get(RECIPES[i].name), i == which)) {
            which = i;
            again();
            sound_play(S_PRESS, .5f, 1);
        }
    }
    int on = ui_focus() - B_FIRST;
    if (on >= 0 && on < RECIPE_COUNT && input.using_keys) {
        which = on;
    }
}

/** @brief Every picture. */
static void frame(void) {
    float dt = SDL_min(input.dt, 1 / 30.f) * (slowly ? SLOW : 1);
    which = SDL_clamp(which, 0, RECIPE_COUNT - 1);
    const Recipe *recipe = &RECIPES[which];
    if (which != seen || recipes_time() > recipe->life + (recipe->hits > 0 ? REST : 0)) {
        if (which != seen || recipe->hits > 0) {
            again();
        }
        seen = which;
    }
    screen_effects = (ScreenEffects){0};
    stage_ready();
    recipes_step(which, dt);
    spring_move(&dummy_lean, 0, 260, 9, dt);
    particles_update(dt);
    draw_yard(recipe);

    Rect v = safe_area, screen = layout_screen(28);
    draw_rect(view_area.x, LIST_Y - 62, view_area.w, view_area.y + view_area.h - LIST_Y + 62, 0, color_hex(0x26324B));
    text_draw(FONT_BOLD, 46, 0, screen.x, v.y + 52, ALIGN_LEFT, COLOR_WHITE, text_get(recipe->name));
    char says[40];
    SDL_snprintf(says, sizeof says, "%s_says", recipe->name);
    text_draw(FONT_REGULAR, 25, 0, screen.x, v.y + 94, ALIGN_LEFT, color_hex(0xE4ECF7), text_get(says));
    draw_times(recipe, (Rect){screen.x + 8, LIST_Y - 40, screen.w - 250, 12});
    ui_switch(B_SLOWLY, (Rect){screen.x + screen.w - 210, LIST_Y - 56, 210, 44}, text_get("slowly"), &slowly);
    draw_list((Rect){screen.x, LIST_Y, screen.w, 112});
    game_quit = game_quit || input.back;
}

/** @brief The colour behind everything. */
static Color background(void) {
    return color_hex(0x26324B);
}

/** What the engine has to know about this example. */
static const Game SPARKS = {
    .name = "Sparks",
    .id = "dev.cindie.sparks",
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
    return engine_run(&SPARKS, argc, argv);
}
