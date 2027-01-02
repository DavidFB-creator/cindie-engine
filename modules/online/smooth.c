/**
 * @file smooth.c
 * @brief The others, moving smoothly.
 */
#include "smooth.h"
#include <math.h>
#include <string.h>

/** Seconds from which it is not worth catching up: it jumps. */
#define TOO_FAR_S .5f
/** How much faster or slower time can go to catch up, which is not noticed. */
#define HURRY .1f

/** Seconds between two places from which they cannot be of the same clock. */
#define ANOTHER_S 2

/** @brief Something has arrived. They are kept in order of time. */
void smooth_put(Smooth *s, float time, const float *values, int count) {
    if (!isfinite(time)) {
        return;
    }
    if (s->count && fabsf(time - s->times[s->count - 1]) > ANOTHER_S) {
        *s = (Smooth){0}; // the clock of the other one has begun again: what there was is of before
    }
    int at = s->count;
    while (at > 0 && s->times[at - 1] > time) {
        at--;
    }
    if (at > 0 && s->times[at - 1] == time) {
        return;
    }
    if (s->count == SMOOTH_KEPT) { // the oldest one goes
        if (!at) {
            return;
        }
        memmove(s->times, s->times + 1, sizeof s->times - sizeof s->times[0]);
        memmove(s->values, s->values + 1, sizeof s->values - sizeof s->values[0]);
        s->count--;
        at--;
    }
    memmove(s->times + at + 1, s->times + at, (size_t)(s->count - at) * sizeof s->times[0]);
    memmove(s->values + at + 1, s->values + at, (size_t)(s->count - at) * sizeof s->values[0]);
    s->times[at] = time;
    memset(s->values[at], 0, sizeof s->values[at]);
    for (int i = 0; i < count && i < SMOOTH_VALUES; i++) {
        s->values[at][i] = isfinite(values[i]) ? values[i] : 0; // somebody else has sent it
    }
    if (!s->count++) {
        s->now = time - SMOOTH_BEHIND_S;
    }
}

/** @brief Time goes by, a bit faster or slower so as to stay the same distance behind. */
void smooth_update(Smooth *s, float dt) {
    if (!s->count) {
        return;
    }
    float newest = s->times[s->count - 1], off = newest - SMOOTH_BEHIND_S - (s->now + dt);
    if (off > TOO_FAR_S) {
        s->now = newest - SMOOTH_BEHIND_S;
        return;
    }
    s->now += dt * (1 + fmaxf(fminf(off * 2, HURRY), -HURRY));
    s->now =
        fminf(s->now, newest); // if nothing arrives it waits there, and goes on from there: that way it never jumps
}

/** @brief How it is now. */
bool smooth_get(const Smooth *s, float *values, int count) {
    if (!s->count) {
        return false;
    }
    int after = 0;
    while (after < s->count - 1 && s->times[after] < s->now) {
        after++;
    }
    int before = after ? after - 1 : 0;
    float gap = s->times[after] - s->times[before];
    float part = gap > 0 ? fmaxf(0, fminf(1, (s->now - s->times[before]) / gap)) : 1;
    for (int i = 0; i < count && i < SMOOTH_VALUES; i++) {
        values[i] = s->values[before][i] + (s->values[after][i] - s->values[before][i]) * part;
    }
    return true;
}
