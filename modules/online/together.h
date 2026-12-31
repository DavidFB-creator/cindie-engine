/**
 * @file together.h
 * @brief All of them play the same game at the same time: only what each one presses is sent, and each computer works out the rest.
 *
 * It is for fights, platforms and strategy, of two to four, where all has to be the same for all. It needs the game to be exact: steps of the
 * same length, chance from rules/chance.h with the same seed, nothing of input.time or of the screen in the rules, and the same version of
 * the game on the same kind of system. If two of them stop agreeing, together_agrees() says so.
 *
 * What is pressed is used a few steps later, so that it has time to arrive. If it does not, all of them wait. It uses nothing of the engine.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/** The most players. */
#define TOGETHER_MOST 8
/** The most bytes that what somebody presses can take. */
#define TOGETHER_INPUT 16
/** The longest that together_write() writes. */
#define TOGETHER_PACKET 700

/** @brief A game that all of them play. */
typedef struct Together Together;

/**
 * @brief Starts. All of them have to start with the same numbers, except for `me`: the host sends them.
 * @param players how many places there are, up to TOGETHER_MOST
 * @param here which of them are taken: bit 0 is player 0
 * @param me which player this one is
 * @param size how many bytes what one presses takes, up to TOGETHER_INPUT
 * @param late how many steps later it is used: the longest ping / 2, in steps, and 2 more; from 1 to 20
 * @return NULL if a number makes no sense
 */
Together *together_new(int players, unsigned here, int me, int size, int late);
void together_free(Together *together); ///< gives its memory back
/**
 * @brief Once in each step of the game.
 * @param together all of it
 * @param mine what this player is pressing now
 * @param all what each one presses in this step, one after the other: `players` times `size` bytes; zeros for whoever is not there
 * @return false if something is missing: this step is not played, and it is tried again in the next one
 */
bool together_step(Together *together, const void *mine, void *all);
/** What has to be sent to all the others in each step, not for sure: what gets lost goes again in the next one. How long it is. */
int together_write(Together *together, uint8_t *packet, int room);
void together_read(Together *together, int from, const uint8_t *packet, int size); ///< what another one has sent
void together_sum(Together *together,
    uint32_t sum); ///< after each step: a number made with all that matters of the game, to compare it
bool together_agrees(const Together *together); ///< false if somebody has come to something different: it cannot go on
int together_waits_for(const Together *together); ///< who is missing for the next step, or -1
/** Somebody has left. Only the host calls it, and sends what it writes to all, for sure. How long it is. */
int together_leave(Together *together, int player, uint8_t *packet, int room);
void together_left(Together *together, const uint8_t *packet, int size); ///< the others, when that arrives
