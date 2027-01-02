/**
 * @file controls_test.c
 * @brief Tests of the controls that the player can change: that they are used, chosen, never lost, and kept; and of how a gamepad shakes.
 */
#include "base/controls.h"
#include "base/settings.h"
#include "draw/ui.h"
#include "base/window.h"
#include "check.h"
#include "run/input.h"
#include <string.h>

/** @brief What can be done in this test. */
enum { JUMP, RUN, SHOOT, COUNT };

static const Control CONTROLS[COUNT] = {{"jump", SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_SOUTH, false},
    {"run", SDL_SCANCODE_LSHIFT, CONTROL_TRIGGER_RIGHT, true},
    {"shoot", CONTROL_MOUSE_LEFT, SDL_GAMEPAD_BUTTON_WEST, false}};

/** @brief A key goes down or up, at the beginning of a picture. */
static void key(SDL_Scancode code, bool down) {
    input_clear();
    input_event(
        &(SDL_Event){.key = {.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP, .scancode = code, .down = down}});
}

/** @brief The same with a button of a gamepad. */
static void button(int which, bool down) {
    input_clear();
    input_event(&(SDL_Event){.gbutton = {.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP,
                                 .button = (Uint8)which,
                                 .down = down}});
}

/** @brief The same with one of the mouse. */
static void mouse(int which, bool down) {
    input_clear();
    input_event(&(SDL_Event){.button = {.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP,
                                 .button = (Uint8)which,
                                 .down = down}});
}

/** @brief And how far a trigger is. */
static void trigger(Sint16 far) {
    input_clear();
    input_event(&(SDL_Event){
        .gaxis = {.type = SDL_EVENT_GAMEPAD_AXIS_MOTION, .axis = SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, .value = far}});
}

/** @brief Pressing and letting go. */
static void test_use(void) {
    key(SDL_SCANCODE_SPACE, true);
    check(control_pressed(JUMP) && control_down(JUMP) && !control_pressed(RUN), "its key does it, and only it");
    input_clear();
    check(!control_pressed(JUMP) && control_down(JUMP), "it is pressed once, and held until it is let go");
    key(SDL_SCANCODE_SPACE, false);
    check(!control_down(JUMP), "and then it is not");
    trigger(5000);
    bool early = control_down(RUN);
    trigger(30000);
    check(!early && control_pressed(RUN), "a trigger is a button when it is pulled enough");
    trigger(31000);
    check(!control_pressed(RUN) && control_down(RUN), "and it is only pressed once");
    trigger(0);
    mouse(SDL_BUTTON_LEFT, true);
    check(control_pressed(SHOOT), "the mouse can also be one");
    mouse(SDL_BUTTON_LEFT, false);
    key(SDL_SCANCODE_SPACE, true);
    input_event(&(SDL_Event){.type = SDL_EVENT_WINDOW_FOCUS_LOST});
    check(!control_down(JUMP), "if another window comes in front, nothing stays held");
    check(!control_pressed(-9) && !control_down(COUNT) && !control_name(99)[0], "one that does not exist is nothing");
}

/** @brief Choosing others. */
static void test_change(void) {
    int which;
    bool pad;
    control_change(JUMP, false);
    check(control_waits(&which, &pad) && which == JUMP && !pad, "one is waited for");
    key(SDL_SCANCODE_K, true);
    check(control_key(JUMP) == SDL_SCANCODE_K && !control_pressed(JUMP) && !control_waits(&which, &pad),
        "the next key is its own from then on, and is not used for anything else");
    key(SDL_SCANCODE_K, false);
    key(SDL_SCANCODE_SPACE, true);
    bool old = control_pressed(JUMP);
    key(SDL_SCANCODE_SPACE, false);
    key(SDL_SCANCODE_K, true);
    check(!old && control_pressed(JUMP), "the old one does nothing now");
    key(SDL_SCANCODE_K, false);
    control_change(RUN, false);
    key(SDL_SCANCODE_K, true);
    check(control_key(RUN) == SDL_SCANCODE_K && control_key(JUMP) == SDL_SCANCODE_LSHIFT,
        "if another one had it, they change places: none is left without");
    control_change(CONTROL_UP, false);
    key(SDL_SCANCODE_ESCAPE, true);
    check(control_key(CONTROL_UP) == SDL_SCANCODE_W && !control_waits(&which, &pad) && !input.back,
        "Esc leaves it as it was, and does not close the menu");
    control_change(JUMP, true);
    key(SDL_SCANCODE_P, true);
    check(control_waits(&which, &pad) && control_key(JUMP) == SDL_SCANCODE_LSHIFT, "a key is not a button");
    button(SDL_GAMEPAD_BUTTON_START, true);
    check(!control_waits(&which, &pad) && control_button(JUMP) == SDL_GAMEPAD_BUTTON_SOUTH,
        "the pause is always the pause");
    control_change(JUMP, true);
    mouse(SDL_BUTTON_LEFT, true);
    check(!control_waits(&which, &pad), "who has no gamepad gets out with the mouse");
    mouse(SDL_BUTTON_LEFT, false);
    control_change(JUMP, true);
    trigger(30000);
    check(control_button(JUMP) == CONTROL_TRIGGER_RIGHT && control_button(RUN) == SDL_GAMEPAD_BUTTON_SOUTH,
        "a trigger can be chosen");
    trigger(0);
    controls_reset();
    check(control_key(JUMP) == SDL_SCANCODE_SPACE && control_button(RUN) == CONTROL_TRIGGER_RIGHT,
        "and all goes back to how it was");
}

/** @brief The button for going back, when it is also of the game. */
static void test_back(void) {
    control_change(JUMP, true);
    button(SDL_GAMEPAD_BUTTON_EAST, true);
    button(SDL_GAMEPAD_BUTTON_EAST, false);
    button(SDL_GAMEPAD_BUTTON_EAST, true);
    check(input.back, "in a menu, which asks for nothing, it goes back");
    check(control_pressed(JUMP) && !input.back, "but if the game asks for it, it jumps and does not go back");
    button(SDL_GAMEPAD_BUTTON_EAST, false);
    controls_reset();
}

/** @brief A press that is over before the picture, and the key for going back. */
static void test_short_back(void) {
    control_change(JUMP, true);
    button(SDL_GAMEPAD_BUTTON_EAST, true);
    button(SDL_GAMEPAD_BUTTON_EAST, false);
    button(SDL_GAMEPAD_BUTTON_EAST, true);
    input_event(&(SDL_Event){.gbutton = {.type = SDL_EVENT_GAMEPAD_BUTTON_UP, .button = SDL_GAMEPAD_BUTTON_EAST}});
    check(control_pressed(JUMP) && !input.back, "pressed and let go at once, it jumps, and does not go back either");
    button(SDL_GAMEPAD_BUTTON_EAST, true);
    input_event(&(SDL_Event){
        .key = {.type = SDL_EVENT_KEY_DOWN, .scancode = SDL_SCANCODE_ESCAPE, .key = SDLK_ESCAPE, .down = true}});
    check(control_pressed(JUMP) && input.back, "but the key for going back does, whatever the gamepad is doing");
    button(SDL_GAMEPAD_BUTTON_EAST, false);
    controls_reset();
}

/** @brief A trigger of one of the gamepads. */
static void pull(SDL_JoystickID which, Sint16 far) {
    input_event(&(SDL_Event){.gaxis = {.type = SDL_EVENT_GAMEPAD_AXIS_MOTION,
                                 .which = which,
                                 .axis = SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,
                                 .value = far}});
}

/** @brief Several gamepads, and those that come and go. */
static void test_pads(void) {
    input_clear();
    pull(1, 20000);
    input_event(&(SDL_Event){.gdevice = {.type = SDL_EVENT_GAMEPAD_REMOVED, .which = 1}});
    check(!control_down(RUN), "if it is unplugged, its trigger is not held any more");
    input_clear();
    pull(2, 20000);
    check(control_pressed(RUN) && control_down(RUN), "and the one of another gamepad works from the first time");
    input_clear();
    pull(3, 20000);
    check(control_pressed(RUN), "two of them at once are two presses");
    pull(2, 0);
    check(control_down(RUN), "and if one lets go, the other one still holds it");
    input_event(&(SDL_Event){.gdevice = {.type = SDL_EVENT_GAMEPAD_REMOVED, .which = 2}});
    check(control_down(RUN), "also if that one goes away");
    input_event(&(SDL_Event){.type = SDL_EVENT_WINDOW_FOCUS_LOST});
    input_clear();
    pull(3, 21000);
    check(!control_down(RUN) && !control_pressed(RUN), "coming back to the window with it pulled is not pulling it");
    pull(3, 0);
    pull(3, 20000);
    check(control_pressed(RUN) && control_down(RUN), "until it is let go and pulled again");
    pull(3, 0);
    key(SDL_SCANCODE_SPACE, true);
    input_event(&(SDL_Event){.gdevice = {.type = SDL_EVENT_GAMEPAD_REMOVED, .which = 3}});
    check(control_down(JUMP), "and what is held with the keys does not depend on any gamepad");
    key(SDL_SCANCODE_SPACE, false);
}

/** @brief Who cannot hold a button. */
static void test_once(void) {
    key(SDL_SCANCODE_LSHIFT, true); // once, before choosing it
    key(SDL_SCANCODE_LSHIFT, false);
    settings.press_once = 1;
    check(!control_down(RUN), "choosing it does not start anything by itself");
    key(SDL_SCANCODE_LSHIFT, true);
    key(SDL_SCANCODE_LSHIFT, false);
    check(control_down(RUN), "what holds goes on after it is let go");
    key(SDL_SCANCODE_LSHIFT, true);
    key(SDL_SCANCODE_LSHIFT, false);
    check(!control_down(RUN), "until it is pressed again");
    key(SDL_SCANCODE_SPACE, true);
    key(SDL_SCANCODE_SPACE, false);
    check(!control_down(JUMP), "and the others are as always");
    settings.press_once = 0;
}

/** @brief What is held while the controls change is not held for ever. */
static void test_change_held(void) {
    controls_reset();
    control_change(RUN, true);
    button(SDL_GAMEPAD_BUTTON_NORTH, true);
    button(SDL_GAMEPAD_BUTTON_NORTH, false);
    button(SDL_GAMEPAD_BUTTON_NORTH, true); // held, and with it "as before" is chosen
    bool held = control_down(RUN);
    controls_reset();
    button(SDL_GAMEPAD_BUTTON_NORTH, false);
    input_clear();
    check(held && !control_down(RUN), "a button that is held while all goes back to how it was is let go");
    control_change(JUMP, false);
    key(SDL_SCANCODE_J, true);
    key(SDL_SCANCODE_J, false);
    key(SDL_SCANCODE_J, true);
    held = control_down(JUMP);
    controls_reset();
    key(SDL_SCANCODE_J, false);
    input_clear();
    check(held && !control_down(JUMP), "and a key, too");
}

/** @brief What is chosen is there the next time, and what is written wrong is not believed. */
static void test_kept(void) {
    const char *folder = "controls_test_files";
    char base[64];
    SDL_CreateDirectory(folder);
    SDL_snprintf(base, sizeof base, "%s/", folder);
    game_testing = false;
    settings_load(base);
    control_change(JUMP, false);
    key(SDL_SCANCODE_J, true);
    key(SDL_SCANCODE_J, false);
    control_change(SHOOT, true);
    button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true);
    button(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false);
    game_testing = true;
    controls_reset();
    game_testing = false;
    settings_load(base);
    check(control_key(JUMP) == SDL_SCANCODE_J && control_button(SHOOT) == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,
        "what was chosen is there the next time");
    player_file_write("settings.txt", "key.jump 99999\nbutton.jump -40\n");
    settings_load(base);
    check(control_key(JUMP) <= CONTROL_MOUSE_RIGHT && control_button(JUMP) >= -1 && control_says(JUMP) &&
              control_reads(JUMP, true),
        "and a file with nonsense breaks nothing");
    game_testing = true;
    controls_reset();
    SDL_RemovePath("controls_test_files/settings.txt");
    SDL_RemovePath(folder);
}

static int shaken_low = -1, shaken_high = -1; ///< how the made up gamepad has been told to shake

/** @brief It has been told to. */
static bool SDLCALL shake(void *data, Uint16 low, Uint16 high) {
    (void)data;
    shaken_low = low, shaken_high = high;
    return true;
}

/** @brief How much a gamepad shakes. */
static void test_rumble(void) {
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    desc.Rumble = shake;
    SDL_JoystickID id = SDL_AttachVirtualJoystick(&desc);
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        input_event(&e);
    }
    game_testing = false;
    input_rumble(0, 1, .5f, .1f);
    check(shaken_low == 65535 && SDL_abs(shaken_high - 32767) < 3, "a gamepad shakes as much as it is told");
    settings.rumble = 5;
    input_rumble((int)id, 1, 0, .1f);
    check(SDL_abs(shaken_low - 32767) < 3, "and less if the player wants less");
    settings.rumble = 0;
    input_rumble(0, 1, 1, .1f);
    check(shaken_low == 0, "or nothing");
    settings.rumble = 10;
    shaken_low = -1;
    input_rumble((int)id + 7, 1, 1, .1f);
    check(shaken_low == -1, "only the one that is asked for");
    game_testing = true;
    SDL_DetachVirtualJoystick(id);
}

/** @brief All the tests of the controls. */
int main(int argc, char **argv) {
    (void)argc, (void)argv;
    static const Game NO_GAME = {.name = "test"};
    game_testing = true;
    input_game(&NO_GAME);
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1"); // there is no window here
    if (!SDL_Init(SDL_INIT_GAMEPAD | SDL_INIT_EVENTS)) {
        printf("FAIL %s\n", SDL_GetError());
        return 1;
    }
    controls_setup(CONTROLS, COUNT);
    test_use();
    test_change();
    test_back();
    test_short_back();
    test_pads();
    test_once();
    test_change_held();
    test_kept();
    test_rumble();
    SDL_Quit();
    return bad != 0;
}
