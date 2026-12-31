/**
 * @file input.h
 * @brief From what the system says to what the player wants: mouse, keyboard, gamepads and fingers end up in `input`.
 */
#pragma once
#include "run/engine.h"

void input_game(const Game *g); ///< who to ask first
void input_clear(void); ///< forgets the presses of the picture before
bool input_event(const SDL_Event *e); ///< false if the game has to close
void input_before(void); ///< what has to be put right before looking at what is new
void input_repeat(float dt); ///< a stick or an arrow that is held gives a step now and then
void input_pending(void); ///< does what input_act() has asked for
void input_script(const char *s, float t0, float t1); ///< does what a test says between two moments
