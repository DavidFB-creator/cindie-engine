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
#include "run/input.h"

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
    SDL_Quit();
    return bad != 0;
}
