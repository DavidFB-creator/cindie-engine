/**
 * @file system_fonts.h
 * @brief The typefaces that the computer of whoever plays already has, for the letters that those of the game do not.
 */
#pragma once

/**
 * @brief Finds them. It looks through folders, so it can take a moment: in a thread.
 * @param language the code of the language of the game, such as "ja": the same letter is not drawn the same in Japan and in China
 * @param count output, how many there are
 * @return their files, from the first that has to be tried to the last; to be released, in one go, with SDL_free(). NULL if there are none
 */
char **system_fonts(const char *language, int *count);
