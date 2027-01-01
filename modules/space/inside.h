/**
 * @file inside.h
 * @brief What the files of this folder share: a list of corners that grows.
 */
#pragma once
#include "space/space.h"

/** @brief Corners that are being put together. */
typedef struct {
    SpaceCorner *all; ///< each three are a triangle
    int count; ///< how many
    int room; ///< for how many there is memory
} Corners;

void corners_add(Corners *to, SpaceCorner corner); ///< one more
/** A flat triangle, which says itself which way it looks: anticlockwise seen from outside. */
void corners_flat(Corners *to, SpaceCorner a, SpaceCorner b, SpaceCorner c);
Mesh corners_done(Corners *of); ///< the shape that they make; and they are gone
