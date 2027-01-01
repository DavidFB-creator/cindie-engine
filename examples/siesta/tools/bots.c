/**
 * @file bots.c
 * @brief Plays Siesta without drawing it, in several ways, to see if it is fair. It says how each one goes, and it is also a test.
 *
 * Nobody can win with only one kind of guard, and the good mixtures have to. Run it after changing any number of rules.c.
 */
#include "base/random.h"
#include "rules.h"
#include <stdio.h>
#include <stdlib.h>

/** @brief A way of playing. In a plan, each thing is a place and a letter: g, f, s and c build, + improves, and 1 and 2 are its trades. */
typedef struct {
    const char *name; ///< what it is called
    const char *plan; ///< what it does, in order, as soon as it can be paid
    int cool; ///< from this wave on it only saves for the cold air, or -1
    int early; ///< it calls the next wave when this many seconds are left, or 0
    bool helps; ///< it uses the cat and the bells
} Way;

/** @brief Does all of the plan that can be paid now. */
static bool step_plan(const char **at) {
    bool did = false;
    while (**at) {
        int p = (*at)[0] - '0';
        char k = (*at)[1];
        bool ok = k == '+'               ? siesta_improve(p, 1)
                  : k == '1' || k == '2' ? now.places[p].step == 1 && siesta_improve(p, k - '0')
                                         : siesta_build(p, k == 'g'   ? GRANNY
                                                           : k == 'f' ? FAN
                                                           : k == 's' ? SPRINKLER
                                                                      : CHAIRS);
        if (!ok) {
            return did;
        }
        did = true;
        *at += 2;
        while (**at == ' ') {
            (*at)++;
        }
    }
    return did;
}

/** @brief Who is nearest to the bed, if it is already near; or -1. */
static int first(void) {
    int b = -1;
    float l = 1e9f;
    for (int i = 0; i < MOST; i++) {
        Someone *s = &now.noises[i];
        if (s->here && s->at.x > 0 && s->at.x < 1280) {
            float d = s->kind == MOSQUITO ? distance(s->at, BED) : way_length(s->way) - s->far;
            if (d < l) {
                l = d;
                b = i;
            }
        }
    }
    return l < 330 ? b : -1;
}

/** @brief Plays a whole game, and gives how it ended. */
static int play(const Way *w, bool show) {
    siesta_begin();
    const char *at = w->plan;
    int sl[WAVES + 1] = {0}, co[WAVES + 1] = {0};
    for (long i = 0; now.stage == ON_PLAY && i < 30 * 1200; i++) {
        if (w->cool >= 0 && now.wave >= w->cool) {
            siesta_cool();
        } else {
            step_plan(&at);
        }
        if (now.stage != ON_PLAY) {
            break;
        }
        if (now.wave == 0 || (w->early && now.until_next > 0 && now.until_next < w->early)) {
            siesta_call();
        }
        if (w->helps && i % 10 == 0) {
            int f = first();
            if (f >= 0) {
                siesta_cat(now.noises[f].at);
                int near = 0;
                for (int k = 0; k < MOST; k++) {
                    Someone *s = &now.noises[k];
                    near += s->here && s->kind != MOSQUITO && way_length(s->way) - s->far < 150;
                }
                if (near >= 3) {
                    siesta_bells();
                }
            }
        }
        sl[now.wave] = now.sleep;
        co[now.wave] = now.coins;
        siesta_step(1 / 30.f);
    }
    if (show) {
        printf("%-24s %-9s wave %2d  %3.0f s  %d stars  sleep", w->name,
            now.stage == ON_FIVE   ? "five"
            : now.stage == ON_COOL ? "cold air"
                                   : "woken",
            now.wave, now.played, now.stars);
        for (int i = 1; i <= now.wave; i++) {
            printf(" %d", sl[i]);
        }
        printf("  | coins");
        for (int i = 1; i <= now.wave; i++) {
            printf(" %d", co[i]);
        }
        puts("");
    }
    return now.stage;
}

/** @brief Plays all of them. */
int main(void) {
    static const char G[] = "1g 7g 2g 6g 4g 5g 1+ 7+ 2+ 6+ 11 71 21 61 0g 8g 4+ 5+ 41 51 3g 9g",
                      F[] = "1f 7f 2f 6f 4f 5f 1+ 7+ 2+ 6+ 11 71 21 61 0f 8f",
                      SS[] = "1s 7s 2s 6s 4s 5s 1+ 7+ 2+ 6+ 11 72 21 62 0s 8s 4+ 5+ 42 51",
                      CC[] = "1c 7c 2c 6c 4c 5c 1+ 7+ 2+ 6+ 11 71 21 61";
    const Way W[] = {{"nothing", "", -1, 0, false}, {"nothing, with the helps", "", -1, 0, true},
        {"only grannies", G, -1, 0, true}, {"only fans", F, -1, 0, true}, {"only hydrants", SS, -1, 0, true},
        {"only neighbours", CC, -1, 0, true},
        {"mixture A", "1g 7s 2c 6g 4s 1+ 7+ 2+ 6+ 11 72 5f 21 62 4+ 0f 8c 42 5+ 52 8+ 82 0+ 02", -1, 0, true},
        {"mixture A, no helps", "1g 7s 2c 6g 4s 1+ 7+ 2+ 6+ 11 72 5f 21 62 4+ 0f 8c 42 5+ 52 8+ 82 0+ 02", -1, 0,
            false},
        {"mixture A, in a hurry", "1g 7s 2c 6g 4s 1+ 7+ 2+ 6+ 11 72 5f 21 62 4+ 0f 8c 42 5+ 52 8+ 82 0+ 02", -1, 12,
            true},
        {"mixture B", "2s 6g 1g 7c 4f 2+ 6+ 5s 1+ 7+ 22 61 12 72 4+ 5+ 41 52 0f 8f 0+ 8+", -1, 0, true},
        {"mixture C", "4g 5s 2f 6f 1g 7c 4+ 5+ 42 52 1+ 7+ 2+ 6+ 11 71 22 61 0s 0+ 02", -1, 0, true},
        {"badly placed", "9g 3s 0f 9+ 3+ 0+ 91 31 01 8c", -1, 0, true}, {"saves from wave 2", "1g 7g", 2, 0, true},
        {"saves from wave 4", "1g 7s 2c 6g 4s", 4, 0, true}, {"saves from wave 6", "1g 7s 2c 6g 4s 1+ 7+", 6, 0, true},
        {"saves from wave 8", "1g 7s 2c 6g 4s 1+ 7+ 2+ 5f 6+ 11", 8, 0, true},
        {"saves from 6, in a hurry", "1g 7s 2c 6g 4s 1+ 7+", 6, 12, true}};
    int bad = 0;
    for (unsigned i = 0; i < SDL_arraysize(W); i++) {
        int end = play(&W[i], true);
        bool alone = !SDL_strncmp(W[i].name, "only", 4) || !SDL_strncmp(W[i].name, "nothing", 7) ||
                     !SDL_strncmp(W[i].name, "badly", 5);
        bool good = !SDL_strncmp(W[i].name, "mixture A", 9) || !SDL_strcmp(W[i].name, "mixture B");
        bad += (alone && end != ON_WOKEN) || (good && end != ON_FIVE) ||
               (!SDL_strcmp(W[i].name, "saves from wave 6") && end != ON_COOL);
    }
    srand(5);
    int won = 0;
    for (int n = 0; n < 40; n++) { // whoever presses anything
        static char plan[600];
        int step[PLACES] = {0};
        char *p = plan;
        for (int k = 0; k < 40; k++) {
            int at = rand() % PLACES;
            if (step[at] < 3) {
                char what = step[at] == 0 ? "gfsc"[rand() % 4] : step[at] == 1 ? '+' : (char)('1' + rand() % 2);
                p += SDL_snprintf(p, 5, "%d%c ", at, what);
            }
            step[at]++;
        }
        won += play(&(Way){"chance", plan, -1, 0, true}, false) == ON_FIVE;
    }
    printf("by chance: %d of 40 win\n", won);
    bad += won > 20; // rand() is not the same in all systems
    puts(bad ? "FAIL it is not fair" : "ok   it is fair");
    return bad != 0;
}
