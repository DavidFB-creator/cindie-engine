/**
 * @file tile_set.c
 * @brief How the maps look.
 */
#include "draw/tile_set.h"
#include "platform/asset.h"

/** @brief Reads a map from a text file. */
bool tile_map_load(TileMap *map, const char *name, float size) {
    char *text = asset_load(name, NULL);
    TileMap fresh = {0};
    bool ok = tiles_read(&fresh, text ? text : "", size) && tiles_copy(map, &fresh);
    tiles_free(&fresh);
    if (!ok) {
        SDL_Log("The map %s cannot be read%s", name, map->cells ? ": the one that there was stays" : "");
    }
    SDL_free(text);
    return ok;
}

/** @brief Which of the four: with nothing at its sides, only after it, on both, or only before it. */
static int neighbours(bool before, bool after) {
    return before ? (after ? 2 : 3) : (after ? 1 : 0);
}

/** @brief Which part of the sheet a tile is. */
static Rect part_of(const TileSet *set, const TileMap *map, const TileLook *look, int column, int row) {
    int across = look->column, down = look->row;
    if (look->joined) {
        char me = tiles_at(map, column, row);
        // the edges of the map go on: there, the ground does not end
        across += neighbours(column == 0 || tiles_at(map, column - 1, row) == me,
            column == map->width - 1 || tiles_at(map, column + 1, row) == me);
        down += neighbours(row == 0 || tiles_at(map, column, row - 1) == me,
            row == map->height - 1 || tiles_at(map, column, row + 1) == me);
    }
    return (Rect){(float)across * set->size, (float)down * set->size, set->size, set->size};
}

/** @brief Draws what is seen of a map. */
void tile_set_draw(const TileSet *set, const TileMap *map) {
    if (!map->cells) {
        return;
    }
    Rect seen = transform_seen();
    Vec2 origin = transform_point((Vec2){0, 0}), unit = transform_point((Vec2){1, 1});
    float grow_x = unit.x - origin.x, grow_y = unit.y - origin.y;
    int left = SDL_max(tiles_index(map, seen.x), 0), right = SDL_min(tiles_index(map, seen.x + seen.w), map->width - 1);
    int top = SDL_max(tiles_index(map, seen.y), 0),
        bottom = SDL_min(tiles_index(map, seen.y + seen.h), map->height - 1);
    for (int row = top; row <= bottom; row++) {
        for (int column = left; column <= right; column++) {
            unsigned char letter = (unsigned char)tiles_at(map, column, row);
            const TileLook *look = &set->looks[letter & 127];
            if (letter > 127 || !look->seen) {
                continue;
            }
            // each side goes to a whole pixel, the same one for both neighbours: otherwise, lines would be seen between them
            float x0 = SDL_roundf(origin.x + grow_x * (float)column * map->size),
                  x1 = SDL_roundf(origin.x + grow_x * (float)(column + 1) * map->size),
                  y0 = SDL_roundf(origin.y + grow_y * (float)row * map->size),
                  y1 = SDL_roundf(origin.y + grow_y * (float)(row + 1) * map->size);
            Rect area = {(x0 - origin.x) / grow_x, (y0 - origin.y) / grow_y, (x1 - x0) / grow_x, (y1 - y0) / grow_y};
            image_draw_part(set->sheet, part_of(set, map, look, column, row), area, (ImageStyle){0});
        }
    }
}
