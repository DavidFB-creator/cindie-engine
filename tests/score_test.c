/**
 * @file score_test.c
 * @brief Tests of how scores are read: a small one, written here byte by byte, and what happens when it is cut or wrong.
 */
#include "audio/score.h"
#include "check.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** A file with a track for the tempo and another one with two notes, 96 ticks each beat. */
static const unsigned char SMALL[] = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, 2, 0, 96, //
    'M', 'T', 'r', 'k', 0, 0, 0, 24, 0, 0xFF, 0x51, 3, 0x07, 0xA1, 0x20, // half a second each beat
    96, 0xFF, 0x06, 9, 'l', 'o', 'o', 'p', 'S', 't', 'a', 'r', 't', 0, 0xFF, 0x2F, 0, //
    'M', 'T', 'r', 'k', 0, 0, 0, 22, 0, 0xC2, 5, 0, 0x92, 60, 100, 48, 60,
    0, // the second time, without saying again what it is
    0, 0xE2, 0, 0x60, 0, 64, 80, 0x83, 0x30, 0xFF, 0x2F, 0};

int main(void) {
    Score s;
    check(score_read(&s, SMALL, sizeof SMALL), "a small score is read");
    check(s.count == 6 && fabs(s.length - 5) < 1e-9 && fabs(s.loop - 1) < 1e-9, "with its length and where it repeats");
    check(s.events[0].kind == SCORE_TEMPO && fabsf(s.events[0].value - 2) < 1e-4f, "120 beats a minute are 2 a second");
    check(s.events[1].kind == SCORE_PROGRAM && s.events[1].channel == 2 && s.events[1].a == 5,
        "a channel takes its instrument");
    check(s.events[2].kind == SCORE_ON && s.events[2].a == 60 && s.events[2].b == 100, "a note starts");
    check(
        s.events[3].kind == SCORE_OFF && fabs(s.events[3].beat - .5) < 1e-9, "and one without force is one that ends");
    bool in_order = true;
    for (int i = 1; i < s.count; i++) {
        in_order = in_order && s.events[i].beat >= s.events[i - 1].beat;
    }
    check(in_order, "everything is in order");
    score_free(&s);

    bool safe = true;
    for (size_t n = 0; n < sizeof SMALL;
        n++) { // cut anywhere: with -fsanitize=address, it would say so if it read further
        unsigned char *cut = malloc(n ? n : 1);
        memcpy(cut, SMALL, n);
        if (score_read(&s, cut, n)) {
            safe = safe && s.count > 0 && s.length > 0;
            score_free(&s);
        }
        free(cut);
    }
    unsigned seed = 5;
    for (int k = 0; k < 20000; k++) { // and with some bytes changed by chance
        unsigned char bad_one[sizeof SMALL];
        memcpy(bad_one, SMALL, sizeof SMALL);
        for (int i = 0; i < 4; i++) {
            seed = seed * 1664525u + 1013904223u;
            bad_one[(seed >> 8) % sizeof SMALL] = (unsigned char)(seed >> 24);
        }
        if (score_read(&s, bad_one, sizeof bad_one)) {
            safe = safe && s.count > 0 && s.length > 0 && s.loop < s.length;
            score_free(&s);
        }
    }
    check(safe, "a file that is cut or wrong does no harm");
    check(!score_read(&s, NULL, 0) && !score_read(&s, (const unsigned char *)"RIFF", 4), "nor something else");
    return bad > 0;
}
