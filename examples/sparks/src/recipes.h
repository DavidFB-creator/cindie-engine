/**
 * @file recipes.h
 * @brief The effects, each one with its three parts: it is announced, it happens, and it goes away.
 */
#pragma once
#include <stdbool.h>

/** @brief The sounds, in the order of SOUNDS. */
enum { S_JUMP, S_LAND, S_COIN, S_POWER, S_SHOOT, S_HIT, S_HURT, S_BOOM, S_PRESS, S_HOVER };

/** @brief An effect. */
typedef struct {
    const char *name; ///< key of its text; what it says to whoever plays is under the same one with _says
    float warns; ///< until when it is announced, in seconds; if it goes on all the time, 0
    float hits; ///< until when it happens: here is the brightest of it
    float life; ///< until when there is something left
    void (*step)(float dt); ///< what it throws, and what it does to the stage
    void (*under)(void); ///< what is drawn behind everybody, or NULL
    void (*over)(void); ///< what is drawn over everybody, or NULL
} Recipe;

/** How many there are. */
#define RECIPE_COUNT 20
extern const Recipe RECIPES[RECIPE_COUNT]; ///< all of them

void recipes_start(void); ///< makes the two images that they need
void recipes_begin(void); ///< the clock of the effect, at 0
void recipes_step(int which, float dt); ///< time goes by for it
float recipes_time(void); ///< how long ago it began
