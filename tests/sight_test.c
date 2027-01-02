/**
 * @file sight_test.c
 * @brief Tests of what is seen from a place, against another way of knowing it: whether something is in the middle, one point at a time.
 */
#include "rules/sight.h"
#include "check.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>

/** The most walls of a test. */
#define MOST 200

/** @brief A number between two. */
static float chance(float low, float high) {
    return low + (high - low) * (float)rand() / (float)RAND_MAX;
}

/** @brief On which side of the way from a to b is a point: more than 0 is on one, and less, on the other. */
static float side_of(SightPoint a, SightPoint b, SightPoint p) {
    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
}

/** @brief Do these two lines cross? */
static bool cross(SightPoint a, SightPoint b, SightPoint c, SightPoint d) {
    return side_of(a, b, c) * side_of(a, b, d) < 0 && side_of(c, d, a) * side_of(c, d, b) < 0;
}

/** @brief How far a point is from a line that has two ends. */
static float far_from(SightPoint a, SightPoint b, SightPoint p) {
    float x = b.x - a.x, y = b.y - a.y, length = x * x + y * y,
          t = length > 0 ? ((p.x - a.x) * x + (p.y - a.y) * y) / length : 0;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return hypotf(p.x - a.x - x * t, p.y - a.y - y * t);
}

/** @brief Is a point in what is seen? And how far from its edge? */
static bool inside(const SightFrom *from, const SightPoint *seen, int count, SightPoint p, float *edge) {
    SightPoint eye = {from->x, from->y};
    bool in = false;
    *edge = 1e9f;
    for (int i = 0; i + 1 < count; i++) {
        float a = side_of(eye, seen[i], p), b = side_of(seen[i], seen[i + 1], p), c = side_of(seen[i + 1], eye, p);
        in = in || (a >= 0 && b >= 0 && c >= 0);
        *edge = fminf(*edge, far_from(seen[i], seen[i + 1], p));
    }
    return in;
}

/** @brief With nothing in the way. */
static void test_open(void) {
    static SightPoint seen[SIGHT_CORNERS];
    SightFrom from = {.x = 100, .y = 50, .reach = 200};
    int n = sight_from(&from, NULL, 0, seen, SIGHT_CORNERS);
    float least = 1e9f, most = 0;
    for (int i = 0; i + 1 < n; i++) {
        least = fminf(least, far_from(seen[i], seen[i + 1], (SightPoint){100, 50}));
        most = fmaxf(most, hypotf(seen[i].x - 100, seen[i].y - 50));
    }
    check(least >= 199.9f && most < 202, "with nothing in the way, all the circle is seen");
    check(hypotf(seen[0].x - seen[n - 1].x, seen[0].y - seen[n - 1].y) < .01f, "and it closes where it starts");
    from.spread = 1;
    from.angle = 3; // it goes over the place where angles start again
    n = sight_from(&from, NULL, 0, seen, SIGHT_CORNERS);
    float edge;
    check(inside(&from, seen, n, (SightPoint){100 - 150, 50}, &edge) &&
              !inside(&from, seen, n, (SightPoint){100 + 150, 50}, &edge),
        "with a torch, only what is in front");
}

/** @brief Hundreds of rooms made by chance. */
static void test_chance(void) {
    static SightPoint seen[SIGHT_CORNERS];
    static SightWall walls[MOST];
    int wrong = 0, looked = 0, hidden = 0;
    srand(5);
    for (int room = 0; room < 300; room++) {
        int count = rand() % 30;
        for (int i = 0; i < count; i++) {
            SightPoint a = {chance(-300, 300), chance(-300, 300)};
            bool straight = rand() % 2; // half of them as in a map
            float x = chance(-150, 150), y = chance(-150, 150);
            walls[i] = (SightWall){a, {a.x + (straight && rand() % 2 ? 0 : x), a.y + (straight ? 0 : y)}, false};
        }
        SightFrom from = {.x = chance(-100, 100), .y = chance(-100, 100), .reach = chance(50, 400)};
        int n = sight_from(&from, walls, count, seen, SIGHT_CORNERS);
        for (int k = 0; k < 100; k++) {
            float angle = chance(0, 6.2832f), far = chance(0, from.reach * .98f), edge;
            SightPoint p = {from.x + far * cosf(angle), from.y + far * sinf(angle)}, eye = {from.x, from.y};
            bool free_ = true, near = false;
            for (int i = 0; i < count; i++) {
                free_ = free_ && !cross(eye, p, walls[i].a, walls[i].b);
                near = near || far_from(walls[i].a, walls[i].b, p) < .5f || far_from(eye, p, walls[i].a) < .5f ||
                       far_from(eye, p, walls[i].b) < .5f;
            }
            bool in = inside(&from, seen, n, p, &edge);
            if (!near) { // right on an edge, each way can say what it wants
                looked++;
                hidden += !free_;
                wrong += in != free_ && edge > .5f;
            }
        }
    }
    printf("     %d places, %d of them hidden, %d wrong\n", looked, hidden, wrong);
    check(looked > 20000 && hidden > 2000 && !wrong, "what is seen is what has nothing in the middle");
}

/** @brief Boxes that only stop from behind, and walls that let something in. */
static void test_walls(void) {
    static SightPoint seen[SIGHT_CORNERS];
    const SightPoint corners[4] = {{50, -20}, {90, -20}, {90, 20}, {50, 20}};
    SightWall box[4];
    float edge;
    for (int i = 0; i < 4; i++) {
        box[i] = (SightWall){corners[i], corners[(i + 1) % 4], true};
    }
    SightFrom from = {.reach = 300, .into = 10};
    int n = sight_from(&from, box, 4, seen, SIGHT_CORNERS);
    check(inside(&from, seen, n, (SightPoint){85, 0}, &edge) && !inside(&from, seen, n, (SightPoint){95, 0}, &edge),
        "all of a box is seen, and nothing behind it");
    SightWall wall = {{50, -200}, {50, 200}, false};
    n = sight_from(&from, &wall, 1, seen, SIGHT_CORNERS);
    check(inside(&from, seen, n, (SightPoint){58, 0}, &edge) && !inside(&from, seen, n, (SightPoint){62, 0}, &edge),
        "of a wall, only its face");
}

/** @brief The walls of a map. */
static void test_map(void) {
    static SightWall walls[MOST];
    TileMap map = {0};
    map.kinds['#'] = TILE_SOLID;
    tiles_read(&map, "#####\n#   #\n#   #\n#####", 10);
    int n = sight_walls(&map, 0, 0, 50, 40, walls, MOST);
    check(n == 8, "a room has four walls inside and four outside, each one of a single piece");
    n = sight_walls(&map, 12, 12, 18, 18, walls, MOST);
    check(n == 2, "and only those that are near are looked at");
    check(sight_walls(&map, 0, 0, 50, 40, walls, 3) == 3, "no more than what fits");
    tiles_read(&map, "   \n # \n   ", 100);
    n = sight_walls(&map, 0, 0, 300, 300, walls, MOST);
    static const SightPoint FACES[] = {{150, 100}, {200, 150}, {150, 200}, {100, 150}};
    static SightPoint seen[SIGHT_CORNERS];
    bool half = true;
    for (int i = 0; i < 4; i++) { // right on each one of the faces of a wall
        SightFrom from = {.x = FACES[i].x, .y = FACES[i].y, .reach = 80};
        int count = sight_from(&from, walls, n, seen, SIGHT_CORNERS);
        float all = 0, across = 0, down = 0;
        for (int k = 0; k + 1 < count; k++) { // how much is seen, and to which side most of it is
            float ax = seen[k].x - from.x, ay = seen[k].y - from.y, bx = seen[k + 1].x - from.x,
                  by = seen[k + 1].y - from.y, one = fabsf(ax * by - ay * bx) / 2;
            all += one;
            across += one * (ax + bx);
            down += one * (ay + by);
        }
        float away = i == 0 ? -down : i == 1 ? across : i == 2 ? down : -across;
        half = half && fabsf(all / (3.14159f * 80 * 80) - .5f) < .02f && away > 0;
    }
    check(half, "from right on a wall, what is out of it is seen and what is in it is not, on its four sides");
    tiles_free(&map);
    check(!sight_walls(&map, 0, 0, 50, 40, walls, MOST), "without a map there is none");
}

/** @brief How long it takes with a lot of walls. */
static void test_time(void) {
    static SightPoint seen[SIGHT_CORNERS];
    static SightWall walls[SIGHT_WALLS];
    for (int i = 0; i < SIGHT_WALLS; i++) {
        SightPoint a = {chance(-500, 500), chance(-500, 500)};
        walls[i] = (SightWall){a, {a.x + chance(-60, 60), a.y + chance(-60, 60)}, false};
    }
    SightFrom from = {.reach = 500};
    clock_t before = clock();
    int n = 0;
    for (int i = 0; i < 200; i++) {
        n += sight_from(&from, walls, SIGHT_WALLS, seen, SIGHT_CORNERS);
    }
    double ms = (double)(clock() - before) * 1000 / CLOCKS_PER_SEC / 200;
    printf("     %.2f ms with %d walls, %d corners\n", ms, SIGHT_WALLS, n / 200);
    check(ms < 5, "with hundreds of walls it takes nothing");
}

/** @brief All the tests of what is seen. */
int main(void) {
    test_open();
    test_chance();
    test_walls();
    test_map();
    test_time();
    return bad != 0;
}
