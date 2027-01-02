/**
 * @file shapes.c
 * @brief The shapes that a game asks for by their measures.
 */
#include "space/inside.h"

/** The most sides of what is round. */
#define MOST_SIDES 128
/** The most squares in each side of a ground. */
#define MOST_CELLS 400

/** @brief One more corner. */
void corners_add(Corners *to, SpaceCorner corner) {
    if (to->count == to->room) {
        int room = to->room ? to->room * 2 : 384;
        SpaceCorner *more = SDL_realloc(to->all, (size_t)room * sizeof *more);
        if (!more) {
            return;
        }
        to->all = more;
        to->room = room;
    }
    to->all[to->count++] = corner;
}

/** @brief A flat triangle. */
void corners_flat(Corners *to, SpaceCorner a, SpaceCorner b, SpaceCorner c) {
    Vec3 out = vec3_cross(vec3_take(b.at, a.at), vec3_take(c.at, a.at));
    if (vec3_length(out) <= 0) {
        return; // nothing of it is seen
    }
    a.out = b.out = c.out = vec3_unit(out);
    corners_add(to, a);
    corners_add(to, b);
    corners_add(to, c);
}

/** @brief The shape that they make. */
Mesh corners_done(Corners *of) {
    Mesh made = mesh_from(of->all, of->count);
    SDL_free(of->all);
    *of = (Corners){0};
    return made;
}

/** @brief A white corner. */
static SpaceCorner corner(float x, float y, float z, float across, float down) {
    return (SpaceCorner){.at = {x, y, z}, .in_image = {across, down}, .color = COLOR_WHITE};
}

/** @brief A flat face with four corners, anticlockwise from its bottom left one: all of an image fits in it. */
static void face(Corners *to, Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
    SpaceCorner p[4] = {corner(a.x, a.y, a.z, 0, 1), corner(b.x, b.y, b.z, 1, 1), corner(c.x, c.y, c.z, 1, 0),
        corner(d.x, d.y, d.z, 0, 0)};
    corners_flat(to, p[0], p[1], p[2]);
    corners_flat(to, p[0], p[2], p[3]);
}

/** @brief A box. */
Mesh mesh_box(float wide, float high, float deep) {
    Corners c = {0};
    float x = wide / 2, z = deep / 2, y = high;
    face(&c, (Vec3){-x, 0, z}, (Vec3){x, 0, z}, (Vec3){x, y, z}, (Vec3){-x, y, z});
    face(&c, (Vec3){x, 0, z}, (Vec3){x, 0, -z}, (Vec3){x, y, -z}, (Vec3){x, y, z});
    face(&c, (Vec3){x, 0, -z}, (Vec3){-x, 0, -z}, (Vec3){-x, y, -z}, (Vec3){x, y, -z});
    face(&c, (Vec3){-x, 0, -z}, (Vec3){-x, 0, z}, (Vec3){-x, y, z}, (Vec3){-x, y, -z});
    face(&c, (Vec3){-x, y, z}, (Vec3){x, y, z}, (Vec3){x, y, -z}, (Vec3){-x, y, -z});
    face(&c, (Vec3){-x, 0, -z}, (Vec3){x, 0, -z}, (Vec3){x, 0, z}, (Vec3){-x, 0, z});
    return corners_done(&c);
}

/** @brief Something flat that looks up. */
Mesh mesh_ground(float wide, float deep) {
    Corners c = {0};
    float x = wide / 2, z = deep / 2;
    face(&c, (Vec3){-x, 0, z}, (Vec3){x, 0, z}, (Vec3){x, 0, -z}, (Vec3){-x, 0, -z});
    return corners_done(&c);
}

/** @brief A band of what is turned around: from a circle to the one over it, with which way each one looks. */
static void band(Corners *to, const Vec2 at[2], const Vec2 out[2], const float down[2], int sides) {
    for (int i = 0; i < sides; i++) {
        SpaceCorner p[2][2];
        for (int side = 0; side < 2; side++) {
            float part = (float)(i + side) / (float)sides, angle = part * 2 * PI, s = SDL_sinf(angle),
                  c = SDL_cosf(angle);
            for (int up = 0; up < 2; up++) {
                p[side][up] = corner(at[up].x * s, at[up].y, at[up].x * c, part, down[up]);
                p[side][up].out = (Vec3){out[up].x * s, out[up].y, out[up].x * c};
            }
        }
        if (at[0].x > 0) {
            corners_add(to, p[0][0]);
            corners_add(to, p[1][0]);
            corners_add(to, p[1][1]);
        }
        if (at[1].x > 0) {
            corners_add(to, p[0][0]);
            corners_add(to, p[1][1]);
            corners_add(to, p[0][1]);
        }
    }
}

/** @brief Which way a piece of the line looks once it is turned around: to its right, going up. */
static Vec2 outwards(Vec2 a, Vec2 b) {
    float x = b.y - a.y, y = a.x - b.x, length = SDL_sqrtf(x * x + y * y);
    return length > 0 ? (Vec2){x / length, y / length} : (Vec2){1, 0};
}

/** @brief A line turned around, whose corners are as sharp as they are, or rounded if `smooth`. */
static Mesh turned(const Vec2 *line, int count, int sides, bool smooth) {
    Corners c = {0};
    sides = SDL_clamp(sides, 3, MOST_SIDES);
    for (int i = 0; i + 1 < count; i++) {
        Vec2 here = outwards(line[i], line[i + 1]), out[2] = {here, here};
        for (int end = 0; end < 2;
            end++) { // a soft corner looks between the two pieces that it joins, and a sharp one is of each
            int other = i + (end ? 1 : -1);
            if (other >= 0 && other + 1 < count) {
                Vec2 next = outwards(line[other], line[other + 1]);
                float x = here.x + next.x, y = here.y + next.y, length = SDL_sqrtf(x * x + y * y);
                if (length > 0 && (smooth || here.x * next.x + here.y * next.y > .75f)) {
                    out[end] = (Vec2){x / length, y / length};
                }
            } else if (smooth) {
                out[end] = (Vec2){0, end ? 1 : -1};
            }
        }
        Vec2 at[2] = {{SDL_max(line[i].x, 0.f), line[i].y}, {SDL_max(line[i + 1].x, 0.f), line[i + 1].y}};
        float down[2] = {1 - (float)i / (float)(count - 1), 1 - (float)(i + 1) / (float)(count - 1)};
        band(&c, at, out, down, sides);
    }
    return corners_done(&c);
}

/** @brief A shape that is made by turning a line around. */
Mesh mesh_turned(const Vec2 *line, int count, int sides) {
    return turned(line, count, sides, false);
}

/** @brief A ball. */
Mesh mesh_ball(float radius, int detail) {
    Vec2 line[MOST_SIDES / 2 + 1];
    detail = SDL_clamp(detail, 4, MOST_SIDES);
    int half = detail / 2;
    for (int i = 0; i <= half; i++) {
        float angle = PI * (float)i / (float)half;
        line[i] = (Vec2){i == 0 || i == half ? 0 : radius * SDL_sinf(angle), radius - radius * SDL_cosf(angle)};
    }
    if (detail > 10) {
        return turned(line, half + 1, detail, true);
    }
    Corners c = {0}; // with so few, it is nicer that each face is seen
    for (int i = 0; i < half; i++) {
        for (int k = 0; k < detail; k++) {
            SpaceCorner p[2][2];
            for (int side = 0; side < 2; side++) {
                float part = (float)(k + side) / (float)detail, angle = part * 2 * PI;
                for (int up = 0; up < 2; up++) {
                    Vec2 at = line[i + up];
                    p[side][up] = corner(
                        at.x * SDL_sinf(angle), at.y, at.x * SDL_cosf(angle), part, 1 - (float)(i + up) / (float)half);
                }
            }
            corners_flat(&c, p[0][0], p[1][0], p[1][1]);
            corners_flat(&c, p[0][0], p[1][1], p[0][1]);
        }
    }
    return corners_done(&c);
}

/** @brief A column. */
Mesh mesh_cylinder(float radius, float high, int sides) {
    return mesh_turned((const Vec2[]){{0, 0}, {radius, 0}, {radius, high}, {0, high}}, 4, sides);
}

/** @brief A cone. */
Mesh mesh_cone(float radius, float high, int sides) {
    return mesh_turned((const Vec2[]){{0, 0}, {radius, 0}, {0, high}}, 3, sides);
}

/** @brief Which side of the line from a to b a point is on: more than 0 is to its left, seen with y upwards. */
static float side_of(Vec2 a, Vec2 b, Vec2 p) {
    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
}

/** @brief Can this corner be cut, without cutting anything else? */
static bool can_cut(const Vec2 *points, const int *left, int count, int i) {
    Vec2 a = points[left[(i + count - 1) % count]], b = points[left[i]], c = points[left[(i + 1) % count]];
    if (side_of(a, b, c) <= 0) {
        return false; // it is a dent
    }
    for (int k = 0; k < count; k++) {
        Vec2 p = points[left[k]];
        bool own = k == i || k == (i + 1) % count || k == (i + count - 1) % count;
        // a place that is said twice, such as where a ring is cut to have a hole, is not in the way of itself
        bool same = (p.x == a.x && p.y == a.y) || (p.x == b.x && p.y == b.y) || (p.x == c.x && p.y == c.y);
        if (!own && !same && side_of(a, b, p) >= 0 && side_of(b, c, p) >= 0 && side_of(c, a, p) >= 0) {
            return false;
        }
    }
    return true;
}

/** @brief A flat shape with some height: its lid is cut in triangles, one corner after another. */
Mesh mesh_raised(const Vec2 *points, int count, float high) {
    while (count > 3 && points[count - 1].x == points[0].x && points[count - 1].y == points[0].y) {
        count--; // the first one, said again to close it
    }
    Corners c = {0};
    int *left = count >= 3 ? SDL_malloc((size_t)count * sizeof *left) : NULL;
    if (!left) {
        return (Mesh){0};
    }
    float area = 0;
    Vec2 low = points[0], most = points[0];
    for (int i = 0; i < count; i++) {
        Vec2 p = points[i], next = points[(i + 1) % count];
        area += p.x * next.y - next.x * p.y;
        low = (Vec2){SDL_min(low.x, p.x), SDL_min(low.y, p.y)};
        most = (Vec2){SDL_max(most.x, p.x), SDL_max(most.y, p.y)};
    }
    for (int i = 0; i < count; i++) { // whichever way they were said, here they go in the same one
        left[i] = area > 0 ? i : count - 1 - i;
    }
    float wide = SDL_max(most.x - low.x, .0001f), deep = SDL_max(most.y - low.y, .0001f);
    for (int i = 0; i < count; i++) {
        Vec2 a = points[left[i]], b = points[left[(i + 1) % count]];
        face(&c, (Vec3){b.x, 0, b.y}, (Vec3){a.x, 0, a.y}, (Vec3){a.x, high, a.y}, (Vec3){b.x, high, b.y});
    }
    for (int i = 0, tried = 0; count >= 3 && tried < count;) {
        i %= count;
        if (!can_cut(points, left, count, i)) {
            i++;
            tried++;
            continue;
        }
        SpaceCorner p[3];
        for (int k = 0; k < 3; k++) {
            Vec2 at = points[left[(i + count - 1 + k) % count]];
            p[k] = corner(at.x, high, at.y, (at.x - low.x) / wide, (at.y - low.y) / deep);
        }
        corners_flat(&c, p[2], p[1], p[0]);
        for (int k = 0; k < 3; k++) {
            p[k].at.y = 0;
        }
        corners_flat(&c, p[0], p[1], p[2]);
        SDL_memmove(&left[i], &left[i + 1], (size_t)(count - i - 1) * sizeof *left);
        count--;
        tried = 0;
    }
    SDL_free(left);
    return corners_done(&c);
}

/** @brief A ground with hills. */
Mesh mesh_hills(float wide, float deep, int cells, float (*high)(float x, float z), Color (*color)(float x, float z)) {
    Corners c = {0};
    cells = SDL_clamp(cells, 1, MOST_CELLS);
    for (int j = 0; j < cells; j++) {
        for (int i = 0; i < cells; i++) {
            SpaceCorner p[4]; // near left, near right, far right, far left
            for (int k = 0; k < 4; k++) {
                float across = (float)(i + (k == 1 || k == 2)) / (float)cells,
                      down = (float)(j + (k < 2)) / (float)cells, x = (across - .5f) * wide, z = (down - .5f) * deep;
                p[k] = corner(x, high(x, z), z, across, down);
            }
            // each triangle has only one colour, that of its middle: with that and its light, it looks as if it were cut by hand
            for (int half = 0; half < 2; half++) {
                SpaceCorner t[3] = {p[0], p[half ? 2 : 1], p[half ? 3 : 2]};
                if (color) {
                    Color own = color((t[0].at.x + t[1].at.x + t[2].at.x) / 3, (t[0].at.z + t[1].at.z + t[2].at.z) / 3);
                    t[0].color = t[1].color = t[2].color = own;
                }
                corners_flat(&c, t[0], t[1], t[2]);
            }
        }
    }
    return corners_done(&c);
}
