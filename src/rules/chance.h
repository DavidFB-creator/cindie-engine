/**
 * @file chance.h
 * @brief Chance that can be repeated: with the same seed, everything comes out the same. No drawing and no sound,
 *   so that the rules of a
 * game can be tested on their own.
 *
 * For several things that have nothing to do with one another, such as the map and the prizes, a seed for each: `map = seed + 1; prizes = seed + 2;`. With
 * the same one, they would go in pairs, and who sees the map would know the prizes.
 */
#pragma once
#include <stdbool.h>

/**
 * @brief A whole number by chance.
 * @param seed where chance is at, which moves on
 * @param n how many there are to choose from
 * @return from 0 to n - 1
 */
static inline int chance_index(unsigned *seed, int n) {
    *seed = *seed * 1664525u + 1013904223u;
    unsigned mixed = *seed; // without this, two seeds that are near, such as 1 and 2, would give nearly the same
    mixed = (mixed ^ (mixed >> 16)) * 0x85EBCA6Bu;
    mixed = (mixed ^ (mixed >> 13)) * 0xC2B2AE35u;
    mixed ^= mixed >> 16;
    return n > 0 ? (int)(mixed % (unsigned)n) : 0; // with nothing to choose from, the first
}

/**
 * @brief A number by chance.
 * @param seed where chance is at, which moves on
 * @param low the least
 * @param high the most
 * @return a number between them
 */
static inline float chance_between(unsigned *seed, float low, float high) {
    return low + (high - low) * (float)chance_index(seed, 10001) / 10000.f;
}

/**
 * @brief Yes or no, by chance.
 * @param seed where chance is at, which moves on
 * @param often how often it is yes, from 0, never, to 1, always
 * @return yes or no
 */
static inline bool chance_yes(unsigned *seed, float often) {
    return chance_between(seed, 0, .9999f) < often;
}

/**
 * @brief Puts a list in any order.
 * @param seed where chance is at, which moves on
 * @param list the numbers
 * @param n how many there are
 */
static inline void chance_shuffle(unsigned *seed, int *list, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = chance_index(seed, i + 1), k = list[i];
        list[i] = list[j];
        list[j] = k;
    }
}

/** Things that fit in a bag. */
#define MAX_BAG 256

/**
 * @brief Things to take out one by one: none comes out again until all of them have, also from one game to the
 * next.
 */
typedef struct {
    int left; ///< how many are still in it
    int all; ///< how many there are
    int thing[MAX_BAG]; ///< which ones
} Bag;

/**
 * @brief Takes something out of a bag, which is filled again when it is empty.
 * @param b bag
 * @param all how many things there are, from 0
 * @param seed where chance is at, which moves on
 * @return which one
 */
static inline int bag_take(Bag *b, int all, unsigned *seed) {
    all = all < 1 ? 1 : all > MAX_BAG ? MAX_BAG : all;
    if (b->all != all) {
        for (int i = 0; i < all; i++) {
            b->thing[i] = i;
        }
        chance_shuffle(seed, b->thing, all);
        b->left = b->all = all;
    } else if (!b->left) { // again, but the last half to come out waits at the bottom
        chance_shuffle(seed, b->thing, all / 2);
        chance_shuffle(seed, b->thing + all / 2, all - all / 2);
        b->left = all;
    }
    return b->thing[--b->left];
}

/**
 * @brief Takes several things out of a bag, all different as long as there are enough.
 * @param b bag
 * @param all how many things there are, from 0
 * @param seed where chance is at, which moves on
 * @param out where they go
 * @param n how many
 */
static inline void bag_deal(Bag *b, int all, unsigned *seed, int *out, int n) {
    for (int k = 0; k < n; k++) {
        bool again = true;
        for (int tries = 0; again && tries < MAX_BAG;
            tries++) { // when it is filled again halfway, something could come out twice
            out[k] = bag_take(b, all, seed);
            again = false;
            for (int j = 0; j < k && k < all; j++) {
                again = again || out[j] == out[k];
            }
        }
    }
}
