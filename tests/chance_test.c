/**
 * @file chance_test.c
 * @brief Tests of chance: with the same seed it is always the same, and it is fair.
 */
#include "check.h"
#include "rules/chance.h"

/** @brief Two seeds that are near have nothing to do with each other: the map does not give the prizes away. */
static void test_near_seeds(void) {
    enum { SIDES = 10, TRIES = 20000 };

    int pairs[SIDES] = {0}, most = 0, least = TRIES;
    for (int i = 0; i < TRIES; i++) {
        unsigned map = (unsigned)i * 7919u, prizes = map + 1;
        pairs[(chance_index(&prizes, SIDES) - chance_index(&map, SIDES) + SIDES) % SIDES]++;
    }
    for (int i = 0; i < SIDES; i++) {
        most = pairs[i] > most ? pairs[i] : most;
        least = pairs[i] < least ? pairs[i] : least;
    }
    check(most < TRIES / SIDES * 12 / 10 && least > TRIES / SIDES * 8 / 10,
        "a seed and the next one have nothing to do with each other");
}

int main(void) {
    test_near_seeds();
    unsigned a = 7, b = 7, c = 8;
    bool same = true, other = false;
    for (int i = 0; i < 1000; i++) {
        int x = chance_index(&a, 1000);
        same = same && x == chance_index(&b, 1000);
        other = other || x != chance_index(&c, 1000);
    }
    check(same, "the same seed gives the same");
    check(other, "and another one, something else");

    int times[6] = {0};
    for (int i = 0; i < 60000; i++) {
        times[chance_index(&a, 6)]++;
    }
    bool fair = true;
    for (int i = 0; i < 6; i++) {
        fair = fair && times[i] > 9500 && times[i] < 10500;
    }
    check(fair, "each side of a die comes out about as often");
    check(!chance_index(&a, 0), "with nothing to choose from, the first");

    int list[52], seen[52] = {0};
    for (int i = 0; i < 52; i++) {
        list[i] = i;
    }
    chance_shuffle(&a, list, 52);
    bool all = true, moved = false;
    for (int i = 0; i < 52; i++) {
        seen[list[i]]++;
        moved = moved || list[i] != i;
    }
    for (int i = 0; i < 52; i++) {
        all = all && seen[i] == 1;
    }
    check(all && moved, "shuffling changes the order, and nothing is lost");

    Bag bag = {0};
    bool once = true;
    for (int round = 0; round < 20; round++) {
        int out[10] = {0};
        for (int i = 0; i < 10; i++) {
            out[bag_take(&bag, 10, &a)]++;
        }
        for (int i = 0; i < 10; i++) {
            once = once && out[i] == 1;
        }
    }
    check(once, "nothing comes out of a bag again until everything has");
    return bad > 0;
}
