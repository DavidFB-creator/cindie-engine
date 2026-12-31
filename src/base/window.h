/**
 * @file window.h
 * @brief The window, and where the sticks of the gamepads point.
 */
#pragma once
#include "base/touch_rules.h"
#include "graphics/gfx.h"
#include <SDL3/SDL.h>
#include <stdbool.h>

extern SDL_Window *main_window; ///< the window
extern TouchPad touch_pad; ///< the fingers on this screen, which move whoever plays with the keyboard
extern bool touch_plays; ///< the game says whether the fingers play now, or only move round its menus
extern Vec2 test_stick[16]; ///< in the tests, where each stick points

Vec2 input_stick(int dev); ///< where a stick points, from -1 to 1; dev is 0 for the arrows, WASD or the finger
Vec2 input_aim(int dev, float dt); ///< the same for aiming: with the keyboard it moves little by little
/** Puts the window as the settings say: after changing settings.fullscreen or settings.vsync. */
void window_apply(void);
float window_hz(void); ///< pictures per second that the screen can show, or 0 if it is not known
void window_pace(void); ///< waits until it is time for another picture, if there is a limit; only for src/run
