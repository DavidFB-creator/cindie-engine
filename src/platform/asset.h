/**
 * @file asset.h
 * @brief The files of the game: its texts, its questions, its sounds and its letters.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>

bool asset_ready(void); ///< are the files there, and as they came?
/**
 * @brief Reads one of the files of the game.
 * @param name its folder and name inside assets, such as "lang/en.txt"
 * @param len how long it is, output, or NULL
 * @return what it has, with a 0 after it, to be released with SDL_free(); or NULL if there is no such file
 */
void *asset_load(const char *name, size_t *len);
