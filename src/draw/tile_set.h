/**
 * @file tile_set.h
 * @brief How the maps of rules/tiles.h look: which drawing of a sheet each letter is.
 */
#pragma once
#include "graphics/images.h"
#include "rules/tiles.h"

/** @brief How a letter looks. */
typedef struct {
    bool seen; ///< it has a drawing; without it, nothing is drawn
    /**
     * Its drawing depends on its neighbours, so that a group of them looks like a single thing. Then it is not one drawing but 4 x 4:
     * by columns, alone, with more of them on its right, on both sides and on its left; by rows, the same with under it, both and over it.
     */
    bool joined;
    int column; ///< where it is in the sheet, counted in drawings; if it is joined, the first of the 16
    int row; ///< the same, downwards
} TileLook;

/** @brief The drawings of a map. */
typedef struct {
    Image sheet; ///< all of them, in an image
    float size; ///< how big each one is there, in its pixels
    TileLook looks[128]; ///< for each letter: set.looks['#'] = (TileLook){.seen = true, .joined = true}
} TileSet;

/**
 * @brief Reads a map from a text file.
 * @param map output; the kinds that it had stay
 * @param name its folder and name inside assets, such as "maps/cave.txt"
 * @param size how big a tile is, in design units
 * @return false if it cannot be read, or is empty: then the map stays as it was
 */
bool tile_map_load(TileMap *map, const char *name, float size);
void tile_set_draw(const TileSet *set,
    const TileMap *map); ///< draws what is seen of a map, however big it is, with its corner at 0, 0
