/**
 * @file transition.h
 * @brief From one screen to another: something covers the old one and, when it leaves, the new one is there.
 *
 * It needs two lines: transition_start() when it is asked for, and transition_draw() at the end of every picture.
 */
#pragma once
#include "graphics/gfx.h"

/** @brief The ways of going. Few of them in each game, and always the same one for the same thing: they say what is happening. */
typedef enum {
    TRANSITION_FADE, ///< through a colour: it goes well with everything
    TRANSITION_BANDS, ///< stripes that cross the screen: onwards
    TRANSITION_BACK, ///< the same from the other side: backwards
    TRANSITION_BARS, ///< columns that jump one after the other: something important
    TRANSITION_STAR, ///< a star that grows, and then another one that opens: a prize
    TRANSITION_DOTS, ///< dots that swell until they touch
    TRANSITION_IRIS, ///< a circle that closes on somebody, and opens again: a cartoon, or a death
    TRANSITION_BLOCKS, ///< squares that fall into place by chance: for pixel art
    TRANSITION_COUNT ///< how many there are
} Transition;

/**
 * @brief Starts going to another screen. If there was one on its way, that one ends at once.
 * @param how the way; with settings.calm it is always a fade
 * @param from where it comes from, or closes on: the button that has been pressed, or whoever plays
 * @param color its colour
 * @param change what has to change when nothing is seen: the place to go to the other screen, and to load
 */
void transition_start(Transition how, Vec2 from, Color color, void (*change)(void));
/** Is the old screen still being covered? Then whoever plays should not be able to press anything: use it with ui_block(). */
bool transition_busy(void);
void transition_draw(void); ///< the last thing of every picture; it costs nothing if there is none
