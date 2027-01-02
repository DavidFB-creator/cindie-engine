/**
 * @file window.c
 * @brief The window, and where the sticks of the gamepads point.
 */
#include "base/window.h"
#include "base/controls.h"
#include "base/settings.h"
#include "graphics/gfx.h"
#include <SDL3/SDL.h>

SDL_Window *main_window;
TouchPad touch_pad;
Vec2 test_stick[16];
bool input_by_person;
Touch touch_plays;
static int move_asked = -9; ///< the last picture in which somebody wanted to know where to go

/** @brief Applies the window settings: full screen and sync. */
void window_apply(void) {
#if defined SDL_PLATFORM_ANDROID || defined SDL_PLATFORM_IOS
    SDL_SetWindowFullscreen(main_window, true); // on a phone there is nothing else to see
#else
    SDL_SetWindowFullscreen(main_window, settings.fullscreen);
#endif
    gfx_set_vsync(settings.vsync);
}

/** @brief See window.h. */
float window_hz(void) {
    const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(main_window));
    return m ? m->refresh_rate : 0;
}

/** Windows wakes up late: it is asked for this much before, in nanoseconds, and the rest is waited awake. */
#define WAKE_NS 1000000ull

/** @brief See window.h. The pictures are counted from the one before, so the average is exactly the limit. */
void window_pace(void) {
    static Uint64 due; // when the next picture is due
    if (!settings.fps_limit) {
        return;
    }
    double most = settings.fps_limit;
    if (settings.vsync && SDL_fabs(most - window_hz()) < 1) {
        most += 1; // the screen already sets the pace: two clocks almost alike would skip a picture now and then
    }
    Uint64 now = SDL_GetTicksNS(), step = (Uint64)(1e9 / most);
    if (due > now && due - now <= step) {
        if (due - now > WAKE_NS) {
            SDL_DelayNS(due - now - WAKE_NS);
        }
        while (SDL_GetTicksNS() < due) {
            SDL_CPUPauseInstruction();
        }
        due += step;
    } else { // on time or late, and after a pause the lost ones are not made up for
        due = now - due < step ? due + step : now + step;
    }
}

/** How far from its middle a stick at rest can be, which is never exactly there. */
#define REST .2f
/** From where it is taken as pushed all the way: an old one does not reach its edge. */
#define EDGE .95f

/**
 * @brief Where a stick of a gamepad points, from 0 to 1. Just out of its rest it is nearly nothing, and not a fifth: then one can also walk slowly.
 */
static Vec2 where_it_points(SDL_Gamepad *pad, SDL_GamepadAxis across, SDL_GamepadAxis down) {
    Vec2 v = {SDL_GetGamepadAxis(pad, across) / 32767.f, SDL_GetGamepadAxis(pad, down) / 32767.f};
    float far = SDL_sqrtf(v.x * v.x + v.y * v.y);
    if (far <= REST) {
        return (Vec2){0, 0};
    }
    float much = SDL_min((far - REST) / (EDGE - REST), 1);
    return (Vec2){v.x / far * much, v.y / far * much};
}

/** @brief Are the gamepads that are plugged in of anybody? In a test without a window, no: it has to come out the same everywhere. */
static bool pads_count(void) {
    return !game_testing || input_by_person;
}

/** @brief Where a stick points right now. */
Vec2 input_stick(int dev) {
    if (game_testing && (!input_by_person || test_stick[dev & 15].x != 0 || test_stick[dev & 15].y != 0)) {
        return test_stick[dev & 15];
    }
    if (!dev && touch_pad.held) {
        return (Vec2){touch_pad.x, touch_pad.y};
    }
    if (!dev) {
        // the arrows are always there, whatever has been chosen: nobody is left without moving
        const bool *k = SDL_GetKeyboardState(NULL);
        if (SDL_TextInputActive(main_window)) {
            return (Vec2){0, 0}; // those keys are letters now
        }
        return (Vec2){(float)(k[SDL_SCANCODE_RIGHT] || control_down(CONTROL_RIGHT)) -
                          (k[SDL_SCANCODE_LEFT] || control_down(CONTROL_LEFT)),
            (float)(k[SDL_SCANCODE_DOWN] || control_down(CONTROL_DOWN)) -
                (k[SDL_SCANCODE_UP] || control_down(CONTROL_UP))};
    }
    SDL_Gamepad *pad = SDL_GetGamepadFromID((SDL_JoystickID)dev);
    if (!pad) {
        return (Vec2){0, 0};
    }
    Vec2 v = where_it_points(pad, SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY);
    if (v.x == 0 && v.y == 0) {
        v = (Vec2){(float)SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) -
                       SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT),
            (float)SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) -
                SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP)};
    }
    return v;
}

/** @brief The one that points the furthest of all the gamepads, so that one at rest does not get in the way. */
static Vec2 furthest(Vec2 best, Vec2 (*stick)(int dev)) {
    int count = 0;
    SDL_JoystickID *pads = pads_count() ? SDL_GetGamepads(&count) : NULL;
    for (int i = 0; i < count; i++) {
        Vec2 v = stick((int)pads[i]);
        best = v.x * v.x + v.y * v.y > best.x * best.x + best.y * best.y ? v : best;
    }
    SDL_free(pads);
    float far = SDL_sqrtf(best.x * best.x + best.y * best.y);
    return far > 1 ? (Vec2){best.x / far, best.y / far} : best; // two arrows at once do not go faster than one
}

/** @brief Has the game asked where to go? */
bool input_moves(void) {
    return gfx_pictures() - move_asked <= 1;
}

/** @brief Where whoever plays alone wants to go. */
Vec2 input_move(void) {
    move_asked = gfx_pictures();
    return furthest(input_stick(0), input_stick);
}

/** @brief Where the right stick of a gamepad points. */
static Vec2 right_stick(int dev) {
    SDL_Gamepad *pad = SDL_GetGamepadFromID((SDL_JoystickID)dev);
    return where_it_points(pad, SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY);
}

/** @brief Where the right stick of any gamepad points. In a test, it is stick 15. */
Vec2 input_look(void) {
    return furthest(game_testing ? test_stick[15] : (Vec2){0, 0}, right_stick);
}

/**
 * @brief The same, for the games in which one aims by dragging and shoots by letting go. A keyboard only has eight
 *   directions, and
 * always with all the strength: here its keys move the aim little by little, and it is let go with all of them up.
 */
Vec2 input_aim(int dev, float dt) {
    static Vec2 at;
    Vec2 v = input_stick(dev);
    move_asked = dev ? move_asked : gfx_pictures();
    if (dev || touch_pad.held || !pads_count()) {
        return v;
    }
    if (!v.x && !v.y) {
        return at = (Vec2){0, 0};
    }
    at.x += v.x * dt * 1.1f;
    at.y += v.y * dt * 1.1f;
    float far = SDL_sqrtf(at.x * at.x + at.y * at.y);
    if (far > 1) {
        at = (Vec2){at.x / far, at.y / far};
    }
    return far < .25f ? (Vec2){v.x * .25f, v.y * .25f} : at;
}

/** @brief Shakes a gamepad. */
void input_rumble(int dev, float strong, float weak, float seconds) {
    float much = (float)settings.rumble / 10;
    Uint16 low = (Uint16)(SDL_clamp(strong, 0, 1) * much * 65535),
           high = (Uint16)(SDL_clamp(weak, 0, 1) * much * 65535);
    int count = 0;
    SDL_JoystickID *pads = pads_count() ? SDL_GetGamepads(&count) : NULL;
    for (int i = 0; i < count; i++) {
        if (!dev || (int)pads[i] == dev) {
            SDL_RumbleGamepad(SDL_GetGamepadFromID(pads[i]), low, high, (Uint32)(SDL_clamp(seconds, 0, 5) * 1000));
        }
    }
    SDL_free(pads);
}
