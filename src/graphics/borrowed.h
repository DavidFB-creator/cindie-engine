/**
 * @file borrowed.h
 * @brief Letters that the typefaces of the game do not have, from those of the computer of whoever plays. Only for this folder.
 */
#pragma once
#include <SDL3/SDL.h>
#include <stdbool.h>

#include "stb_truetype.h"

/** The most of them that are open: enough for the alphabets of Europe, and for several of the others. */
#define BORROWED_MOST 12

/**
 * @brief Which typeface of the system has a letter.
 * @param letter which one
 * @param later output: it is not known yet, and it has to be asked again in another picture
 * @return its number, for the two that follow, or -1 if there is none
 */
int borrowed_which(Uint32 letter, bool *later);
const stbtt_fontinfo *borrowed_at(int which); ///< one of them
size_t borrowed_size(int which); ///< how long its file is, in bytes
void borrowed_wait(bool on); ///< it is always known at once, though the picture has to wait: for tests
void borrowed_language(const char *code); ///< the language of the game, before the first letter is looked for
void borrowed_quit(void); ///< at the end
