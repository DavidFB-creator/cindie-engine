/**
 * @file single_copy.h
 * @brief Only one copy of the game at a time.
 */
#pragma once
#include <stdbool.h>

/**
 * @brief Is this the only copy of the game that is open? On Windows, if there is another one, it comes to the front; on Linux a
 * program cannot do that with another one's window.
 * @param base folder of the program: a copy in another folder is another game
 * @param id its name for the system
 * @param title what its window says
 * @return false if there was another one, and this one has to close
 */
bool is_only_copy(const char *base, const char *id, const char *title);
