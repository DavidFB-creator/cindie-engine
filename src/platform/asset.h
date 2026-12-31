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

// ---------- only for src/run, while a game is being made: see run/live.h

/** From here on, files are read from this folder, and only what is not there comes from the closed one. NULL for never. */
void asset_live(const char *folder);
bool asset_is_live(void); ///< can the files change while the game is open?
/** One that has been read and is not the same any more: its name, or NULL if there is no other. Call it until there is none. */
const char *asset_changed(void);
