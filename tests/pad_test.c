/**
 * @file pad_test.c
 * @brief Tests of the gamepads, with one that SDL makes up: that any of them moves whoever plays alone, and that a held button is known. Also
 * of the fingers.
 */
#include "base/settings.h"
#include "base/window.h"
#include "check.h"
#include "draw/prompts.h"
#include "draw/ui.h"
#include "base/controls.h"
#include "graphics/screen.h"
#include "run/input.h"
#include <string.h>

/** @brief Gives the engine what has happened, as in each picture. */
static void hear(void) {
    SDL_Event e;
    input_clear();
    while (SDL_PollEvent(&e)) {
        input_event(&e);
    }
}

/** @brief Moves what the made up gamepad has. */
static void push(SDL_Joystick *pad, float x, float y, bool south) {
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, (Sint16)(x * 32767));
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTY, (Sint16)(y * 32767));
    SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_SOUTH, south);
    SDL_UpdateJoysticks();
    hear();
}

/** @brief Plugs in a made up gamepad of a brand. */
static SDL_JoystickID plug(Uint16 vendor, Uint16 product) {
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    desc.vendor_id = vendor;
    desc.product_id = product;
    SDL_JoystickID id = SDL_AttachVirtualJoystick(&desc);
    hear();
    return id;
}

/** @brief The buttons that are drawn are those of what is in the hands. */
static void test_prompts(void) {
    static const struct {
        Uint16 vendor, product;
        PromptWith with;
        const char *name;
    } BRANDS[] = {{0x054C, 0x0CE6, WITH_PLAYSTATION, "with a DualSense, crosses and circles"},
        {0x045E, 0x02EA, WITH_XBOX, "with one of Xbox, its letters"},
        {0x057E, 0x2009, WITH_NINTENDO, "with one of Nintendo, its letters the other way round"},
        {0x1234, 0x5678, WITH_GAMEPAD, "with an unknown one, where the button is"}};

    check(prompts_with() == WITH_KEYBOARD, "with nothing plugged in, keys are drawn");
    for (size_t i = 0; i < SDL_arraysize(BRANDS); i++) {
        SDL_JoystickID id = plug(BRANDS[i].vendor, BRANDS[i].product);
        bool waits = prompts_with() == WITH_KEYBOARD; // to be plugged in is not to be used
        push(SDL_GetJoystickFromID(id), 0, 0, true);
        check(waits && prompts_with() == BRANDS[i].with, BRANDS[i].name);
        SDL_DetachVirtualJoystick(id);
        hear();
    }
    SDL_JoystickID id = plug(0x054C, 0x0CE6);
    push(SDL_GetJoystickFromID(id), 0, 0, true);
    SDL_PushEvent(&(SDL_Event){.motion = {.type = SDL_EVENT_MOUSE_MOTION, .x = 5, .y = 5}});
    hear();
    check(prompts_with() == WITH_PLAYSTATION, "to move the mouse without meaning it changes nothing");
    SDL_PushEvent(&(SDL_Event){.key = {.type = SDL_EVENT_KEY_DOWN, .key = SDLK_A}});
    hear();
    check(prompts_with() == WITH_KEYBOARD, "but a key does");
    push(SDL_GetJoystickFromID(id), .02f, 0, false);
    check(prompts_with() == WITH_KEYBOARD, "a stick that is not quite still does not take it back");
    push(SDL_GetJoystickFromID(id), 1, 0, false);
    check(prompts_with() == WITH_PLAYSTATION, "and moving it does");
    SDL_DetachVirtualJoystick(id);
    hear();
    check(prompts_with() == WITH_KEYBOARD, "if it is unplugged, the keys come back");
}

/** @brief A finger, in design units. */
static void finger(Uint32 type, float x, float y) {
    SDL_PushEvent(&(SDL_Event){.tfinger = {.type = type, .touchID = 1, .fingerID = 7, .x = x / 1280, .y = y / 720}});
    hear();
}

/** @brief A finger plays without the game having to say anything, and a button is always a button. */
static void test_fingers(void) {
    const Rect button = {900, 300, 200, 100};
    view_area = (Rect){0, 0, 1280, 720};
    ui_begin();
    input_move();
    finger(SDL_EVENT_FINGER_DOWN, 200, 400);
    finger(SDL_EVENT_FINGER_MOTION, 300, 400);
    check(input_move().x > .9f && !input.ok, "if the game asks where to go, a finger on the left is a stick");
    finger(SDL_EVENT_FINGER_UP, 300, 400);
    check(input_move().x == 0, "until it is lifted");
    finger(SDL_EVENT_FINGER_DOWN, 1000, 350);
    bool held = input.ok && input.ok_down;
    finger(SDL_EVENT_FINGER_UP, 1000, 350);
    check(held && !input.ok_down, "and on the right, the button");
    ui_begin();
    ui_area(1, button, NULL, NULL);
    finger(SDL_EVENT_FINGER_DOWN, 1000, 350);
    held = input.ok;
    finger(SDL_EVENT_FINGER_UP, 1000, 350);
    finger(SDL_EVENT_FINGER_DOWN, 1200, 600);
    check(!held && input.ok, "but if it touches one of the screen, only that one is pressed");
    finger(SDL_EVENT_FINGER_UP, 1200, 600);
    touch_plays = TOUCH_NOTHING;
    finger(SDL_EVENT_FINGER_DOWN, 1200, 600);
    check(!input.ok, "a game that is played by dragging can say that it does not want any of that");
    finger(SDL_EVENT_FINGER_UP, 1200, 600);
    touch_plays = TOUCH_AUTO;
}

/** @brief A finger as the mouse that SDL also makes of it, without waiting for a picture. */
static void tap(bool down) {
    if (down) {
        input_event(
            &(SDL_Event){.motion = {.type = SDL_EVENT_MOUSE_MOTION, .which = SDL_TOUCH_MOUSEID, .x = 100, .y = 50}});
    }
    input_event(&(SDL_Event){.button = {.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP,
                                 .which = SDL_TOUCH_MOUSEID,
                                 .button = SDL_BUTTON_LEFT,
                                 .down = down}});
}

/** @brief Fingers that are quicker than the pictures, and a screen that is curved. */
static void test_quick_fingers(void) {
    static const Control JUMPS[] = {{"jump", SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_SOUTH, false}};
    const Rect all = {view_area.x - 1000, view_area.y - 1000, 4000, 4000};
    for (int apart = 0; apart < 2; apart++) { // the second one starts when the first one ends, or a picture later
        int hits = 0;
        ui_begin();
        ui_area(1, all, NULL, NULL);
        ui_end();
        for (int i = 0; i < 8; i++) {
            input_before();
            input_clear();
            if (i == 0) {
                tap(true);
            }
            if (i == 2) {
                tap(false);
            }
            if (i == 2 + apart) {
                tap(true);
            }
            if (i == 5) {
                tap(false);
            }
            ui_begin();
            hits += ui_area(1, all, NULL, NULL);
            ui_end();
        }
        check(hits == 2,
            apart ? "two taps are two presses" : "also if the second starts in the picture where the first ends");
    }
    controls_setup(JUMPS, 1);
    ui_begin();
    ui_end();
    ui_begin();
    input_move();
    input_clear();
    const SDL_TouchFingerEvent at = {.touchID = 1, .fingerID = 9, .x = .2f, .y = .5f};
    SDL_Event e = {.tfinger = at};
    e.type = SDL_EVENT_FINGER_DOWN;
    input_event(&e);
    e.type = SDL_EVENT_FINGER_UP;
    input_event(&e);
    check(
        input.ok && control_pressed(0) && !control_down(0), "a quick tap on the side of the stick is the main control");
    input_clear();
    check(!control_pressed(0) && !control_down(0), "only once");
    controls_setup(NULL, 0);
    screen_effects.curve = 1;
    touch_plays = TOUCH_PLAYS;
    Vec2 seen = gfx_from_part(.985f, .975f);
    ui_begin();
    ui_area(1, (Rect){seen.x - 10, seen.y - 10, 11, 11}, NULL, NULL);
    finger(SDL_EVENT_FINGER_DOWN, .985f * 1280, .975f * 720);
    bool outside = input.ok;
    finger(SDL_EVENT_FINGER_UP, .985f * 1280, .975f * 720);
    screen_effects.curve = 0;
    touch_plays = TOUCH_AUTO;
    check(!outside, "on a curved screen, a finger touches what is seen under it");
}

/** @brief How many steps a stick gives in five seconds. */
static int steps_at(int pictures) {
    SDL_Event e = {.gaxis = {.type = SDL_EVENT_GAMEPAD_AXIS_MOTION, .which = 50, .axis = SDL_GAMEPAD_AXIS_LEFTY}};
    e.gaxis.value = 32000;
    input_clear();
    input_event(&e);
    int steps = input.step_y != 0;
    for (int i = 0; i < pictures * 5; i++) {
        input_clear();
        input_repeat(1.f / (float)pictures);
        steps += input.step_y != 0;
    }
    e.gaxis.value = 0;
    input_event(&e);
    input_clear();
    return steps;
}

/** @brief What is written and taken away in the same picture. */
static void test_erase(void) {
    const SDL_Event back = {
        .key = {.type = SDL_EVENT_KEY_DOWN, .key = SDLK_BACKSPACE, .scancode = SDL_SCANCODE_BACKSPACE, .down = true}};
    input_clear();
    input.typing = true;
    input_event(&(SDL_Event){.text = {.type = SDL_EVENT_TEXT_INPUT, .text = "a\xC3\xB1"}});
    input_event(&back);
    check(!strcmp(input.typed, "a") && !input.erased, "a letter that is taken away at once is the one just written");
    input_event(&back);
    input_event(&back);
    check(!input.typed[0] && input.erased == 1, "and then, the ones of before");
    input.typing = false;
    input_clear();
}

/** @brief All the tests of the gamepads. */
int main(int argc, char **argv) {
    (void)argc, (void)argv;
    static const Game NO_GAME = {.name = "test"};
    input_game(&NO_GAME);
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1"); // there is no window here
    if (!SDL_Init(SDL_INIT_GAMEPAD | SDL_INIT_EVENTS)) {
        printf("FAIL %s\n", SDL_GetError());
        return 1;
    }
    SDL_JoystickID id = plug(0, 0);
    check(id != 0, "a gamepad is plugged in");
    ui_begin();
    view_area = (Rect){0, 0, 1280, 720};
    finger(SDL_EVENT_FINGER_DOWN, 200, 400);
    check(input.ok, "with only one thing to do, all the screen is the button");
    finger(SDL_EVENT_FINGER_UP, 200, 400);
    SDL_Joystick *pad = SDL_GetJoystickFromID(id);
    check(pad != NULL, "and the engine opens it");
    if (!pad) {
        return 1;
    }
    push(pad, 0, 0, false);
    Vec2 v = input_move();
    check(v.x == 0 && v.y == 0, "at rest, nobody moves");
    push(pad, 1, 0, false);
    v = input_move();
    check(v.x > .99f && input_stick(0).x == 0 && input_stick((int)id).x > .99f,
        "its stick moves whoever plays alone, and only its own player if there are several");
    push(pad, .18f, 0, false);
    float still = input_move().x;
    push(pad, .24f, 0, false);
    float slowly = input_move().x;
    push(pad, .7f, .7f, false);
    v = input_move();
    check(still == 0 && slowly > .02f && slowly < .1f && v.x > .69f && v.x < .72f,
        "one can walk slowly with it, and it goes all the way though it does not reach its edge");
    push(pad, 1, 0, false);
    game_testing = true;
    float alone = input_move().x;
    input_by_person = true; // an agent has opened a window for somebody
    float with_hands = input_move().x;
    test_stick[0] = (Vec2){-1, 0};
    float by_agent = input_stick(0).x;
    test_stick[0] = (Vec2){0, 0};
    game_testing = input_by_person = false;
    check(alone == 0 && with_hands > .9f && by_agent < -.9f,
        "in a test its gamepads do not count, unless there is a window for somebody, who can play too");
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, -32767);
    push(pad, 0, 0, false);
    v = input_look();
    check(v.y < -.99f && input_move().x == 0, "the right one is for looking, and does not move anybody");
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY, 0);
    push(pad, 1, 1, false);
    v = input_move();
    check(v.x * v.x + v.y * v.y < 1.01f && v.x > .7f, "in diagonal it is not faster");
    push(pad, 0, 0, true);
    check(input.ok && input.ok_down, "its lower button is ok");
    push(pad, 0, 0, true);
    check(!input.ok && input.ok_down, "which is only pressed once, but is still held");
    push(pad, 0, 0, false);
    check(!input.ok_down, "until it is let go");
    push(pad, 0, 0, true);
    SDL_DetachVirtualJoystick(id);
    hear();
    v = input_move();
    check(!input.ok_down && v.x == 0, "if it is unplugged, nothing stays held");
    test_prompts();
    test_fingers();
    test_quick_fingers();
    test_erase();
    int slow = steps_at(10), fast = steps_at(120);
    check(slow > 30 && SDL_abs(slow - fast) <= 1,
        "a stick that is held gives as many steps with any number of pictures a second");
    SDL_Quit();
    return bad != 0;
}
