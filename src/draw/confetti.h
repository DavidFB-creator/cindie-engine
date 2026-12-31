/**
 * @file confetti.h
 * @brief The bits of paper that fly when something good happens.
 */
#pragma once
#include <stdbool.h>

/** A function of the game that says whether confetti_throw() does nothing now, or NULL. */
extern bool (*confetti_muted)(void);

/** Throws that many upwards; a speed of 900 is a good handful. */
void confetti_throw(float x, float y, int count, float speed);
void confetti_update(float dt); ///< moves them: once per picture
void confetti_draw(void); ///< draws them, over whatever is there
