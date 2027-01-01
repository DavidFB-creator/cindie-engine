/**
 * @file motion.h
 * @brief How things move: curves, springs, things that come in and go out, and numbers that run. For the screens, transition.h.
 *
 * With settings.calm, come_begin(), count_to() and the transitions do not move: what would slide or jump only comes out. What a game moves
 * with motion(), follow() or a Spring goes on moving: there, look at settings.calm.
 */
#pragma once
#include "graphics/gfx.h"

// ---------- curves: from 0 to 1, for a t from 0 to 1

/** @brief How something goes from one place to another. */
typedef enum {
    EASE_NONE, ///< always at the same speed: for bars and clocks
    EASE_OUT, ///< it slows down at the end: for what comes in, and nearly for everything
    EASE_IN, ///< it speeds up: for what goes away
    EASE_BOTH, ///< slow at both ends: for what goes from one place to another without leaving the screen
    EASE_BACK, ///< it goes a little too far and comes back: for what is cheerful
    EASE_BOUNCE, ///< it falls and bounces
    EASE_SPRING ///< it trembles before it stops: for prizes, and little else
} Ease;

float ease(Ease how, float t); ///< where it is at a moment; before 0 it is at 0, and after 1, at 1
/** The same with a clock: it starts after a delay, and lasts a while. All of them in seconds. */
float motion(Ease how, float time, float delay, float length);
/** The delay of one of several things that come in one after the other. However many there are, the last one does not wait for long. */
float motion_turn(int which, int count);

// ---------- springs: for what changes its mind while it moves, such as what follows the mouse

/** @brief A spring: a number that goes to its place with a slight bounce. */
typedef struct {
    float value; ///< where it is
    float speed; ///< how fast it is moving
} Spring;

/** Takes a spring towards its goal; a strength of 420 and a damping of 24 bounce a little. */
void spring_move(Spring *spring, float goal, float strength, float damping, float dt);
/** Goes after a number without bouncing: 5 is lazy, and 15, quick. It does not depend on how many pictures there are in a second. */
float follow(float now, float goal, float quick, float dt);

// ---------- things that come in

/** For a button that comes in: 0 if not yet, 1 when it is there. It is motion() with EASE_BACK. */
float appear(float time, float delay, float length);
float appear_wide(float shown, float width); ///< the same for something wide: it bounces a few pixels at most

/** @brief How something comes in. To go out, the same with a shown that goes from 1 to 0. */
typedef enum {
    COME_FADE, ///< it only comes out
    COME_UP, ///< from below
    COME_DOWN, ///< from above
    COME_LEFT, ///< from the left
    COME_RIGHT, ///< from the right
    COME_GROW, ///< it grows from its middle
    COME_TURN ///< it turns round like a card
} Come;

/**
 * @brief What is drawn from here to come_end() comes in all together, as if it were a single thing: a panel with all that it has.
 *
 * It is drawn in its own place, without thinking of the movement; its buttons are already there, but it is better not to listen to them
 * until it is nearly in. While it moves it is a layer, and when it has arrived it costs nothing.
 * @param how the way of coming in
 * @param area where it is, with all that it has
 * @param shown how far it has come, from 0 to 1, such as motion(EASE_OUT, time, 0, .25f)
 */
void come_begin(Come how, Rect area, float shown);
void come_end(void); ///< it is drawn

// ---------- numbers and texts

/** A number that runs until it gets to another one, such as the points. The game gives it a number that lasts, to keep it in. */
int count_to(float *shown, int goal, float dt);
