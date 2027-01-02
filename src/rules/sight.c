/**
 * @file sight.c
 * @brief What is seen from a place, with walls in the way.
 *
 * What is seen only changes at the ends of the walls, so it is only looked at there, a hair before and a hair after each one. All those
 * looks are put in order, and each wall shortens those that are between its two ends.
 */
#include "rules/sight.h"
#include <math.h>
#include <stdlib.h>

/** Half a turn, in radians. */
#define HALF_TURN 3.14159265f
/** How far to each side of the end of a wall is looked at, in radians. */
#define HAIR 2e-4f
/** Looks that there always are, so that what is far is round. */
#define ROUND 32

/** @brief A look in one direction. */
typedef struct {
    float angle; ///< from the direction in which it starts, always growing
    float far; ///< how far it gets
    const SightWall *wall; ///< what stops it, or NULL
} Look;

/** @brief An angle between -half a turn and half a turn. */
static float turned(float angle) {
    return angle - 2 * HALF_TURN * floorf((angle + HALF_TURN) / (2 * HALF_TURN));
}

/** @brief In order, for qsort(). */
static int by_angle(const void *a, const void *b) {
    float x = ((const Look *)a)->angle, y = ((const Look *)b)->angle;
    return (x > y) - (x < y);
}

/** @brief The first look that is not before an angle. */
static int first_after(const Look *looks, int count, float angle) {
    int low = 0, high = count;
    while (low < high) {
        int middle = (low + high) / 2;
        if (looks[middle].angle < angle) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low;
}

/** @brief How near a wall gets to 0, 0, squared. */
static float nearest(SightPoint a, SightPoint b) {
    float x = b.x - a.x, y = b.y - a.y, length = x * x + y * y, t = length > 0 ? -(a.x * x + a.y * y) / length : 0;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    float px = a.x + x * t, py = a.y + y * t;
    return px * px + py * py;
}

/** @brief A wall shortens the looks that go through it. The angles are those of its ends, less than half a turn one from the other. */
static void shorten(Look *looks, int count, const SightWall *wall, float start, float from, float to) {
    const SightPoint a = wall->a, b = wall->b;
    float x = b.x - a.x, y = b.y - a.y, cross = a.x * y - a.y * x;
    for (int i = first_after(looks, count, from); i < count && looks[i].angle <= to; i++) {
        float angle = start + looks[i].angle, towards = cosf(angle) * y - sinf(angle) * x;
        float far = fabsf(towards) > 1e-9f ? cross / towards : looks[i].far;
        if (far >= 0 && far < looks[i].far) {
            looks[i].far = far;
            looks[i].wall = wall;
        }
    }
}

/** @brief Where a wall goes out of what is reached, which is a circle: 0, 1 or 2 places. */
static int leaves(SightWall w, float edge, SightPoint *out) {
    float x = w.b.x - w.a.x, y = w.b.y - w.a.y, a = x * x + y * y, b = w.a.x * x + w.a.y * y,
          inside = b * b - a * (w.a.x * w.a.x + w.a.y * w.a.y - edge * edge);
    int n = 0;
    for (int side = -1; side <= 1 && a > 0 && inside > 0; side += 2) {
        float t = (-b + (float)side * sqrtf(inside)) / a;
        if (t > 0 && t < 1) {
            out[n++] = (SightPoint){w.a.x + x * t, w.a.y + y * t};
        }
    }
    return n;
}

/** @brief Where two walls cross. The ends of the walls are looked at, but this is another place where what is seen changes. */
static bool meet(const SightWall *one, const SightWall *other, SightPoint *out) {
    if (!one || !other || one == other) {
        return false;
    }
    float x = one->b.x - one->a.x, y = one->b.y - one->a.y, x2 = other->b.x - other->a.x, y2 = other->b.y - other->a.y,
          cross = x * y2 - y * x2;
    if (fabsf(cross) < 1e-6f) {
        return false;
    }
    float t = ((other->a.x - one->a.x) * y2 - (other->a.y - one->a.y) * x2) / cross;
    *out = (SightPoint){one->a.x + x * t, one->a.y + y * t};
    return t > 0 && t < 1;
}

/** @brief The place where a look ends: a bit further, if what stops it lets something in. */
static SightPoint reached(const SightFrom *from, float angle, float far, float edge, const SightWall *wall) {
    far += wall && !wall->back ? from->into : 0;
    far = far < edge ? far : edge;
    return (SightPoint){from->x + cosf(angle) * far, from->y + sinf(angle) * far};
}

/** @brief What is seen from a place. */
int sight_from(const SightFrom *from, const SightWall *walls, int count, SightPoint *out, int most) {
    static Look looks[SIGHT_CORNERS];
    static SightWall near[SIGHT_WALLS];
    bool around = from->spread <= 0 || from->spread >= 2 * HALF_TURN;
    float wide = around ? 2 * HALF_TURN : from->spread, start = around ? -HALF_TURN : from->angle - wide / 2;
    float edge =
        from->reach / cosf(HALF_TURN / ROUND); // so that what is straight between two looks does not cut the circle
    int n = 0, walls_near = 0;
    for (int i = 0; i <= ROUND; i++) {
        looks[n++] = (Look){wide * (float)i / ROUND, edge, NULL};
    }
    for (int i = 0; i < count && walls_near < SIGHT_WALLS; i++) {
        SightWall w = {{walls[i].a.x - from->x, walls[i].a.y - from->y},
            {walls[i].b.x - from->x, walls[i].b.y - from->y}, walls[i].back};
        bool in_front = w.back && (w.b.x - w.a.x) * w.a.y > (w.b.y - w.a.y) * w.a.x;
        if (in_front || nearest(w.a, w.b) >= from->reach * from->reach) {
            continue;
        }
        near[walls_near++] = w;
        SightPoint ends[4] = {w.a, w.b};
        int end_count = 2 + leaves(w, edge, ends + 2);
        for (int k = 0; k < end_count; k++) {
            float angle =
                turned(atan2f(ends[k].y, ends[k].x) - start - HALF_TURN) + HALF_TURN; // from 0 to a whole turn
            for (int side = -1; side <= 1; side++) {
                float at = angle + HAIR * (float)side;
                if (at >= 0 && at <= wide) {
                    looks[n++] = (Look){at, edge, NULL};
                }
            }
        }
    }
    qsort(looks, (size_t)n, sizeof *looks, by_angle);
    for (int i = 0; i < walls_near; i++) {
        SightPoint a = near[i].a, b = near[i].b;
        float first = turned(atan2f(a.y, a.x) - start - HALF_TURN) + HALF_TURN,
              across = fabsf(turned(atan2f(b.y, b.x) - atan2f(a.y, a.x)));
        // which way it goes is not asked of the angles: from right on the wall they are half a turn apart, and the last digit would say it
        across = a.x * b.y > a.y * b.x ? across : -across;
        float low = across < 0 ? first + across : first, high = across < 0 ? first : first + across;
        shorten(looks, n, &near[i], start, low, high);
        if (low < 0) { // it goes over where the turn starts
            shorten(looks, n, &near[i], start, low + 2 * HALF_TURN, high + 2 * HALF_TURN);
        } else if (high > 2 * HALF_TURN) {
            shorten(looks, n, &near[i], start, low - 2 * HALF_TURN, high - 2 * HALF_TURN);
        }
    }
    int made = 0;
    for (int i = 0; i < n && made < most; i++) {
        float angle = start + looks[i].angle;
        SightPoint crossing;
        if (i > 0 && made + 1 < most && meet(looks[i - 1].wall, looks[i].wall, &crossing) &&
            fabsf(turned(atan2f(crossing.y, crossing.x) - angle)) < looks[i].angle - looks[i - 1].angle) {
            out[made++] =
                reached(from, atan2f(crossing.y, crossing.x), hypotf(crossing.x, crossing.y), edge, looks[i].wall);
        }
        out[made++] = reached(from, angle, looks[i].far, edge, looks[i].wall);
    }
    return made;
}

/** @brief Is a tile solid? */
static bool solid(const TileMap *map, int column, int row) {
    return tiles_kind(map, column, row) == TILE_SOLID;
}

/** @brief The walls in one direction: across, those between a row and the next one; if not, those between columns. */
static int walls_of(
    const TileMap *map, bool across, int line_from, int line_to, int from, int to, SightWall *out, int most) {
    int n = 0;
    for (int line = line_from; line <= line_to; line++) {
        int began = 0,
            kind = 0; // where the one that is being followed began, and which side of it is solid: -1, 1, or 0 for none
        for (int i = from; i <= to + 1; i++) {
            bool one = i <= to && (across ? solid(map, i, line - 1) : solid(map, line - 1, i)),
                 other = i <= to && (across ? solid(map, i, line) : solid(map, line, i));
            int now = one == other ? 0 : one ? -1 : 1;
            if (now == kind) {
                continue;
            }
            if (kind && n < most) {
                float a = (float)began * map->size, b = (float)i * map->size, c = (float)line * map->size;
                // always with what is solid on the same side: from right on the wall, only what is out of it is seen
                bool turned = across ? kind < 0 : kind > 0;
                float from_ = turned ? b : a, to_ = turned ? a : b;
                out[n++] = across ? (SightWall){{from_, c}, {to_, c}, false} : (SightWall){{c, from_}, {c, to_}, false};
            }
            began = i;
            kind = now;
        }
    }
    return n;
}

/** @brief The walls of a map. */
int sight_walls(const TileMap *map, float left, float top, float right, float bottom, SightWall *out, int most) {
    if (!map->cells || map->size <= 0) {
        return 0;
    }
    int c0 = tiles_index(map, left), c1 = tiles_index(map, right), r0 = tiles_index(map, top),
        r1 = tiles_index(map, bottom);
    c0 = c0 < 0 ? 0 : c0;
    r0 = r0 < 0 ? 0 : r0;
    c1 = c1 >= map->width ? map->width - 1 : c1;
    r1 = r1 >= map->height ? map->height - 1 : r1;
    int n = walls_of(map, true, r0, r1 + 1, c0, c1, out, most);
    return n + walls_of(map, false, c0, c1 + 1, r0, r1, out + n, most - n);
}
