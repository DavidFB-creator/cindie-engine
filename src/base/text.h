/**
 * @file text.h
 * @brief What is said on the screen, in the language of the game.
 */
#pragma once

const char *text_get(const char *key); ///< a text of assets/lang, by its key; the key itself if it is missing
void language_forget(
    void); ///< none of the texts is known any more: before another language, or what it does not have would stay in the one before
/** Reads a language over the one before; a game uses language_set(), in settings.h. */
void language_load(const char *code);
