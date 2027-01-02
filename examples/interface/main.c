/**
 * @file main.c
 * @brief An interface: a menu, a bag with things, bars and options, with a style that changes with one button, on a screen of any shape.
 *
 * The pieces are in draw/widgets.h, where they go in base/layout.h, how they come in in draw/motion.h, and how the style changes in
 * draw/transition.h. Try it with --size 540x960, as a phone.
 */
#include "base/layout.h"
#include "base/settings.h"
#include "base/text.h"
#include "draw/transition.h"
#include "draw/widgets.h"
#include "graphics/screen.h"
#include "run/door.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** How many things fit in the bag. */
#define SLOTS 12
/** How many styles there are. */
#define STYLES 4

/** @brief The effects, in the order of SOUNDS. */
enum { S_HOVER, S_PRESS, S_CHEER };

/** The files of the effects. */
static const SoundFile SOUNDS[] = {{"hover"}, {"press", .vary = .05f}, {"cheer"}};

/** @brief The buttons. */
enum { B_PLAY = 1, B_OPTIONS, B_QUIT, B_STYLE, B_HIT, B_HEAL, B_SLOT = 20, B_IN_OPTIONS = 40, B_SAVES = 60 };

/** What could be done in the game that this menu would be of: it is only to see how it is changed, in the options. */
static const Control CONTROLS[] = {{"jump", SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_SOUTH},
    {"use", SDL_SCANCODE_E, SDL_GAMEPAD_BUTTON_WEST},
    {"run", SDL_SCANCODE_LSHIFT, CONTROL_TRIGGER_RIGHT, .holds = true},
    {"throw", CONTROL_MOUSE_LEFT, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER}};

/** @brief A thing of the bag. */
typedef enum { NOTHING, POTION, KEY, GEM, BOMB, THING_COUNT } Thing;

/** Their names and what they are for, as keys of assets/lang. */
static const char *const THINGS[THING_COUNT][2] = {
    {"", ""}, {"potion", "potion_is"}, {"key", "key_is"}, {"gem", "gem_is"}, {"bomb", "bomb_is"}};

/** @brief A style: what is behind, and the four colours that everything else comes from. */
typedef struct {
    const char *name; ///< as it is seen
    Uint32 top; ///< what is behind, above
    Uint32 bottom; ///< the same, below
    Uint32 panel; ///< see ui_style_from()
    Uint32 letters; ///< the same
    Uint32 accent; ///< the same
    Uint32 focus; ///< the same
    float radius; ///< how round everything is
    float bloom; ///< how much it shines
} Look;

/** All of them. */
static const Look LOOKS[STYLES] = {{"Paper", 0xEFE6D8, 0xE2D3BC, 0xFFFBF4, 0x3B2F2A, 0xC2452D, 0x3B2F2A, 10, 0},
    {"Night", 0x0D1220, 0x18233D, 0x1A2338, 0xE8EEFF, 0x5B8CFF, 0xFFFFFF, 16, 0},
    {"Candy", 0xFFD9E8, 0xC9E4FF, 0xFFFFFF, 0x5A3A6E, 0xD12C6B, 0x5A3A6E, 26, 0},
    {"Terminal", 0x04140C, 0x08200F, 0x07180F, 0x7DFFB0, 0x2FE07F, 0xD8FFE8, 0, .28f}};

static int look; ///< which style: a setting of this example, which is kept
static bool in_options; ///< the options are open
static int life = 70; ///< from 0 to 100
static int energy = 45; ///< the same
static int next_look; ///< the style that is coming
static float since_open; ///< seconds since the screen came out: for what comes in
static float since_options; ///< the same, for the options
static float late_life; ///< for the bar
static float late_energy; ///< the same
static int holds[SLOTS] = {POTION, KEY, GEM, NOTHING, BOMB, POTION, NOTHING, GEM}; ///< what there is in the bag

static bool in_saves; ///< the saved games are open
static int playing = -1; ///< which one is being played, or -1

/** What is kept of each one. */
static const SaveField KEPT[] = {SAVE_WHOLE("life", &life, 0, 100), SAVE_WHOLE("energy", &energy, 0, 100),
    SAVE_WHOLES("bag", holds, 0, THING_COUNT - 1)};

/** @brief Saves the game that is being played, if there is one: after each thing, on its own. */
static void keep(void) {
    char says[SAVE_SAYS];
    int things = 0;
    for (int i = 0; i < SLOTS; i++) {
        things += holds[i] != NOTHING;
    }
    SDL_snprintf(says, sizeof says, "%s %d, %s %d", text_get("life"), life, text_get("bag"), things);
    if (playing >= 0 && !save_write(playing, says, KEPT, SDL_arraysize(KEPT))) {
        SDL_Log("the game could not be saved");
    }
}

/** @brief Puts the style on. */
static void dress(void) {
    look = SDL_clamp(look, 0, STYLES - 1); // through the door, anything can be put
    const Look *l = &LOOKS[look];
    ui_style = ui_style_from(color_hex(l->panel), color_hex(l->letters), color_hex(l->accent), color_hex(l->focus));
    ui_style.radius = l->radius;
    screen_effects.bloom = l->bloom;
    screen_effects.lines = l->bloom;
}

/** @brief Once, when everything is open. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    ui_select(B_PLAY);
    door_whole("look", &look);
    door_whole("life", &life);
    door_flag("in_options", &in_options);
}

/** @brief The drawing of a thing, in a square of 64 with its middle at 0, 0. */
static void draw_thing(Thing thing) {
    if (thing == POTION) {
        draw_circle(0, 8, 18, color_hex(0xE0407F));
        draw_rect(-7, -22, 14, 18, 3, color_hex(0xE0407F));
        draw_rect(-10, -26, 20, 7, 3, color_hex(0x9A6B4A));
        draw_ellipse(-7, 4, 4, 7, color_fade(COLOR_WHITE, .6f));
    } else if (thing == KEY) {
        draw_ring(-10, -8, 11, 7, color_hex(0xE8A91C));
        draw_line(-2, 0, 18, 20, 7, color_hex(0xE8A91C));
        draw_line(12, 14, 19, 7, 6, color_hex(0xE8A91C));
    } else if (thing == GEM) {
        draw_polygon((Vec2[]){{-20, -6}, {-10, -20}, {10, -20}, {20, -6}, {0, 22}}, 5, color_hex(0x2BB5A0));
        draw_polygon((Vec2[]){{-10, -6}, {0, -20}, {10, -6}, {0, 22}}, 4, color_hex(0x7BE3D3));
    } else if (thing == BOMB) {
        draw_circle(-2, 6, 18, color_hex(0x39415E));
        draw_line(8, -8, 16, -18, 5, color_hex(0x9A6B4A));
        draw_circle(18, -21, 5, color_hex(0xFF9A3C));
        draw_circle(-8, 0, 4, color_fade(COLOR_WHITE, .5f));
    }
}

/** @brief One of the places of the bag. True if it has been pressed. */
static bool draw_slot(int which, Rect slot) {
    float hot, press, line;
    bool hit = ui_area(B_SLOT + which, slot, &hot, &press);
    ui_name(B_SLOT + which, holds[which] ? text_get(THINGS[holds[which]][0]) : "-");
    line = 4 * SDL_clamp(hot, 0, 1);
    Rect around = rect_inset(slot, -line);
    draw_rect(around.x, around.y, around.w, around.h, ui_style.radius + line, color_fade(ui_style.focus, hot));
    draw_rect(slot.x, slot.y, slot.w, slot.h, ui_style.radius, ui_style.button);
    float grow = (1 + .12f * hot - .1f * press) * slot.w / 84;
    transform_push();
    transform_move(rect_middle(slot).x, rect_middle(slot).y);
    transform_scale(grow, grow);
    draw_thing((Thing)holds[which]);
    transform_pop();
    return hit;
}

/** @brief Uses a thing of the bag. */
static void use_thing(int which) {
    static const int GIVES[THING_COUNT] = {[POTION] = 25, [BOMB] = -40};
    life = SDL_clamp(life + GIVES[holds[which]], 0, 100);
    holds[which] = NOTHING;
    keep();
    sound_play(S_PRESS, .8f, 1);
}

/** @brief The bag. What is selected says what it is, with a tip. */
static void draw_bag(Rect area) {
    ui_panel(area);
    area = rect_inset(area, 28);
    Rect title = rect_top(&area, 48);
    text_draw(FONT_BOLD, 26, 0, title.x, title.y + 14, ALIGN_LEFT, ui_style.letters, text_get("bag"));
    float side = SDL_min((area.w - 36) / 4, (area.h - 24) / 3);
    area = rect_place(area, side * 4 + 36, side * 3 + 24, .5f, .5f); // the places are always square
    for (int i = 0; i < SLOTS; i++) {
        if (draw_slot(i, rect_cell(area, 4, 3, 12, i)) && holds[i]) {
            use_thing(i);
        }
    }
    int at = ui_focus() - B_SLOT;
    if (at >= 0 && at < SLOTS && holds[at] && !in_options && !in_saves) { // the last thing to be drawn, over the rest
        ui_tip(rect_cell(area, 4, 3, 12, at), text_get(THINGS[holds[at]][1]));
    }
}

/** @brief One of the bars of whoever plays. */
static void draw_value(Rect area, const char *name, int value, float *late, Color color) {
    char says[24];
    SDL_snprintf(says, sizeof says, "%d/100", value);
    text_draw(FONT_REGULAR, 20, 0, area.x, area.y + 12, ALIGN_LEFT, ui_style.quiet, name);
    text_draw(FONT_BOLD, 20, 0, area.x + area.w, area.y + 12, ALIGN_RIGHT, ui_style.letters, says);
    ui_bar((Rect){area.x, area.y + 30, area.w, 18}, (float)value / 100, late, color);
}

/** @brief How whoever plays is. */
static void draw_state(Rect area) {
    ui_panel(area);
    area = rect_inset(area, 28);
    Rect title = rect_top(&area, 50);
    text_draw(FONT_BOLD, 26, 0, title.x, title.y + 14, ALIGN_LEFT, ui_style.letters, text_get("hero"));
    draw_value(rect_top(&area, 74), text_get("life"), life, &late_life, color_hex(0xE5484D));
    draw_value(rect_top(&area, 74), text_get("energy"), energy, &late_energy, color_hex(0x3A8DFF));
    Rect buttons = rect_bottom(&area, 56);
    if (ui_press(B_HIT, rect_cell(buttons, 2, 1, 12, 0), text_get("hit"), false)) {
        life = SDL_max(life - 22, 0);
        keep();
        screen_effects.shake = settings.calm ? 0.f : 7.f;
        sound_play(S_PRESS, .8f, .7f);
    }
    if (ui_press(B_HEAL, rect_cell(buttons, 2, 1, 12, 1), text_get("heal"), false)) {
        life = SDL_min(life + 30, 100);
        keep();
        sound_play(S_PRESS, .8f, 1.4f);
    }
}

/** @brief When nothing is seen, the other style is put on. */
static void change_look(void) {
    look = next_look;
    since_open = 0;
    settings_save();
}

/** @brief The buttons. */
static void draw_menu(Rect area) {
    static const char *const SAYS[3] = {"play", "options", "quit"};
    bool hit[3];
    for (int i = 0; i < 3; i++) {
        Rect place = rect_inset(rect_top(&area, 74), 0);
        place.h = 60;
        float shown = motion(EASE_OUT, since_open, motion_turn(i, 3), .25f);
        come_begin(COME_LEFT, place, shown);
        hit[i] = ui_press(B_PLAY + i, place, text_get(SAYS[i]), i == 0);
        come_end();
    }
    if (hit[0]) {
        in_saves = true;
        since_options = 0;
        ui_select(B_SAVES);
    }
    if (hit[1]) {
        in_options = true;
        since_options = 0;
        ui_select(B_IN_OPTIONS);
    }
    game_quit = game_quit || hit[2];
    rect_top(&area, 14);
    Rect choice = rect_top(&area, 70);
    ui_panel(choice);
    int way = ui_choice(B_STYLE, rect_inset(choice, 8), text_get("style"), LOOKS[look].name);
    if (way) {
        next_look = (look + way + STYLES) % STYLES;
        transition_start((Transition)(next_look + TRANSITION_BANDS), rect_middle(choice),
            color_hex(LOOKS[next_look].accent), change_look);
    }
}

/** @brief The title, and what this is. */
static void draw_title(Rect area) {
    text_draw(FONT_BOLD, 56, 0, area.x, area.y + 32, ALIGN_LEFT, ui_style.letters, text_get("title"));
    text_block(FONT_REGULAR, 21, area.x, area.y + 74, area.w, ALIGN_LEFT,
        color_mix(ui_style.quiet, ui_style.letters, .5f), text_get("how"),
        -1); // it is not on a panel, which is what quiet is for
}

/** @brief Where everything goes: side by side or, on a phone, one over the other. */
static void draw_all(void) {
    Rect screen = layout_screen(layout_tall() ? 40 : 72), title, menu, bag, hero;
    if (layout_tall()) {
        title = rect_top(&screen, 170);
        menu = rect_bottom(&screen, 330); // where the thumbs are
        hero = rect_top(&screen, 322);
        rect_top(&screen, 24);
        bag = rect_inset(screen, 0);
        bag.h -= 24;
    } else {
        Rect side = rect_left(&screen, 300);
        title = rect_top(&side, 190);
        menu = side;
        rect_left(&screen, 36);
        hero = rect_place(rect_right(&screen, 300), 300, 320, 0, .5f);
        rect_right(&screen, 28);
        bag = rect_place(screen, SDL_min(screen.w, 520), 440, .5f, .5f);
    }
    draw_title(title);
    draw_menu(menu);
    come_begin(COME_UP, bag, motion(EASE_OUT, since_open, .1f, .3f));
    draw_bag(bag);
    come_end();
    come_begin(COME_UP, hero, motion(EASE_OUT, since_open, .18f, .3f));
    draw_state(hero);
    come_end();
}

/** @brief The saved games, over everything: one of them goes on where it was, and an empty place is a new game. */
static void draw_saves(void) {
    float shown = motion(EASE_OUT, since_options += input.dt, 0, .2f);
    draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h, color_fade(COLOR_INK, .55f * shown));
    Rect area = rect_place(safe_area, SDL_min(safe_area.w - 48, 640), 440, .5f, .5f);
    come_begin(COME_GROW, area, shown);
    int chosen = ui_saves(B_SAVES, area, 1, 3, true);
    come_end();
    if (chosen >= 0) {
        playing = chosen;
        if (!save_read(playing, KEPT, SDL_arraysize(KEPT))) {
            static const int NEW[SLOTS] = {POTION, KEY, GEM, NOTHING, BOMB, POTION, NOTHING, GEM};
            life = 70;
            energy = 45;
            SDL_memcpy(holds, NEW, sizeof holds);
            keep();
        }
        sound_play(S_CHEER, .7f, 1);
    }
    if (chosen != SAVES_NONE) {
        in_saves = false;
        ui_select(B_PLAY);
    }
}

/** @brief The options, over everything. */
static void draw_options(void) {
    float shown = motion(EASE_OUT, since_options += input.dt, 0, .2f);
    draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h, color_fade(COLOR_INK, .55f * shown));
    Rect area = rect_place(safe_area, SDL_min(safe_area.w - 48, 580), 540, .5f, .5f);
    come_begin(COME_GROW, area, shown);
    bool closed = ui_options(B_IN_OPTIONS, area);
    come_end();
    if (closed) {
        in_options = false;
        ui_select(B_OPTIONS);
    }
}

/** @brief Every picture. */
static void frame(void) {
    since_open += input.dt;
    screen_effects.shake = SDL_max(screen_effects.shake - input.dt * 30, 0);
    dress(); // here, because somebody can change it through the door
    const Look *l = &LOOKS[look];
    for (int i = 0; i < 24; i++) { // what is behind goes softly from one colour to the other
        draw_sharp_rect(view_area.x, view_area.y + view_area.h * (float)i / 24, view_area.w, view_area.h / 24 + 1,
            color_mix(color_hex(l->top), color_hex(l->bottom), (float)i / 23));
    }
    ui_block(in_options || in_saves || transition_busy());
    draw_all();
    ui_block(false);
    if (in_options) {
        draw_options();
    } else if (in_saves) {
        draw_saves();
    }
    transition_draw();
    game_quit = game_quit || input.back; // the options have already taken theirs
}

/** What the engine has to know about this game. */
static const Game INTERFACE = {
    .name = "Interface",
    .id = "dev.cindie.interface",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}, .tall = true},
    .audio = {.sounds = SOUNDS, .sound_count = SDL_arraysize(SOUNDS)},
    .controls = CONTROLS,
    .control_count = SDL_arraysize(CONTROLS),
    .start = start,
    .frame = frame,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    settings_add("look", &look, 0, STYLES - 1);
    return engine_run(&INTERFACE, argc, argv);
}
