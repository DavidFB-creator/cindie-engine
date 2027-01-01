/**
 * @file tiles.c
 * @brief Maps made of tiles, and how a body moves in them.
 */
#include "rules/tiles.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** Two things closer than this touch, but one is not inside the other. */
#define SKIN .01f

/** @brief Reads a map from a text. */
bool tiles_read(TileMap *map, const char *text, float size) {
    tiles_free(map);
    int width = 0, height = 1, column = 0;
    size_t last = 0, n = 0;
    for (; text[n]; n++) { // the empty lines at the end are not rows
        last = text[n] != '\n' && text[n] != '\r' ? n + 1 : last;
    }
    for (size_t i = 0; i < last; i++) {
        if (text[i] == '\n') {
            column = 0;
            height++;
        } else if (text[i] != '\r') {
            column++;
            width = column > width ? column : width;
        }
        if (width > MAX_TILES || height > MAX_TILES) {
            return false;
        }
    }
    char *cells = width && size > 0 ? malloc((size_t)width * (size_t)height) : NULL;
    if (!cells) {
        return false;
    }
    memset(cells, ' ', (size_t)width * (size_t)height);
    int row = column = 0;
    for (size_t i = 0; i < last; i++) {
        if (text[i] == '\n') {
            column = 0;
            row++;
        } else if (text[i] != '\r') {
            cells[row * width + column++] = text[i];
        }
    }
    map->width = width;
    map->height = height;
    map->size = size;
    map->cells = cells;
    return true;
}

/** @brief Gives its memory back. */
void tiles_free(TileMap *map) {
    free(map->cells);
    map->cells = NULL;
    map->width = map->height = 0;
}

/** @brief Is there a tile there? */
static bool inside_map(const TileMap *map, int column, int row) {
    return column >= 0 && row >= 0 && column < map->width && row < map->height;
}

/** @brief The letter of a tile. */
char tiles_at(const TileMap *map, int column, int row) {
    return inside_map(map, column, row) ? map->cells[row * map->width + column] : ' ';
}

/** @brief Changes a tile. */
void tiles_set(TileMap *map, int column, int row, char letter) {
    if (inside_map(map, column, row)) {
        map->cells[row * map->width + column] = letter;
    }
}

/** @brief What a tile is for whoever moves. */
TileKind tiles_kind(const TileMap *map, int column, int row) {
    return (TileKind)map->kinds[(unsigned char)tiles_at(map, column, row) & 127];
}

/** @brief The column of an x, or the row of a y. Very far away, all places are the same one. */
int tiles_index(const TileMap *map, float place) {
    return (int)fmaxf(fminf(floorf(place / map->size), 1e6f), -1e6f);
}

/** @brief The next tile with a letter. */
bool tiles_next(const TileMap *map, char letter, int *column, int *row) {
    for (int i = *row * map->width + *column + 1; i < map->width * map->height; i++) {
        if (map->cells[i] == letter) {
            *column = i % map->width;
            *row = i / map->width;
            return true;
        }
    }
    return false;
}

/** @brief Does a body touch a tile with this letter? */
bool tiles_touch(const TileMap *map, const TileBody *body, char letter, int *column, int *row) {
    int last_row = tiles_index(map, body->y + body->h - SKIN), last_column = tiles_index(map, body->x + body->w - SKIN);
    for (int j = tiles_index(map, body->y + SKIN); j <= last_row; j++) {
        for (int i = tiles_index(map, body->x + SKIN); i <= last_column; i++) {
            if (inside_map(map, i, j) && tiles_at(map, i, j) == letter) {
                if (column && row) {
                    *column = i;
                    *row = j;
                }
                return true;
            }
        }
    }
    return false;
}

/** @brief Does anything in a column stop a body that is going into it? */
static bool column_stops(const TileMap *map, const TileBody *body, int column) {
    int last = tiles_index(map, body->y + body->h - SKIN);
    for (int row = tiles_index(map, body->y + SKIN); row <= last; row++) {
        if (tiles_kind(map, column, row) == TILE_SOLID) {
            return true;
        }
    }
    return false;
}

/** @brief The same with a row. The ledges only stop whoever falls and does not want to drop. */
static bool row_stops(const TileMap *map, const TileBody *body, int row, bool ledges) {
    int last = tiles_index(map, body->x + body->w - SKIN);
    for (int column = tiles_index(map, body->x + SKIN); column <= last; column++) {
        TileKind kind = tiles_kind(map, column, row);
        if (kind == TILE_SOLID || (ledges && kind == TILE_LEDGE)) {
            return true;
        }
    }
    return false;
}

/** @brief Leaves out the tiles outside of the map, where there is only air: whoever comes from very far does not look at all of them. */
static void only_inside(int count, int way, int *first, int *last) {
    if (way > 0) {
        *first = *first > 0 ? *first : 0;
        *last = *last < count ? *last : count - 1;
    } else {
        *first = *first < count ? *first : count - 1;
        *last = *last > 0 ? *last : 0;
    }
}

/** @brief To the sides. Only the columns that it goes into are looked at, one by one: nothing is jumped over. */
static void move_across(const TileMap *map, TileBody *body, float far) {
    int way = far > 0 ? 1 : -1;
    float front = far > 0 ? body->x + body->w - SKIN : body->x + SKIN;
    int first = tiles_index(map, front) + way, last = tiles_index(map, front + far);
    only_inside(map->width, way, &first, &last);
    for (int column = first; (last - column) * way >= 0; column += way) {
        if (column_stops(map, body, column)) {
            body->x = far > 0 ? (float)column * map->size - body->w : (float)(column + 1) * map->size;
            body->speed_x = 0;
            body->on_wall = way;
            return;
        }
    }
    body->x += far;
}

/** @brief Goes round the corner that stops its head, if that is near enough. First to the side to which it was going. */
static bool slip_round(const TileMap *map, TileBody *body, int row) {
    int first = body->speed_x < 0 ? -1 : 1;
    for (int side = first, tried = 0; tried < 2; side = -side, tried++) {
        TileBody moved = *body;
        // to the right, until its left side is in the next column; to the left, until the right one is in the one before
        moved.x = side > 0 ? (float)(tiles_index(map, body->x + SKIN) + 1) * map->size
                           : (float)tiles_index(map, body->x + body->w - SKIN) * map->size - body->w;
        if (fabsf(moved.x - body->x) > body->slips || row_stops(map, &moved, row, false)) {
            continue;
        }
        bool fits = true;
        for (int i = tiles_index(map, moved.y + SKIN); i <= tiles_index(map, moved.y + moved.h - SKIN); i++) {
            fits = fits && !row_stops(map, &moved, i, false);
        }
        if (fits) {
            body->x = moved.x;
            return true;
        }
    }
    return false;
}

/** @brief Up or down. Whoever does not go up also looks right under its feet: standing still is to be on the floor. */
static void move_down(const TileMap *map, TileBody *body, float far) {
    bool falls = far >= 0;
    int way = falls ? 1 : -1;
    float front = falls ? body->y + body->h - SKIN : body->y + SKIN;
    int first = tiles_index(map, front) + way, last = tiles_index(map, front + far + (falls ? 2 * SKIN : 0));
    only_inside(map->height, way, &first, &last);
    for (int row = first; (last - row) * way >= 0; row += way) {
        if (row_stops(map, body, row, falls && !body->drops) && (falls || !slip_round(map, body, row))) {
            body->y = falls ? (float)row * map->size - body->h : (float)(row + 1) * map->size;
            body->speed_y = 0;
            body->on_floor = falls;
            body->on_ceiling = !falls;
            return;
        }
    }
    body->y += far;
}

/** @brief Moves a body. */
void tiles_move(const TileMap *map, TileBody *body, float dt) {
    body->on_floor = body->on_ceiling = false;
    body->on_wall = 0;
    if (!map->cells) {
        return;
    }
    if (body->speed_x != 0) {
        move_across(map, body, body->speed_x * dt);
    }
    move_down(map, body, body->speed_y * dt);
}

/** @brief Is there nothing solid between two places? It goes from tile to tile along the line, without missing any. */
bool tiles_sees(const TileMap *map, float x0, float y0, float x1, float y1) {
    int column = tiles_index(map, x0), row = tiles_index(map, y0), last_column = tiles_index(map, x1),
        last_row = tiles_index(map, y1);
    float far_x = fabsf(x1 - x0), far_y = fabsf(y1 - y0);
    int way_x = x1 > x0 ? 1 : -1, way_y = y1 > y0 ? 1 : -1;
    // how much of the line is left until the next column and the next row
    float next_x = far_x > 0 ? ((float)(column + (way_x > 0)) * map->size - x0) * (float)way_x / far_x : 2;
    float next_y = far_y > 0 ? ((float)(row + (way_y > 0)) * map->size - y0) * (float)way_y / far_y : 2;
    int most = abs(last_column - column) + abs(last_row - row);
    for (int i = 0; i <= most && i < 2 * MAX_TILES; i++) {
        if (tiles_kind(map, column, row) == TILE_SOLID) {
            return false;
        }
        if (next_x < next_y) {
            column += way_x;
            next_x += map->size / far_x;
        } else {
            row += way_y;
            next_y += far_y > 0 ? map->size / far_y : 2;
        }
    }
    return true;
}
