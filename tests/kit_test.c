/**
 * @file kit_test.c
 * @brief Tests of what every interface is made with: where things go, how they move, and whether they can be read.
 */
#include "base/controls.h"
#include "base/layout.h"
#include "base/save.h"
#include "base/settings.h"
#include "check.h"
#include "draw/motion.h"
#include "draw/prompts.h"
#include "draw/sprite.h"
#include "draw/transition.h"
#include "draw/widgets.h"
#include <string.h>

/** @brief Are they almost the same? */
static bool near(float a, float b) {
    return SDL_fabsf(a - b) < .01f;
}

/** @brief Cutting a screen into pieces. */
static void test_layout(void) {
    safe_area = view_area = (Rect){0, 0, 1280, 720};
    Rect screen = layout_screen(40), whole = screen;
    Rect top = rect_top(&screen, 90), left = rect_left(&screen, 280), right = rect_right(&screen, 200),
         low = rect_bottom(&screen, 100);
    check(near(top.w, whole.w) && near(left.y, 130) && near(right.x + right.w, 1240) && near(low.y + low.h, 680),
        "each piece is where it was cut from");
    check(near(screen.x, 320) && near(screen.w, 720) && near(screen.h, 450), "and what is left is the rest");
    Rect all = rect_left(&screen, 5000);
    check(near(all.w, 720) && near(screen.w, 0) && rect_top(&screen, -5).h == 0, "no more is cut than there is");
    Rect first = rect_cell(whole, 4, 3, 12, 0), last = rect_cell(whole, 4, 3, 12, 11);
    check(
        near(first.x, whole.x) && near(last.x + last.w, whole.x + whole.w) && near(last.y + last.h, whole.y + whole.h),
        "a grid fills its place exactly");
    Rect middle = rect_place(whole, 100, 50, .5f, .5f);
    check(near(rect_middle(middle).x, 640) && near(rect_middle(middle).y, 360),
        "and what is put in the middle is in the middle");
    design_size = (Vec2){720, 1280};
    check(layout_tall(), "a phone is tall");
    design_size = (Vec2){1280, 720};
    pixels_per_unit = .5f;
    check(layout_finger() > 90, "on a small screen, what is touched has to be bigger");
    pixels_per_unit = 1;
}

/** @brief The curves. */
static void test_motion(void) {
    bool ends = true, inside = true;
    for (int e = EASE_NONE; e <= EASE_SPRING; e++) {
        ends = ends && near(ease((Ease)e, 0), 0) && near(ease((Ease)e, 1), 1) && near(ease((Ease)e, -3), 0) &&
               near(ease((Ease)e, 7), 1);
        for (int i = 0; i <= 100; i++) {
            float v = ease((Ease)e, (float)i / 100);
            inside = inside && v > -.6f && v < 1.6f;
        }
    }
    check(ends, "all the curves start at 0 and end at 1");
    check(inside, "and none of them goes mad in the middle");
    check(
        near(motion(EASE_NONE, 1.5f, 1, 1), .5f) && motion(EASE_OUT, .5f, 1, 1) == 0 && motion(EASE_OUT, 9, 1, 0) == 1,
        "with a clock, it waits, goes and stays");
    check(near(motion_turn(2, 3), .1f) && motion_turn(99, 100) < .31f,
        "of a hundred things, the last one does not wait for long");
    float fast = 0, slow = 0;
    for (int i = 0; i < 240; i++) {
        fast = follow(fast, 100, 8, 1 / 240.f);
    }
    for (int i = 0; i < 30; i++) {
        slow = follow(slow, 100, 8, 1 / 30.f);
    }
    check(near(fast, slow), "following is the same on a slow computer and on a fast one");
    float shown = 0;
    int last = 0, steps = 0;
    while (last != 1234 && steps++ < 600) {
        int now = count_to(&shown, 1234, 1 / 60.f);
        steps = now < last ? 1000 : steps;
        last = now;
    }
    check(last == 1234 && steps < 120, "a number that runs always gets there, and in less than two seconds");
}

/** @brief Whether it can be read. */
static void test_colors(void) {
    check(near(color_contrast(COLOR_WHITE, color_hex(0x000000)), 21) && near(color_contrast(COLOR_BLUE, COLOR_BLUE), 1),
        "white on black is told apart the most, and a colour from itself, nothing");
    static const Uint32 PANELS[4] = {0xFFFBF4, 0x1A2338, 0x07180F, 0x10132B},
                        LETTERS[4] = {0x3B2F2A, 0xE8EEFF, 0x7DFFB0, 0xE6F4FF},
                        MAINS[4] = {0xC2452D, 0x5B8CFF, 0x2FE07F, 0x35E0FF};
    bool read = true;
    for (int i = 0; i < 4; i++) {
        UiStyle s = ui_style_from(color_hex(PANELS[i]), color_hex(LETTERS[i]), color_hex(MAINS[i]), COLOR_WHITE);
        read = read && color_contrast(s.letters, s.panel) >= 4.5f && color_contrast(s.quiet, s.panel) >= 4.5f &&
               color_contrast(s.on_accent, s.accent) >= 4.5f && color_contrast(s.letters, s.button) >= 4.5f;
    }
    check(read, "a style from four colours can be read, all of it");
    check(ui_style_from(COLOR_WHITE, COLOR_INK, color_hex(0xFFE066), COLOR_INK).on_accent.r < 60,
        "over something light, the letters are dark");
}

static int changes; ///< how many times the screen has changed

/** @brief The other screen. */
static void change(void) {
    changes++;
}

/** @brief A change that starts another one. */
static void change_and_go_on(void) {
    changes += 10;
    transition_start(TRANSITION_FADE, (Vec2){0, 0}, COLOR_INK, change);
}

/** @brief From one screen to another, without drawing it. */
static void test_transition(void) {
    changes = 0;
    transition_start(TRANSITION_FADE, (Vec2){0, 0}, COLOR_INK, change);
    check(transition_busy() && !changes, "while it is covered, the old screen is still there");
    transition_start(TRANSITION_FADE, (Vec2){0, 0}, COLOR_INK, change);
    check(changes == 1 && transition_busy(), "if another one is asked for, none of them is lost");
    changes = 0;
    transition_start(TRANSITION_FADE, (Vec2){0, 0}, COLOR_INK, change_and_go_on);
    transition_start(TRANSITION_FADE, (Vec2){0, 0}, COLOR_INK, change);
    check(changes == 12, "nor one that another one had just started");
}

/** @brief A blow whose last drawing is held. */
static void test_sprite(void) {
    static const float LASTS[3] = {.1f, .05f, .3f};
    static const Animation BLOW = {.count = 3, .once = true, .lasts = LASTS}, WALK = {.count = 4, .per_second = 8};
    Sprite s = {0};
    sprite_play(&s, &BLOW);
    bool early = sprite_update(&s, .09f);
    int first = sprite_drawing(&s);
    early = sprite_update(&s, .03f) || early;
    int second = sprite_drawing(&s);
    early = sprite_update(&s, .2f) || early;
    check(!early && first == 0 && second == 1 && sprite_drawing(&s) == 2, "each drawing lasts what it has to");
    check(sprite_update(&s, .2f) && sprite_drawing(&s) == 2, "and it ends when all of them have been seen");
    static const Animation NOTHING = {.count = 1, .once = true};
    sprite_play(&s, &NOTHING);
    bool ends = sprite_update(&s, .01f), again = sprite_update(&s, .01f);
    check(ends && !again, "one that lasts nothing also ends, and only once");
    sprite_play(&s, &WALK);
    sprite_update(&s, .55f);
    check(sprite_drawing(&s) == 0, "the others go round, all equally long");
}

static int asked; ///< how many times the game has been asked for a button

/** @brief A button of the game: only one of them. */
static float own_button(Prompt what, PromptWith with, const char *key, bool draws) {
    (void)with, (void)key, (void)draws;
    asked++;
    return what == PROMPT_OK ? 3 : 0;
}

/** @brief The buttons that a game draws on its own. */
static void test_own_prompts(void) {
    prompts_own = own_button;
    prompts_forced = WITH_XBOX;
    safe_area = view_area = (Rect){0, 0, 1280, 720};
    // out of what is seen: it is only wanted how wide they are
    check(near(prompt_draw(PROMPT_OK, NULL, -5000, 0, 20, COLOR_INK), 60) && asked > 0,
        "a game can draw a button of its own");
    prompts_own = NULL;
    prompts_forced = -1;
}

/** @brief A button that has not come in yet is not there, for anybody. */
static void test_hidden_button(void) {
    UiButton seen[4];
    const Rect area = {-5000, 0, 100, 50};
    ui_begin();
    ui_select(7);
    input.ok = true;
    bool pressed = ui_button(7, area, 0, COLOR_INK, COLOR_WHITE, 20, "Again", 0) ||
                   ui_pixel_button(7, area, 4, COLOR_INK, COLOR_WHITE, 20, "Again", 0) ||
                   ui_text_button(7, -5000, 0, 20, "Again", 0);
    input.ok = false;
    ui_end();
    check(!pressed && ui_buttons(seen, 4) == 0,
        "a button that has not come in cannot be pressed, nor selected, nor read");
}

/** @brief A number that counts gets there, also when it is so big that a float cannot tell one from the next. */
static void test_count(void) {
    static const int GOALS[] = {7, 5000, 600000, 2500000, 20000000, -3};
    static const int PICTURES[] = {60, 144, 500};
    int late = 0;
    for (size_t g = 0; g < SDL_arraysize(GOALS); g++) {
        for (size_t p = 0; p < SDL_arraysize(PICTURES); p++) {
            float shown = 0;
            int said = 0;
            for (int i = 0; i < PICTURES[p] * 5; i++) {
                said = count_to(&shown, GOALS[g], 1.f / (float)PICTURES[p]);
            }
            late += said != GOALS[g];
        }
    }
    check(!late, "whatever the score is, the one that is seen gets to it");
}

/** @brief What is under something else does nothing, though it is still the one that was selected. */
static void test_blocked(void) {
    int value = 5;
    ui_begin();
    ui_select(3);
    ui_slider(3, (Rect){0, 0, 400, 50}, "Music", &value, 0, 10);
    ui_end();
    ui_begin();
    ui_block(true);
    input.step_x = 1;
    ui_slider(3, (Rect){0, 0, 400, 50}, "Music", &value, 0, 10);
    bool still = value == 5 && input.step_x == 1; // the step is for what is on top
    ui_block(false);
    ui_slider(3, (Rect){0, 0, 400, 50}, "Music", &value, 0, 10);
    ui_end();
    check(still && value == 6, "a row that is blocked does not move, and the others do");
}

static int last_chosen; ///< what ui_saves() has just said

/** @brief One picture of the screen of the saved games, in which the button to erase the first row is pressed or not. */
static void saves_page(int from, bool press) {
    input.time += .016f;
    ui_begin();
    ui_select(51);
    input.ok = press;
    last_chosen = ui_saves(50, (Rect){0, 0, 640, 500}, from, 3, true);
    input.ok = false;
    ui_end();
}

/** @brief Nobody erases a saved game that they have not been asked about. */
static void test_saves(void) {
    static int coins = 5;
    static const SaveField KEPT[] = {SAVE_WHOLE("coins", &coins, 0, 9)};
    game_testing = true;
    for (int slot = 1; slot < 7; slot++) {
        save_write(slot, "here", KEPT, 1);
    }
    saves_page(1, false);
    saves_page(1, true); // are you sure, of the first one?
    saves_page(4, true); // and the page changes before the second press
    check(save_info(1).here && save_info(4).here, "what is asked of one page is not done in another one");
    saves_page(4, true);
    check(last_chosen == SAVES_NONE, "erasing one is not choosing it");
    check(!save_info(4).here && save_info(1).here, "asked and answered in the same one, it is erased");
    saves_page(1, false);
    saves_page(1, true);
    save_write(1, "another one", KEPT, 1); // the game saves on its own just then
    saves_page(1, true);
    check(save_info(1).here, "nor is it erased if it is not the one that was being looked at");
    for (int slot = 1; slot < 7; slot++) {
        save_erase(slot);
    }
    game_testing = false;
}

/** @brief One picture of a slider from 0 to 10, with the mouse in a place of its track. */
static int slid(int value, float x, bool click, bool down, bool blocked) {
    input.mouse = (Vec2){x, 25};
    input.mouse_moved = true;
    input.click = click;
    input.mouse_down = down;
    input.mouse_up = click && !down;
    ui_begin();
    ui_slider(3, (Rect){0, 0, 400, 50}, "Music", &value, 0, 10); // the mouse gets to it in one picture
    ui_end();
    ui_begin();
    ui_block(blocked);
    ui_slider(3, (Rect){0, 0, 400, 50}, "Music", &value, 0, 10);
    ui_block(false);
    ui_end();
    input.click = input.mouse_down = input.mouse_up = input.mouse_moved = false;
    return value;
}

/** @brief A number that is dragged. Its track goes from 200 to 324. */
static void test_slider(void) {
    check(slid(8, 200, true, false, false) == 0 && slid(8, 324, true, false, false) == 10,
        "a click that is over in the same picture also moves it");
    check(slid(8, 262, true, true, false) == 5 && slid(5, 300, false, true, false) == 8,
        "and it goes after the mouse while it is held");
    slid(8, 300, false, false, false);
    check(slid(8, 200, false, true, false) == 8, "but not if it was not taken from it");
    slid(8, 262, true, true, false); // it is held, and its screen goes away
    input.mouse = (Vec2){300, 25};
    ui_begin();
    ui_end();
    ui_begin();
    ui_end();
    check(slid(5, 300, false, true, false) == 5, "nor if it went away while it was being moved, and comes back");
    float hot, press;
    input.click = input.mouse_down = true;
    input.mouse = (Vec2){10, 10};
    ui_begin();
    ui_area(9, (Rect){0, 0, 20, 20}, &hot, &press);
    ui_end();
    input.click = input.mouse_down = false;
    input.mouse_up = true; // it is let go when that button is not there
    ui_begin();
    ui_end();
    input.mouse_up = false;
    input.mouse_down = true; // and something else is pressed, and let go over it
    ui_begin();
    ui_end();
    input.mouse_down = false;
    input.mouse_up = true;
    ui_begin();
    bool pressed = ui_area(9, (Rect){0, 0, 20, 20}, &hot, &press);
    ui_end();
    input.mouse_up = false;
    check(!pressed, "a button that went away while it was held is not pressed when it comes back");
    input.mouse = (Vec2){-999, -999};
}

/** @brief What a screen was doing when it was closed is not what it does when it is opened again. */
static void test_closed(void) {
    static char name[8] = "ann";
    const Rect row = {0, 0, 400, 50};
    input.using_keys = false;
    input.mouse = (Vec2){300, 25};
    input.mouse_moved = input.click = input.mouse_up = true;
    for (int i = 0; i < 2; i++) {
        ui_begin();
        ui_field(5, row, "Name", name, sizeof name, false);
        ui_end();
        input.mouse_moved = false;
    }
    input.click = input.mouse_up = false;
    input.mouse = (Vec2){-999, -999};
    for (int i = 0; i < 3; i++) { // another screen
        ui_begin();
        ui_end();
    }
    ui_select(99);
    SDL_strlcpy(input.typed, "xyz", sizeof input.typed);
    ui_begin();
    ui_field(5, row, "Name", name, sizeof name, false);
    ui_end();
    input.typed[0] = 0;
    check(!strcmp(name, "ann"), "nobody writes in a field of a screen that has just come out");
    static const Control ONE[] = {{"jump", SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_SOUTH, false}};
    static UiButton buttons[64];
    controls_setup(ONE, 1);
    const Rect area = {0, 0, 640, 600};
    for (int i = 0; i < 3; i++) { // the options, and from there, the controls
        ui_begin();
        ui_select(207);
        input.ok = i == 1;
        ui_options(200, area);
        input.ok = false;
        ui_end();
    }
    int in_controls = 0, in_options = 0;
    for (int i = ui_buttons(buttons, 64) - 1; i >= 0; i--) {
        in_controls += buttons[i].id >= 9000;
    }
    ui_begin(); // the game closes all of it
    ui_end();
    ui_begin();
    ui_end();
    ui_begin();
    ui_options(200, area);
    ui_end();
    for (int i = ui_buttons(buttons, 64) - 1; i >= 0; i--) {
        in_options += buttons[i].id >= 200 && buttons[i].id < 240;
    }
    check(in_controls > 0 && in_options > 0,
        "the options open at their beginning, though they were closed from the controls");
    controls_setup(NULL, 0);
}

/** @brief A text without a single place to cut it, just as long as what is looked at. */
static void test_long_word(void) {
    int wrong = 0;
    for (int n = 500; n < 515; n++) {
        static char text[1200];
        float high[2];
        for (int after = 0; after < 2; after++) { // what is behind its end is not looked at
            SDL_memset(text, after ? 'b' : 0, sizeof text - 1);
            SDL_memset(text, 'a', (size_t)n);
            text[n] = 0;
            high[after] = text_block(FONT_REGULAR, 20, 0, 0, 300, ALIGN_LEFT, COLOR_INK, text, 0);
        }
        wrong += high[0] != high[1];
    }
    check(!wrong, "a word of any length ends where it ends");
}

/** @brief All the tests of the kit. */
int main(int argc, char **argv) {
    (void)argc, (void)argv;
    test_layout();
    test_motion();
    test_colors();
    test_transition();
    test_sprite();
    test_hidden_button();
    test_saves();
    test_slider();
    test_closed();
    test_long_word();
    test_blocked();
    test_count();
    test_own_prompts();
    return bad != 0;
}
