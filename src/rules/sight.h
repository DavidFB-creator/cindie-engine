/**
 * @file sight.h
 * @brief What is seen from a place, with walls in the way: for lights and their shadows, or for what a guard can see. Nothing is drawn here.
 */
#pragma once
#include "rules/tiles.h"
#include <stdbool.h>

/** The most walls that are looked at from a place. */
#define SIGHT_WALLS 512
/** The most corners of what is seen: with fewer, some may be missing. */
#define SIGHT_CORNERS (12 * SIGHT_WALLS + 64)

/** @brief A place. */
typedef struct {
    float x; ///< in design units
    float y; ///< the same, downwards
} SightPoint;

/** @brief Something straight that nothing is seen through. */
typedef struct {
    SightPoint a; ///< where it starts
    SightPoint b; ///< and where it ends
    /**
     * It only stops those who have it on the right of the way from a to b, and nothing gets into it. With the four sides of a box, clockwise
     * and like this, all of the box is seen, and nothing behind it.
     */
    bool back;
} SightWall;

/** @brief Who looks. */
typedef struct {
    float x; ///< where they are
    float y; ///< the same, downwards
    float reach; ///< how far they see
    float angle; ///< to where, in radians, clockwise; 0 is to the right
    float spread; ///< how wide, in radians; 0 is all around
    float into; ///< how much of a wall is seen before it stops them: with 0, not even its face
} SightFrom;

/**
 * @brief What is seen from a place.
 * @param from who looks
 * @param walls what is in the way
 * @param count how many, SIGHT_WALLS at most
 * @param out the corners of what is seen, one after the other around the place, clockwise. With each two of them and the place, there is a
 *   triangle where all is seen. If it is all around, the first one is also the last. It goes a bit further than the reach, so that a circle
 *   of that size fits
 * @param most how many fit there; SIGHT_CORNERS is always enough
 * @return how many there are
 */
int sight_from(const SightFrom *from, const SightWall *walls, int count, SightPoint *out, int most);

/**
 * @brief The walls of a map: the edges between what is solid and what is not. Those that are in a row are only one.
 * @param map the map, with its corner at 0, 0
 * @param left from where, in design units
 * @param top the same
 * @param right to where
 * @param bottom the same
 * @param out where they go
 * @param most how many fit there
 * @return how many there are
 */
int sight_walls(const TileMap *map, float left, float top, float right, float bottom, SightWall *out, int most);
