/**
 * @file looks.h
 * @brief The styles: for each one, its colours and its tools. The reasons, and how to take colours of your own, are in skills/art-direction.
 */
#pragma once
#include "corner.h"

/** The effects of finishes.h, in their order. */
enum { NO_FINISH = -1, PRESS, WATER, GLAZE, INK, PIXELS, DOTS, ONE_BIT, CLAY };

extern const Look LOOKS[]; ///< all of them
extern const int LOOK_COUNT; ///< how many there are
