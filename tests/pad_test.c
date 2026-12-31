/**
 * @file pad_test.c
 * @brief Tests of the gamepads, with one that SDL makes up: that any of them moves whoever plays alone, and that a held button is known.
 */
#include "base/window.h"
#include "check.h"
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
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    SDL_JoystickID id = SDL_AttachVirtualJoystick(&desc);
    check(id != 0, "a gamepad is plugged in");
    hear();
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
    SDL_Quit();
    return bad != 0;
}
