/**
 * @file inside.h
 * @brief What the files of this folder share. Nothing outside of it can use this.
 */
#pragma once
#include <stdbool.h>

/** @brief What the door needs from the engine. */
typedef struct {
    bool (*step)(void); ///< a sixtieth of a second more, always the same; false if the game has closed
    bool (*live)(void); ///< one picture more in the window, at its pace; false if the game has closed
    bool (*shot)(const char *png); ///< saves the last picture
    int (*sound)(const char *wav); ///< saves what has been heard since the last time; how many moments, or -1
    /** a step more, and how many milliseconds the game and its drawing have taken; false if the game has closed */
    bool (*measure)(float *thinks, float *draws);
    bool shown; ///< there is a window, and somebody may be looking at it
} DoorHost;

int floats_by_size(const void *a, const void *b); ///< compares two numbers, for sorting them
void game_changed(const char *name); ///< tells the game that one of its files has changed
void door_run(const DoorHost *host); ///< does what it is told until the game closes, or whoever opened it goes away
const char *input_act(const char *
        what); ///< does one thing of a script, such as "ok" or "click=640=360", in the next picture; what is wrong with it, or NULL
void door_hears(void); ///< from now on, what is said in the log is for whoever is at the door
