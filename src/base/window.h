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

/**
 * @brief Where whoever plays alone wants to go: with the arrows, WASD, a finger, or the stick or the arrows of any gamepad.
 * @return a direction, from -1 to 1 each way; never longer than 1
 */
Vec2 input_move(void);
/** Where the right stick of any gamepad points, for aiming or for looking round: from -1 to 1 each way. With the mouse, use input.mouse. */
Vec2 input_look(void);
/** The same as input_move(), but only of one of them, for several people on the same computer: 0 is the keyboard, and the others are the dev of Game.on_step. */
Vec2 input_stick(int dev);
Vec2 input_aim(int dev, float dt); ///< the same for aiming: with the keyboard it moves little by little
/**
 * @brief Shakes a gamepad for a moment, as much as the player has chosen in the settings.
 * @param dev which one, such as input.pad; 0 for all of them. With the keyboard, nothing happens
 * @param strong the slow shaking of a blow, from 0 to 1
 * @param weak the quick one of something small, from 0 to 1
 * @param seconds for how long: .05 for a touch, and .3 for a blow
 */
void input_rumble(int dev, float strong, float weak, float seconds);
/** Puts the window as the settings say: after changing settings.fullscreen or settings.vsync. */
void window_apply(void);
float window_hz(void); ///< pictures per second that the screen can show, or 0 if it is not known
void window_pace(void); ///< waits until it is time for another picture, if there is a limit; only for src/run
