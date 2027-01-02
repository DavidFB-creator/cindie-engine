/**
 * @file together_test.c
 * @brief Tests of playing at the same time, and of moving smoothly, with a network made up that loses and delays.
 */
#include "online/smooth.h"
#include "online/together.h"
#include "check.h"
#include "rules/chance.h"
#include <math.h>
#include <string.h>

/** @brief A packet on its way. */
typedef struct {
    int left; ///< steps until it arrives; 0 if there is none
    int from; ///< who sends it
    int to; ///< whom to
    int size; ///< how long it is
    uint8_t data[TOGETHER_PACKET]; ///< what it says
} Going;

/** @brief A game with nothing to look at: where each one is, and a sum of all. */
typedef struct {
    int x[3]; ///< where each one is
    unsigned seed; ///< chance of the game
    int steps; ///< how many have been played
} Rules;

static Going going[400]; ///< all that is on its way
static unsigned seed = 9; ///< chance of the network

/** @brief Something goes through it. */
static void send(int from, int to, const uint8_t *data, int size, float loses) {
    if (chance_yes(&seed, loses)) {
        return;
    }
    for (int i = 0; i < 400; i++) {
        if (!going[i].left) {
            going[i] = (Going){.left = 1 + chance_index(&seed, 8), .from = from, .to = to, .size = size};
            memcpy(going[i].data, data, (size_t)size);
            return;
        }
    }
}

/** @brief A step of the game: what is pressed moves, and chance too. */
static uint32_t play(Rules *r, const int8_t *pressed) {
    uint32_t sum = 0;
    for (int i = 0; i < 3; i++) {
        r->x[i] += pressed[i] * (1 + chance_index(&r->seed, 5));
        sum = sum * 31 + (uint32_t)r->x[i];
    }
    r->steps++;
    return sum;
}

/** @brief Three of them play until they have done so many steps. In `breaks`, the last one cheats; in `leaves`, the last one leaves. */
static bool all_play(float loses, int breaks, int leaves, Rules *rules, bool *agree) {
    Together *all[3];
    memset(going, 0, sizeof going);
    for (int i = 0; i < 3; i++) {
        all[i] = together_new(3, 7, i, 1, 6);
        rules[i] = (Rules){.seed = 77};
    }
    int playing = 3, time = 0;
    uint8_t packet[TOGETHER_PACKET];
    for (; time < 20000 && (rules[0].steps < 1000 || rules[1].steps < 1000); time++) {
        for (int i = 0; i < 400; i++) {
            if (going[i].left && !--going[i].left && going[i].to < playing && going[i].from < playing) {
                together_read(all[going[i].to], going[i].from, going[i].data, going[i].size);
            }
        }
        for (int i = 0; i < playing; i++) {
            int8_t mine = (int8_t)(chance_index(&seed, 3) - 1), pressed[3];
            if (rules[i].steps < 1000 && together_step(all[i], &mine, pressed)) {
                if (breaks && i == 2 && rules[i].steps == breaks) {
                    rules[i].x[0]++;
                }
                together_sum(all[i], play(&rules[i], pressed));
            }
            int size = together_write(all[i], packet, sizeof packet);
            for (int k = 0; k < playing; k++) {
                if (k != i) {
                    send(i, k, packet, size, loses);
                }
            }
        }
        if (playing == 3 && leaves && rules[2].steps >= leaves) {
            playing = 2;
            int size = together_leave(all[0], 2, packet, sizeof packet);
            together_left(all[1], packet, size);
        }
    }
    *agree = together_agrees(all[0]) && together_agrees(all[1]);
    bool same = !memcmp(rules[0].x, rules[1].x, sizeof rules[0].x) && rules[0].seed == rules[1].seed;
    for (int i = 0; i < 3; i++) {
        together_free(all[i]);
    }
    return same && time < 20000;
}

/** @brief The same game in three computers. */
static void test_together(void) {
    Rules rules[3];
    bool agree;
    check(all_play(0, 0, 0, rules, &agree) && agree, "three play the same game");
    check(all_play(.3f, 0, 0, rules, &agree) && agree && !memcmp(rules[0].x, rules[2].x, sizeof rules[0].x),
        "and with 30 % lost, too");
    all_play(.1f, 300, 0, rules, &agree);
    check(!agree, "if one comes to something different, it is known");
    check(all_play(.2f, 0, 400, rules, &agree) && agree && rules[1].steps == 1000,
        "if one leaves, the rest go on with the same game");
    check(!together_new(9, 1, 0, 1, 3) && !together_new(2, 3, 2, 1, 3) && !together_new(2, 3, 0, 99, 3) &&
              !together_new(2, 3, 0, 1, 0),
        "what makes no sense does not start");
    Together *t = together_new(2, 3, 0, 4, 3);
    for (int i = 0; i < 100000; i++) {
        uint8_t noise[120], all[8];
        int size = chance_index(&seed, 121);
        for (int k = 0; k < size; k++) {
            noise[k] = (uint8_t)(chance_index(&seed, 4) ? 0 : chance_index(&seed, 256));
        }
        together_read(t, chance_index(&seed, 4) - 1, noise, size);
        together_left(t, noise, i % 50 ? size : 0);
        together_step(t, noise, all);
    }
    together_free(t);
    check(true, "nothing that arrives made up breaks it");
}

/** @brief Somebody that goes round, seen through a bad network. */
static void test_smooth(void) {
    Smooth s = {0};
    float x = 0, before = 0, worst_jump = 0, worst_far = 0;
    check(!smooth_get(&s, &x, 1), "of whoever nothing has arrived, nothing is known");
    static float arrives[400], sent[400];
    int count = 0;
    for (int i = 0; i < 1200; i++) {
        float time = (float)i / 60;
        if (i % 3 == 0) {
            sent[count] = time;
            arrives[count++] = chance_yes(&seed, .1f) ? 1e9f : time + chance_between(&seed, .03f, .08f);
        }
        for (int k = 0; k < count; k++) {
            if (arrives[k] <= time) {
                float at = sinf(sent[k] * 2) * 200;
                smooth_put(&s, sent[k], &at, 1);
                arrives[k] = 1e9f;
            }
        }
        smooth_update(&s, 1 / 60.f);
        if (smooth_get(&s, &x, 1) && i > 60) {
            worst_jump = fmaxf(worst_jump, fabsf(x - before));
            worst_far = fmaxf(worst_far, fabsf(x - sinf((time - .18f) * 2) * 200));
        }
        before = x;
    }
    printf("     the longest jump is of %.1f, when it moves %.1f; it is never further than %.1f from where it should\n",
        (double)worst_jump, 200 * 2 / 60., (double)worst_far);
    check(
        worst_jump < 200 * 2 / 60.f * 1.6f && worst_far < 30, "it moves smoothly though things are late and get lost");
    Smooth other = {0};
    float last = 0, seen_last = 0;
    for (int i = 0; i < 40; i++) { // the clock of the other one begins again, as when its game is opened again
        float where = (float)i, t = (i < 20 ? 500 : 0) + (float)i * .05f, lie = 7;
        if (i == 30) {
            smooth_put(&other, 1e30f, &lie, 1);
        }
        smooth_put(&other, t, &where, 1);
        smooth_update(&other, .05f);
        last = where;
    }
    smooth_get(&other, &seen_last, 1);
    check(
        fabsf(seen_last - last) < 7, "if the other clock begins again, or says something absurd, what is seen goes on");
    smooth_put(&s, NAN, &x, 1);
    x = INFINITY;
    smooth_put(&s, 100, &x, 1);
    smooth_update(&s, 5);
    check(smooth_get(&s, &x, 1) && isfinite(x), "what is not a number is not believed");
}

/** @brief All of them. */
int main(void) {
    test_together();
    test_smooth();
    return bad != 0;
}
