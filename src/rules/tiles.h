/**
 * @file tiles.h
 * @brief Maps made of square tiles, and bodies that move in them without going through. Nothing is drawn here: see draw/tile_set.h.
 *
 * A map is a text: each letter is a tile, each line a row, and a space is air. So it can be read, written and changed by anybody.
 */
#pragma once
#include <stdbool.h>

/** The most tiles that a map can have, in each direction. */
#define MAX_TILES 4096

/** @brief What a tile is for whoever moves. */
typedef enum {
    TILE_OPEN, ///< nothing: it can be crossed
    TILE_SOLID, ///< it cannot be crossed from anywhere
    TILE_LEDGE ///< only from above: it can be jumped through, and stood on
} TileKind;

/** @brief A map. */
typedef struct {
    int width; ///< in tiles
    int height; ///< in tiles
    float size; ///< how big a tile is, in design units
    char *cells; ///< its letters, by rows
    unsigned char
        kinds[128]; ///< the TileKind of each letter: map.kinds['#'] = TILE_SOLID. All of them start as TILE_OPEN
} TileMap;

/** @brief Somebody that moves in a map: a box. */
typedef struct {
    float x; ///< its left side
    float y; ///< its top
    float w; ///< its width
    float h; ///< its height
    float speed_x; ///< how fast it goes, in units a second
    float speed_y; ///< the same, downwards
    float
        slips; ///< if only a corner stops its head when it goes up, how far it can be moved aside to go round it; 16 is a good number for tiles of 48
    bool drops; ///< it wants to go down through the ledges
    bool on_floor; ///< output: there is something under it
    bool on_ceiling; ///< output: it has just hit its head
    int on_wall; ///< output: -1 if it has just hit something on its left, 1 on its right, or 0
} TileBody;

/**
 * @brief Reads a map from a text. Rows that are too short are filled with air.
 * @param map output; the kinds that it had stay
 * @param text its letters, with a line for each row
 * @param size how big a tile is, in design units
 * @return false, and an empty map, if there is nothing in the text, it is too big or there is no memory
 */
bool tiles_read(TileMap *map, const char *text, float size);
/**
 * @brief Copies the tiles of a map to another one, such as to begin again with the one that was read, before anybody took its coins.
 * @param to output; the kinds that it had stay
 * @param from which one
 * @return false, and nothing changes, if there is nothing in it or there is no memory
 */
bool tiles_copy(TileMap *to, const TileMap *from);
void tiles_free(TileMap *map); ///< gives its memory back; its kinds stay
char tiles_at(const TileMap *map, int column, int row); ///< the letter of a tile; outside of the map, a space
void tiles_set(TileMap *map, int column, int row, char letter); ///< changes a tile; outside of the map, nothing happens
TileKind tiles_kind(const TileMap *map, int column, int row); ///< what a tile is for whoever moves
int tiles_index(const TileMap *map, float place); ///< in which column is an x, or in which row a y

/**
 * @brief Looks for the next tile with a letter, by rows: to put things where the map says.
 * @param map the map
 * @param letter what is looked for
 * @param column where the last one was, or -1 to start; then, where this one is
 * @param row the same: 0 to start
 * @return false if there are no more
 */
bool tiles_next(const TileMap *map, char letter, int *column, int *row);

/**
 * @brief Does a body touch any tile with this letter? For spikes, coins or water.
 * @param map the map
 * @param body who
 * @param letter which one
 * @param column output: in which column, or NULL
 * @param row output: in which row, or NULL; one can be asked for without the other
 * @return whether it does
 */
bool tiles_touch(const TileMap *map, const TileBody *body, char letter, int *column, int *row);

/**
 * Is there nothing solid between two places? If one sees the other, the other sees the first one. Right through the corner of a wall one can see,
 * but not between two walls that touch each other by their corners.
 */
bool tiles_sees(const TileMap *map, float x0, float y0, float x1, float y1);

/**
 * @brief Moves a body with its speed, first to the sides and then up or down. What it hits stops it, however fast it goes.
 * @param map the map
 * @param body who; its place, its speed and its outputs change
 * @param dt seconds
 */
void tiles_move(const TileMap *map, TileBody *body, float dt);
