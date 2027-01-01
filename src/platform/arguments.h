/**
 * @file arguments.h
 * @brief What the program is opened with.
 */
#pragma once

/**
 * @brief The words that the program has been opened with, in UTF-8. Windows gives them to main() in the letters of each country, where
 *   a folder such as José cannot be found.
 * @param count how many there are; it can change
 * @param given those of main(), which are the ones that are given back where they are already good
 * @return they last as long as the program
 */
char **arguments_utf8(int *count, char **given);
