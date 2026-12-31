/**
 * @file paths.c
 * @brief The way to a place in a map.
 */
#include "rules/paths.h"
#include <stdlib.h>

/** @brief Gives its memory back. */
void paths_free(PathMap *paths) {
    free(paths->steps);
    free(paths->queue);
    *paths = (PathMap){0};
}

/** @brief Room for a map of this size. */
static bool make_room(PathMap *paths, int width, int height) {
    if (paths->width == width && paths->height == height && paths->steps) {
        return true;
    }
    paths_free(paths);
    size_t count = (size_t)width * (size_t)height;
    paths->steps = count ? malloc(count * sizeof *paths->steps) : NULL;
    paths->queue = count ? malloc(count * sizeof *paths->queue) : NULL;
    if (!paths->steps || !paths->queue) {
        paths_free(paths);
        return false;
    }
    paths->width = width;
    paths->height = height;
    return true;
}

/** @brief Measures how far everything is from a place: it goes out from there like water, one tile at a time. */
bool paths_measure(PathMap *paths, const TileMap *map, int column, int row) {
    static const int WAYS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    if (!make_room(paths, map->width, map->height)) {
        return false;
    }
    for (int i = 0; i < map->width * map->height; i++) {
        paths->steps[i] = -1;
    }
    if (column < 0 || row < 0 || column >= map->width || row >= map->height ||
        tiles_kind(map, column, row) == TILE_SOLID) {
        return false;
    }
    int first = 0, last = 0;
    paths->queue[last++] = row * map->width + column;
    paths->steps[row * map->width + column] = 0;
    while (first < last) {
        int here = paths->queue[first++], x = here % map->width, y = here / map->width;
        for (int k = 0; k < 4; k++) {
            int i = x + WAYS[k][0], j = y + WAYS[k][1], at = j * map->width + i;
            if (i >= 0 && j >= 0 && i < map->width && j < map->height && paths->steps[at] < 0 &&
                tiles_kind(map, i, j) != TILE_SOLID) {
                paths->steps[at] = paths->steps[here] + 1;
                paths->queue[last++] = at;
            }
        }
    }
    return true;
}

/** @brief How many steps there are from a tile. */
int paths_steps(const PathMap *paths, int column, int row) {
    bool inside = column >= 0 && row >= 0 && column < paths->width && row < paths->height;
    return inside && paths->steps ? paths->steps[row * paths->width + column] : -1;
}

/** @brief Which tile comes next. */
bool paths_next(const PathMap *paths, int *column, int *row) {
    int x = *column, y = *row, least = paths_steps(paths, x, y);
    if (least <= 0) {
        return false;
    }
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) {
            int steps = paths_steps(paths, x + i, y + j);
            bool corner = i && j && (paths_steps(paths, x + i, y) < 0 || paths_steps(paths, x, y + j) < 0);
            if (steps >= 0 && steps < least && !corner) {
                least = steps;
                *column = x + i;
                *row = y + j;
            }
        }
    }
    return *column != x || *row != y;
}
