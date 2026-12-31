/**
 * @file door.h
 * @brief The door for agents: somebody from outside, almost always an AI, can look at the game and play it, step by step.
 *
 * It is only open when the game is started with --door, by the program that started it: nothing listens on the network, and a game that
 * is opened as usual does not have it. Buttons and texts are seen without doing anything. What the game shows with these functions can
 * also be read and changed: where somebody is, how much life is left, or an action such as going to another level.
 */
#pragma once
#include <stdbool.h>

void door_number(const char *name,
    float *
        value); ///< shows a number, which can be changed; the value has to last, and the name, of 47 letters at most, is copied
void door_whole(const char *name, int *value); ///< the same, for a whole number
void door_flag(const char *name, bool *value); ///< the same, for yes or no
void door_action(const char *name, void (*action)(void)); ///< something that can be asked for, such as "next_level"
void door_note(const char *text); ///< tells whoever is looking something that has happened
