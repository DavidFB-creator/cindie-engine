/**
 * @file paths.h
 * @brief The way to a place in a map of tiles: how far each tile is from it, and which one comes next. For enemies, towers and strategy.
 *
 * It is measured once for a place, and then it is good for as many as want to go there: a thousand enemies cost the same as one.
 */
#pragma once
#include "rules/tiles.h"

/** @brief How far all the tiles of a map are from a place. The first time, all zeros. */
typedef struct {
    int width; ///< in tiles
    int height; ///< in tiles
    int *steps; ///< for each tile, by rows, how many there are to the place, or -1 if there is no way
    int *queue; ///< the tiles that still have to be looked at, while it is measured
} PathMap;

/**
 * @brief Measures how far everything is from a place. Only the solid tiles are in the way.
 *
 * It looks at each tile once: with a map of 100 x 100 it is a moment, but do it when the place or the map changes, and not for each enemy.
 * @param paths output; its memory is used again the next time
 * @param map the map
 * @param column where everybody wants to go
 * @param row the same, downwards
 * @return false if the place is out of the map, or is solid, or there is no memory: then nobody finds the way
 */
bool paths_measure(PathMap *paths, const TileMap *map, int column, int row);
int paths_steps(
    const PathMap *paths, int column, int row); ///< how many steps there are from a tile, or -1 if there is no way
/**
 * @brief Which tile comes next on the way. Also in diagonal, but not cutting the corner of a wall.
 * @param paths where to
 * @param column where it is now, and then where it has to go
 * @param row the same, downwards
 * @return false if it is already there, or if there is no way
 */
bool paths_next(const PathMap *paths, int *column, int *row);
void paths_free(PathMap *paths); ///< gives its memory back
