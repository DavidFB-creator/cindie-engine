/**
 * @file text.h
 * @brief What is said on the screen, in the language of the game.
 */
#pragma once

const char *text_get(const char *key); ///< a text of assets/lang, by its key; the key itself if it is missing
/** Reads a language over the one before; a game uses language_set(), in settings.h. */
void language_load(const char *code);
