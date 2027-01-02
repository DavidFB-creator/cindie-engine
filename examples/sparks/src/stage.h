/**
 * @file stage.h
 * @brief Where the effects happen: a yard for training, with somebody who hits and a dummy of straw that is hit.
 */
#pragma once
#include "draw/motion.h"
#include "graphics/gfx.h"

/** Where the feet are. */
#define FLOOR 470.f
/** Where the hero stands. */
#define HERO_X 400.f
/** And the dummy. */
#define DUMMY_X 850.f
/** How far the hero goes to hit it from near. */
#define NEAR 372.f

/** @brief What an effect can do to whoever is on the stage. Each picture starts from stage_ready(). */
typedef struct {
    Vec2 hero; ///< how far the hero is from its place
    float hero_seen; ///< from 0 to 1
    float hero_wide; ///< 1 is its own width: less, and it is a column
    float dummy_seen; ///< from 0 to 1
    float dummy_white; ///< from 0 to 1: it has just been hit
    float dark; ///< how much the yard gets darker, from 0 to 1
    Vec2 push; ///< how far the camera has been pushed
} Stage;

extern Stage stage; ///< how it is in this picture
extern Spring dummy_lean; ///< how much the dummy is bent, in radians

void stage_ready(void); ///< everybody in their place
void stage_behind(void); ///< the sky, the hills and the floor
void stage_hero(float x, float y, float opacity,
    Color flat); ///< the hero with its feet there; flat covers it with a colour, if its a is not 0
void stage_dummy(void); ///< the dummy, in its place
