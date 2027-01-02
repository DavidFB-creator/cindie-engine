/**
 * @file tiles_test.c
 * @brief Tests of the maps, and of how bodies move in them.
 */
#include "rules/tiles.h"
#include "check.h"
#include "rules/paths.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** @brief Are they almost the same? */
static bool near(float a, float b) {
    return fabsf(a - b) < .02f;
}

/** @brief A map with a floor, a wall and a ledge. */
static TileMap room(void) {
    TileMap map = {0};
    map.kinds['#'] = TILE_SOLID;
    map.kinds['='] = TILE_LEDGE;
    tiles_read(&map,
        "#        #\n"
        "#        #\n"
        "#  ==    #\n"
        "#        #\n"
        "#    o  ##\n"
        "##########\n",
        10);
    return map;
}

/** @brief A head that only finds a corner goes round it. */
static void test_slips(void) {
    TileMap map = {0};
    map.kinds['#'] = TILE_SOLID;
    tiles_read(&map,
        "          \n"
        "   ####   \n"
        "          \n"
        "          \n"
        "##########\n",
        10);
    TileBody body = {.x = 24, .y = 24, .w = 8, .h = 12, .speed_y = -300};
    TileBody stuck = body, far = {.x = 27, .y = 24, .w = 8, .h = 12, .speed_y = -300, .slips = 3}, shut = far;
    tiles_move(&map, &stuck, .03f);
    check(stuck.on_ceiling && near(stuck.y, 20), "without it, a corner stops the head");
    body.slips = 3;
    tiles_move(&map, &body, .03f);
    check(
        !body.on_ceiling && near(body.x, 22) && near(body.y, 15), "with it, it is gone round, and it goes on going up");
    tiles_move(&map, &far, .03f);
    check(far.on_ceiling && near(far.x, 27), "but not if it is too far");
    tiles_set(&map, 2, 1, '#');
    shut.x = 24;
    tiles_move(&map, &shut, .03f);
    check(shut.on_ceiling && near(shut.x, 24), "nor into something else");
    tiles_free(&map);
}

/** @brief Reading, looking and changing. */
static void test_map(void) {
    TileMap map = {0};
    check(tiles_read(&map, "ab\r\n\r\nc\n\n\n", 16) && map.width == 2 && map.height == 3,
        "the empty rows in the middle count, and those at the end do not");
    check(tiles_at(&map, 1, 0) == 'b' && tiles_at(&map, 0, 2) == 'c' && tiles_at(&map, 1, 2) == ' ',
        "short rows are filled with air");
    check(tiles_at(&map, -1, 0) == ' ' && tiles_at(&map, 0, 99) == ' ', "outside there is air");
    tiles_set(&map, 5, 5, 'x');
    tiles_set(&map, 1, 2, 'x');
    int column = -1, row = 0;
    check(tiles_next(&map, 'x', &column, &row) && column == 1 && row == 2 && !tiles_next(&map, 'x', &column, &row),
        "a tile is changed, and found once");
    check(tiles_index(&map, -1) == -1 && tiles_index(&map, 16) == 1,
        "a place on the left of the map is not in its first column");
    check(!tiles_read(&map, "\n\n", 16) && !map.cells && !tiles_read(&map, "a", 0), "nothing is not a map");
    char *wide = malloc(MAX_TILES + 2);
    memset(wide, '#', MAX_TILES + 1);
    wide[MAX_TILES + 1] = 0;
    check(!tiles_read(&map, wide, 16), "and one that is too big is not read");
    free(wide);
    TileBody body = {.w = 5, .h = 5, .speed_y = 100};
    tiles_move(&map, &body, 1);
    check(body.y == 0 && !body.on_floor, "without a map, nobody moves and nothing breaks");
    tiles_free(&map);
}

/** @brief Falling, walking and jumping. */
static void test_move(void) {
    TileMap map = room();
    TileBody body = {.x = 62, .y = 5, .w = 6, .h = 8, .speed_y = 1e5f};
    tiles_move(&map, &body, 1);
    check(near(body.y, 42) && body.on_floor && body.speed_y == 0,
        "however fast it falls, it does not go through the floor");
    bool stays = true;
    for (int i = 0; i < 200; i++) { // a computer that draws a thousand pictures a second
        body.speed_y += 2000 * .001f;
        tiles_move(&map, &body, .001f);
        stays = stays && body.on_floor && near(body.y, 42);
    }
    check(stays, "standing still, it is always on the floor");
    body.speed_x = 1e5f;
    tiles_move(&map, &body, 1);
    check(near(body.x, 74) && body.on_wall == 1 && body.speed_x == 0 && body.on_floor, "nor through a wall");
    body.speed_x = -1e5f;
    tiles_move(&map, &body, 1);
    check(near(body.x, 10) && body.on_wall == -1, "and the same to the left");
    body.speed_x = 100;
    tiles_move(&map, &body, .1f);
    check(near(body.x, 20) && !body.on_wall && body.on_floor, "along the floor nothing gets in its way");
    TileBody jumper = {.x = 32, .y = 32, .w = 6, .h = 8, .speed_y = -150};
    tiles_move(&map, &jumper, .1f);
    check(near(jumper.y, 17) && !jumper.on_ceiling, "a ledge is crossed from below");
    jumper.y = 8;
    jumper.speed_y = 200;
    tiles_move(&map, &jumper, .1f);
    check(near(jumper.y, 12) && jumper.on_floor, "and holds whoever falls on it");
    jumper.drops = true;
    jumper.speed_y = 50;
    tiles_move(&map, &jumper, .1f);
    check(near(jumper.y, 17) && !jumper.on_floor, "unless they want to go down");
    jumper.drops = false;
    jumper.speed_y = 20;
    tiles_move(&map, &jumper, .1f);
    check(near(jumper.y, 19) && !jumper.on_floor, "and halfway through it does not throw them up");
    TileBody head = {.x = 12, .y = 5, .w = 6, .h = 8, .speed_y = -1e5f};
    tiles_set(&map, 1, 0, '#');
    head.y = 25;
    tiles_move(&map, &head, 1);
    check(near(head.y, 10) && head.on_ceiling && !head.on_floor, "a ceiling stops whoever jumps");
    int column = 0, row = 0;
    TileBody hand = {.x = 45, .y = 42, .w = 6, .h = 6};
    check(tiles_touch(&map, &hand, 'o', &column, &row) && column == 5 && row == 4, "what is touched is found");
    hand.x = 44;
    check(!tiles_touch(&map, &hand, 'o', NULL, NULL), "being next to it is not to touch it");
    TileBody lost = {.x = 5000, .y = 5000, .w = 5, .h = 5, .speed_x = 1e9f, .speed_y = 1e9f};
    tiles_move(&map, &lost, 1);
    check(!lost.on_floor, "whoever is far from the map falls for ever, and at once");
    TileBody back = {.x = 44, .y = 900, .w = 6, .h = 8, .speed_y = -1e5f};
    tiles_move(&map, &back, 1);
    check(near(back.y, 60) && back.on_ceiling, "and whoever comes back from outside does not go through either");
    tiles_free(&map);
}

/** @brief Does the same happen from both sides? */
static bool both_see(const TileMap *map, float x0, float y0, float x1, float y1, bool sees) {
    return tiles_sees(map, x0, y0, x1, y1) == sees && tiles_sees(map, x1, y1, x0, y0) == sees;
}

/** @brief Lines through the corner of a wall, and very long ones. */
static void test_corners(void) {
    static const char *const ONE[] = {
        ".#\n..", "#.\n..", "..\n.#", "..\n#."}; // the same wall, in each of its four turns
    int wrong = 0;
    for (int i = 0; i < 4; i++) {
        TileMap map = {.kinds['#'] = TILE_SOLID};
        tiles_read(&map, ONE[i], 16);
        bool main_way = i == 1 || i == 2; // the wall is on this diagonal, and not beside it
        wrong += !both_see(&map, 8, 8, 24, 24, !main_way);
        wrong += !both_see(&map, 24, 8, 8, 24, main_way);
        tiles_free(&map);
    }
    check(!wrong, "through the corner of a wall one sees, in all its turns and from both sides");
    TileMap two = {.kinds['#'] = TILE_SOLID};
    tiles_read(&two, ".#\n#.", 16);
    check(both_see(&two, 8, 8, 24, 24, false) && both_see(&two, 2, 2, 30, 30, false),
        "but not between two walls that touch by their corners");
    tiles_read(&two, ".#\n..", 16);
    check(both_see(&two, -160000, 8, 24, 8, false) && both_see(&two, -160000, 8, 160000, 8, false) &&
              both_see(&two, 24, -1e7f, 24, 1e7f, false) && both_see(&two, -160000, 24, 160000, 24, true) &&
              both_see(&two, -50, -50, -10, 90, true) && both_see(&two, 300, 8, 900, 8, true),
        "a wall is there however far one looks from, and out of the map there is none");
    unsigned seed = 7;
    for (int i = 0; i < 40000; i++) { // by chance, from anywhere: both always say the same
        float at[4];
        for (int k = 0; k < 4; k++) {
            seed = seed * 1103515245u + 12345u;
            at[k] = (float)((int)(seed >> 16 & 1023) - 300) * .25f;
        }
        wrong += tiles_sees(&two, at[0], at[1], at[2], at[3]) != tiles_sees(&two, at[2], at[3], at[0], at[1]);
    }
    check(!wrong, "and if one sees the other, the other sees the first one");
    TileBody body = {.x = 17, .y = 1, .w = 4, .h = 4};
    int column = -1, row = -1, only_column = -1, only_row = -1;
    check(tiles_touch(&two, &body, '#', &column, &row) && tiles_touch(&two, &body, '#', &only_column, NULL) &&
              tiles_touch(&two, &body, '#', NULL, &only_row) && tiles_touch(&two, &body, '#', NULL, NULL) &&
              column == 1 && row == 0 && only_column == 1 && only_row == 0,
        "of a tile that is touched, its column and its row can be asked for apart");
    TileMap copy = {.kinds['#'] = TILE_SOLID}, none = {0};
    check(tiles_copy(&copy, &two) && !tiles_copy(&copy, &none) && copy.width == 2 &&
              tiles_kind(&copy, 1, 0) == TILE_SOLID,
        "a map is copied, and one that is empty takes nothing away");
    TileBody big = {.x = -5e6f, .y = -5e6f, .w = 1e7f, .h = 1e7f}, near_ = {.x = -5, .y = -5, .w = 10, .h = 10};
    check(!tiles_touch(&none, &near_, '#', &column, &row) && !tiles_touch(&none, &big, '#', NULL, NULL) &&
              tiles_touch(&two, &big, '#', &column, &row) && column == 1 && row == 0,
        "nobody gets stuck looking for a tile in a map that is empty, nor if they are enormous");
    tiles_read(&copy, "   \xC2\xA3 \n#####", 16); // a pound, whose second half is a # with one bit more
    bool odd = tiles_kind(&copy, 3, 0) == TILE_OPEN && tiles_kind(&copy, 4, 0) == TILE_OPEN;
    check(odd, "a letter that is not of the usual ones is not taken for one that is");
    tiles_read(&copy, "#    #\n######", 16);
    static const int A_SECOND[] = {30, 60, 144, 500};
    bool leans = true;
    for (int k = 0; k < 4; k++) {
        TileBody one = {.x = 84 - 12, .y = 4, .w = 8, .h = 12};
        for (int i = 0; i < A_SECOND[k]; i++) {
            one.speed_x += 900 / (float)A_SECOND[k];
            tiles_move(&copy, &one, 1 / (float)A_SECOND[k]);
            leans = leans && (i < A_SECOND[k] / 4 || one.on_wall == 1);
        }
    }
    check(leans, "who leans on a wall is on it in every picture, however many there are");
    tiles_free(&copy);
    tiles_free(&two);
}

/** @brief The way to a place, and what is seen from it. */
static void test_paths(void) {
    TileMap map = {.kinds['#'] = TILE_SOLID};
    tiles_read(&map,
        "      #  \n"
        " #### #  \n"
        " #  # #  \n"
        " #  #    \n"
        "    #####\n",
        10);
    PathMap paths = {0};
    check(paths_measure(&paths, &map, 2, 2) && paths_steps(&paths, 2, 2) == 0 && paths_steps(&paths, 3, 3) == 2,
        "it is known how far each tile is");
    int column = 7, row = 0, steps = 0;
    while (paths_next(&paths, &column, &row) && steps < 100) {
        steps++;
        if (tiles_kind(&map, column, row) == TILE_SOLID) {
            steps = 1000;
        }
    }
    check(
        column == 2 && row == 2 && steps > 10 && steps < 25, "and whoever follows the way gets there, round the walls");
    column = row = 0;
    tiles_set(&map, 0, 1, '#');
    tiles_set(&map, 0, 2, '#');
    tiles_set(&map, 5, 0, '#');
    paths_measure(&paths, &map, 7, 0);
    check(paths_steps(&paths, 0, 0) == -1 && !paths_next(&paths, &column, &row), "if there is no way, it is said");
    check(!paths_measure(&paths, &map, 6, 0) && !paths_measure(&paths, &map, -1, 0) && paths_steps(&paths, 7, 0) == -1,
        "nobody goes inside of a wall, nor out of the map");
    column = 1;
    row = 0;
    TileMap corner = {.kinds['#'] = TILE_SOLID};
    tiles_read(&corner, "  #\n#  ", 10);
    paths_measure(&paths, &corner, 2, 1);
    check(paths_next(&paths, &column, &row) && column == 1 && row == 1, "corners are not cut");
    TileMap view = room();
    check(
        tiles_sees(&view, 15, 15, 85, 35) && !tiles_sees(&view, 15, 45, 95, 45) && !tiles_sees(&view, 15, 15, 15, 200),
        "a wall hides what is behind");
    check(tiles_sees(&view, 85, 35, 15, 15) && tiles_sees(&view, 15, 15, 15, 15) && !tiles_sees(&view, 95, 45, 15, 45),
        "and from the other side, the same");
    test_corners();
    paths_free(&paths);
    tiles_free(&map);
    tiles_free(&corner);
    tiles_free(&view);
}

/** @brief Many bodies by chance: none of them ends inside of a wall. */
static void test_many(void) {
    TileMap map = room();
    unsigned seed = 1;
    bool out = true;
    for (int i = 0; i < 20000; i++) {
        TileBody body = {.x = 21, .y = 31, .w = 7, .h = 9};
        for (int k = 0; k < 8; k++) {
            seed = seed * 1664525u + 1013904223u;
            body.speed_x = (float)((int)(seed >> 8) % 4001 - 2000);
            seed = seed * 1664525u + 1013904223u;
            body.speed_y = (float)((int)(seed >> 8) % 4001 - 2000);
            tiles_move(&map, &body, .016f);
            out = out && !tiles_touch(&map, &body, '#', NULL, NULL);
        }
    }
    check(out, "in 160,000 moves by chance, nobody ends inside of a wall");
    tiles_free(&map);
}

/** @brief All the tests of the maps. */
int main(void) {
    test_map();
    test_slips();
    test_move();
    test_paths();
    test_many();
    return bad != 0;
}
