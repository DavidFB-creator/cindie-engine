/**
 * @file writing.h
 * @brief Which drawing of which typeface goes in each place, for the texts in which it is not enough with putting one letter after another: Arabic,
 * where they join, Hebrew, which goes the other way, Hindi, Thai and others. HarfBuzz knows how each alphabet is written. Only for this folder.
 */
#pragma once
#include "graphics/gfx.h"
#include <stdbool.h>

#include "stb_truetype.h"

/** @brief A drawing of a typeface, in its place. */
typedef struct {
    int typeface; ///< which one: 0 and 1 are those of the game, and from there on, the borrowed ones
    int drawing; ///< its number inside the typeface
    float x; ///< how far to the right of where it would be, in pixels
    float y; ///< how far up, in pixels
    float advance; ///< how far the cursor moves after it, in pixels
} Written;

/** @brief A typeface, for whoever draws it. */
typedef struct {
    const stbtt_fontinfo *info; ///< what stb knows about it
    size_t size; ///< of its file, in bytes
} Typeface;

bool writing_needed(const char *text); ///< is it one of those texts? If not, it is drawn as always, which is faster
void writing_own(
    Font font, const stbtt_fontinfo *info, size_t size); ///< the typefaces of the game, before anything else
void writing_language(
    const char *code); ///< the language of the game: some letters are not drawn the same in all of them
Typeface writing_typeface(int which); ///< one of those of Written.typeface
float writing_scale(int which, Font font,
    float pixels); ///< from the units of a typeface to pixels, for a size as that of the letters of the game
/**
 * @brief Finds the drawings of a text.
 * @param font which typeface of the game
 * @param pixels its size
 * @param text in UTF-8, in one line
 * @param count output: how many there are
 * @return them, from left to right, until the next call
 */
const Written *writing_find(Font font, int pixels, const char *text, int *count);
