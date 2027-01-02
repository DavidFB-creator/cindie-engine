/**
 * @file hall.c
 * @brief The echo of a place: what makes instruments recorded one by one sound as if they were together in a room.
 *
 * It is the one that Schroeder and Moorer thought of, as Freeverb arranged it: several echoes of different lengths that feed
 * themselves, each time darker, and then two steps that spread them until they are no longer heard one by one.
 */
#include "audio/inside.h"
#include <string.h>

/** How many echoes there are on each side. */
#define ECHOES 6
/** How many steps to spread them. */
#define SPREADS 2
/** The longest one, in moments. */
#define LONGEST 1800

/** @brief A sound that comes back after a while. */
typedef struct {
    float line[LONGEST]; ///< what has been heard
    int at; ///< where it is now
    float dark; ///< the last one, to take the sharp part away
} Echo;

/** The length of each one, for 48 kHz. They have nothing in common, so they never meet. */
static const int ECHO_LONG[ECHOES] = {1215, 1293, 1390, 1476, 1548, 1623};
/** The length of the steps that spread them. */
static const int SPREAD_LONG[SPREADS] = {605, 480};
static Echo echoes[2][ECHOES]; ///< on each side
static Echo spreads[2][SPREADS]; ///< on each side

/** @brief Silence. */
void hall_forget(void) {
    memset(echoes, 0, sizeof echoes);
    memset(spreads, 0, sizeof spreads);
}

/** @brief Adds the echo of a place. */
void hall_render(const float *in, float *out, int frames, float amount) {
    for (int i = 0; i < frames; i++) {
        float both = (in[i * 2] + in[i * 2 + 1]) * .06f;
        for (int side = 0; side < 2; side++) {
            float sum = 0;
            for (int k = 0; k < ECHOES; k++) {
                Echo *e = &echoes[side][k];
                float back = e->line[e->at];
                e->dark = back * .72f + e->dark * .28f +
                          1e-20f; // so that it never gets to numbers that are slow to work with
                e->line[e->at] = both + e->dark * .84f;
                e->at = (e->at + 1) % (ECHO_LONG[k] + side * 23);
                sum += back;
            }
            for (int k = 0; k < SPREADS; k++) {
                Echo *e = &spreads[side][k];
                float back = e->line[e->at];
                e->line[e->at] = sum + back * .5f;
                e->at = (e->at + 1) % (SPREAD_LONG[k] + side * 23);
                sum = back - sum;
            }
            out[i * 2 + side] += sum * amount;
        }
    }
}
