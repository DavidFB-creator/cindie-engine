/**
 * @file smooth.h
 * @brief The others, moving smoothly: where they are arrives a few times a second, late and with gaps, and it is drawn a little behind so
 *   that there is always a before and an after to go between.
 *
 * It uses nothing of the engine. A Smooth is used as it comes: `Smooth other = {0};`
 */
#pragma once
#include <stdbool.h>

/** How many numbers each one can have: x, y, speed… Not angles as they are: send their sine and their cosine. */
#define SMOOTH_VALUES 8
/** How many are kept. */
#define SMOOTH_KEPT 32
/** How far behind it is drawn, in seconds: two of those sent 20 times a second can get lost, and it is not seen. */
#define SMOOTH_BEHIND_S .12f

/** @brief What is known of somebody. */
typedef struct {
    float times[SMOOTH_KEPT]; ///< when each one was, by the clock of whoever sent it, in seconds
    float values[SMOOTH_KEPT][SMOOTH_VALUES]; ///< what it said
    int count; ///< how many there are
    float now; ///< the moment that is being drawn, by that same clock
} Smooth;

/** Something has arrived: `time` is the clock of whoever sent it, in seconds, and goes in the message. One that is late also fills its gap. */
void smooth_put(Smooth *smooth, float time, const float *values, int count);
void smooth_update(Smooth *smooth, float dt); ///< once per picture, with input.dt
bool smooth_get(const Smooth *smooth, float *values, int count); ///< how it is now; false if nothing has arrived yet
