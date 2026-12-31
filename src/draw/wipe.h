/**
 * @file wipe.h
 * @brief The ways of going from one screen to another: something covers the old one and, when it leaves, the new
 *   one is there.
 */
#pragma once
#include "graphics/gfx.h"

/** @brief How it is covered. */
typedef enum {
    WIPE_BANDS, ///< stripes that cross the screen: onwards
    WIPE_BACK, ///< the same from the other side: backwards
    WIPE_BARS, ///< columns of colours that jump one after the other: something important
    WIPE_STAR, ///< a star that grows, and then another one that opens: a prize
    WIPE_DOTS ///< dots that swell until they touch
} Wipe;

/**
 * @brief Draws one of them at a moment. The game changes screen when covered gets to 1, and then starts with opened.
 * @param how which one
 * @param covered how much it has covered, from 0 to 1
 * @param opened how much it has opened, from 0 to 1; only after having covered it all
 * @param from where it comes from, for WIPE_STAR and WIPE_DOTS
 * @param color its colour
 */
void wipe_draw(Wipe how, float covered, float opened, Vec2 from, Color color);
