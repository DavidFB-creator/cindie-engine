/**
 * @file order.h
 * @brief In which order letters are drawn. In Hebrew and in Arabic they go from right to left, but the numbers and the names in other alphabets
 * that are in the middle do not: a text is kept as it is read, and here it is known how it is seen. It is the algorithm of Unicode, UAX 9,
 * without its invisible marks for putting one direction inside another.
 */
#pragma once
#include <SDL3/SDL_stdinc.h>
#include <stdbool.h>

/** The longest text that is put in order, in letters. Of a longer one, only these are drawn, and as they come. */
#define ORDER_MOST 1024

void order_language(const char *
        code); ///< the language of the game: in those that go from right to left, so do the texts that have any letter of them
bool order_from_right(const char *text); ///< does it start from the right?
/**
 * @brief Says which way each letter of a text goes.
 * @param text in UTF-8, in one line
 * @param letters output, each of its letters: room for ORDER_MOST
 * @param levels output, for each one: if it is odd, it goes from right to left; the higher ones are inside of the others
 * @return how many there are, or 0 if it is too long
 */
int order_find(const char *text, Uint32 *letters, Uint8 *levels);
/**
 * @brief Puts things in the order in which they are seen, from left to right.
 * @param levels the one of each of them
 * @param count how many, ORDER_MOST at most
 * @param place output: which one goes in each place
 */
void order_turn(const Uint8 *levels, int count, Uint16 *place);
