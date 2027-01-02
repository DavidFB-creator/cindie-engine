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

/** @brief Another map that is the same. */
bool tiles_copy(TileMap *to, const TileMap *from) {
    size_t size = (size_t)from->width * (size_t)from->height;
    char *cells = from->cells ? malloc(size) : NULL;
    if (!cells) {
        return false;
    }
    memcpy(cells, from->cells, size);
    free(to->cells);
    to->cells = cells;
    to->width = from->width;
    to->height = from->height;
    to->size = from->size;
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
    unsigned char letter = (unsigned char)tiles_at(map, column, row);
    return letter < 128 ? (TileKind)map->kinds[letter] : TILE_OPEN; // part of a letter that is not of the usual ones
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
    if (!map->cells) {
        return false;
    }
    // only what is inside of the map, or something very big would take for ever
    int first_row = tiles_index(map, body->y + SKIN), last_row = tiles_index(map, body->y + body->h - SKIN),
        first_column = tiles_index(map, body->x + SKIN), last_column = tiles_index(map, body->x + body->w - SKIN);
    first_row = first_row < 0 ? 0 : first_row;
    first_column = first_column < 0 ? 0 : first_column;
    for (int j = first_row; j <= last_row && j < map->height; j++) {
        for (int i = first_column; i <= last_column && i < map->width; i++) {
            if (tiles_at(map, i, j) == letter) {
                if (column) {
                    *column = i;
                }
                if (row) {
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
    int first = tiles_index(map, front) + way,
        last = tiles_index(map, front + far + (float)way * 2 * SKIN); // also who is already leaning on it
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

/**
 * @brief Cuts a line to the part of it that is between two places, along one way.
 * @param from where the line starts
 * @param far how far it goes
 * @param low the first place
 * @param high the last one
 * @param begins output: from how much of the line it is between them; it is only made bigger
 * @param ends output: until how much; it is only made smaller
 */
static void cut_line(float from, float far, float low, float high, float *begins, float *ends) {
    if (far == 0) {
        *ends = from < low || from > high ? -1 : *ends;
        return;
    }
    float a = (low - from) / far, b = (high - from) / far;
    *begins = fmaxf(*begins, fminf(a, b));
    *ends = fminf(*ends, fmaxf(a, b));
}

/** @brief A number between two. */
static int kept_in(int value, int low, int high) {
    return value < low ? low : value > high ? high : value;
}

/**
 * @brief Can a place be seen from another one?
 *
 * Only the part of the line that is inside of the map is walked, tile by tile. It is always walked in the same order, whoever looks at whom, so that
 * if one sees the other, the other sees the first one. Right through a corner one can see, unless both of the tiles beside it are walls.
 */
bool tiles_sees(const TileMap *map, float x0, float y0, float x1, float y1) {
    if (x1 < x0 || (x1 == x0 && y1 < y0)) {
        float x = x0, y = y0;
        x0 = x1;
        y0 = y1;
        x1 = x;
        y1 = y;
    }
    float far_x = x1 - x0, far_y = y1 - y0, begins = 0, ends = 1;
    cut_line(x0, far_x, 0, (float)map->width * map->size, &begins, &ends);
    cut_line(y0, far_y, 0, (float)map->height * map->size, &begins, &ends);
    if (!(begins <= ends) || !map->cells) {
        return true; // it does not go through the map
    }
    int way_y = far_y < 0 ? -1 : 1;
    int column = kept_in(tiles_index(map, x0 + far_x * begins), 0, map->width - 1),
        row = kept_in(tiles_index(map, y0 + far_y * begins), 0, map->height - 1),
        last_column = kept_in(tiles_index(map, x0 + far_x * ends), 0, map->width - 1),
        last_row = kept_in(tiles_index(map, y0 + far_y * ends), 0, map->height - 1);
    const float same = .001f * map->size; // nearer than this to a corner is right through it
    while (tiles_kind(map, column, row) != TILE_SOLID) {
        if (column == last_column && row == last_row) {
            return true;
        }
        // where the line gets to the next column and to the next row, in units from where it starts, along each way
        float to_x = (float)(column + 1) * map->size - x0,
              to_y = ((float)(row + (way_y > 0)) * map->size - y0) * (float)way_y,
              ahead = to_x * fabsf(far_y) - to_y * far_x; // less than 0: first the column
        bool corner = fabsf(ahead) <= same * fmaxf(far_x, fabsf(far_y));
        if (corner && column != last_column && row != last_row) {
            if (tiles_kind(map, column + 1, row) == TILE_SOLID && tiles_kind(map, column, row + way_y) == TILE_SOLID) {
                return false;
            }
            column++;
            row += way_y;
        } else if (row == last_row || (column != last_column && ahead < 0)) {
            column++;
        } else {
            row += way_y;
        }
    }
    return false;
}
