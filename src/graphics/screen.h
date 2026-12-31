/**
 * @file screen.h
 * @brief Effects for the whole screen, over everything that is drawn.
 */
#pragma once
#include "graphics/gfx.h"

/** @brief How much there is of each one. All at 0, which is how they start, cost nothing. */
typedef struct {
    float curve; ///< the glass of an old television, from 0 to 1. The mouse follows it
    float lines; ///< the lines of an old television, from 0 to 1
    float split; ///< the colours come apart towards the sides, from 0 to 1; for a moment, a blow
    float bloom; ///< bright things light up what is around them, from 0 to 1
    float bloom_from; ///< how bright they have to be, from 0 to 1; if it is not said, .6
    float corners; ///< the corners get darker, from 0 to 1
    float grain; ///< the noise of an old film, from 0 to 1; with less motion, none
    float blur; ///< everything out of focus, from 0 to 1: for what is behind a menu
    float shake; ///< everything trembles this many design units; with less motion, it does not
} ScreenEffects;

extern ScreenEffects screen_effects; ///< the game changes it whenever it wants
