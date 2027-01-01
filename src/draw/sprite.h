/**
 * @file sprite.h
 * @brief Drawings that move: one after the other, from a sheet where all of them have the same size.
 */
#pragma once
#include "graphics/images.h"

/** @brief A way of moving, such as running. They have to last: usually, static const. */
typedef struct {
    int row; ///< in which row of the sheet it is
    int first; ///< its first drawing, counted from the left
    int count; ///< how many it has
    float per_second; ///< how many are seen in a second
    bool once; ///< it stops at the last one, instead of starting again
    const float *
        lasts; ///< if it is not NULL, how many seconds each drawing is seen, one by one: a blow is quick, and its end is held
} Animation;

/** @brief Something drawn with a sheet. */
typedef struct {
    Image sheet; ///< the sheet
    float width; ///< how wide each drawing is there, in its pixels
    float height; ///< how high
    const Animation *now; ///< how it is moving; sprite_play() changes it
    float time; ///< seconds since it started
} Sprite;

void sprite_play(Sprite *sprite,
    const Animation *animation); ///< moves in another way; if it is the one that it already had, it goes on
void sprite_restart(Sprite *sprite, const Animation *animation); ///< the same, but always from its first drawing
bool sprite_update(
    Sprite *sprite, float dt); ///< time goes by: once per picture. True when one that is only once has just ended
int sprite_drawing(const Sprite *sprite); ///< which drawing it is now, counted from the first of its animation

/**
 * @brief Draws it, standing at a place.
 * @param sprite which one
 * @param x its middle
 * @param y its feet
 * @param grow how big a pixel of its sheet is, in design units
 * @param flip it looks the other way
 * @param style an effect or a tint, or (ImageStyle){0}
 */
void sprite_draw(const Sprite *sprite, float x, float y, float grow, bool flip, ImageStyle style);
