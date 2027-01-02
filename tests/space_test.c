/**
 * @file space_test.c
 * @brief A game that is only a test of the scenes in 3D: three of them in the same picture, which is then looked at. It is opened with
 * --shot space.rgba --size 1280x720.
 */
#include "check.h"
#include "platform/asset.h"
#include "run/engine.h"
#include "space/space.h"

/** Half of the window, in design units. */
#define HALF_W 640.f
/** The same, downwards. */
#define HALF_H 360.f

/** From above, which is where it is easiest to say what has to be seen in each place. */
static const SpaceView ABOVE = {.from = {0, 20, 0}, .to = {0, 0, 0}, .wide = .8f};
/** Standing on the ground. */
static const SpaceView AHEAD = {.from = {0, 2, 10}, .to = {0, 2, 0}, .wide = .8f};
/** Without sun or sky. */
static const SpaceLight NOTHING = {
    .sun_color = {0, 0, 0, 255}, .sky = {0, 0, 0, 255}, .ground = {0, 0, 0, 255}, .fog = {200, 0, 0, 255}};

static Mesh box, ground, letter, gull, broken, mended, lid, slashes, closed, ring; ///< the shapes
static Image kept; ///< a scene that is drawn only once, in the first picture, which nobody sees

/** @brief The shapes, and two files: one that asks for what does not exist, and one that is written in other ways. */
static void start(void) {
    static const Vec2 L[] = {{-1.5f, -1.5f}, {-.5f, -1.5f}, {-.5f, .5f}, {1.5f, .5f}, {1.5f, 1.5f}, {-1.5f, 1.5f}};
    box = mesh_box(1, 1, 1);
    ground = mesh_ground(1, 1);
    letter = mesh_raised(L, SDL_arraysize(L), .5f);
    gull = mesh_load("models/gull.obj");
    const char *bad_file = "v 0 0\nv nan inf 1e99\nf 1 2 3\nf 0 -9 99999999999999\nf 1/2/3/4/5\nf\nvn\nusemtl "
                           "nobody\nmtllib none.mtl\nf 1 1 1\nv\n",
               *good_file = "  v 0 0 0\r\nv 1 0 0 1 0 0\r\nv 1 1 0\r\nv 0 1 0\r\nvt 0 0\r\nf -4/1 -3/1 -2/1 -1/1\r\n";
    SDL_CreateDirectory("space_files");
    SDL_SaveFile("space_files/broken.obj", bad_file, SDL_strlen(bad_file));
    SDL_SaveFile("space_files/mended.obj", good_file, SDL_strlen(good_file));
    asset_live("space_files");
    broken = mesh_load("broken.obj");
    mended = mesh_load("mended.obj");

    enum { SIDES = 128 };

    char *round = SDL_calloc(SIDES, 80), *end = round;
    for (int i = 0; i < SIDES; i++) {
        float a = 2 * PI * (float)i / SIDES;
        end += SDL_snprintf(end, 40, "v %f 0 %f\n", (double)SDL_cosf(a), (double)SDL_sinf(a));
    }
    *end++ = 'f';
    for (int i = 0; i < SIDES; i++) {
        end += SDL_snprintf(end, 8, " %d", i + 1);
    }
    SDL_SaveFile("space_files/lid.obj", round, SDL_strlen(round));
    SDL_free(round);
    lid = mesh_load("lid.obj");
    const char *odd =
        "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nvt 0 0\nvn 0 0 0\nf 1/1/ 2/1/ 3/1/ 4/1/\nf 1//1 2//1 3//1\nf 1 2 3 99\n";
    SDL_SaveFile("space_files/slashes.obj", odd, SDL_strlen(odd));
    slashes = mesh_load("slashes.obj");
    static const Vec2 SQUARE[] = {{0, 0}, {4, 0}, {4, 4}, {0, 4}, {0, 0}},
                      O[] = {{0, 0}, {6, 0}, {6, 6}, {0, 6}, {0, 0}, {2, 2}, {2, 4}, {4, 4}, {4, 2}, {2, 2}};
    closed = mesh_raised(SQUARE, SDL_arraysize(SQUARE), 1);
    ring = mesh_raised(O, SDL_arraysize(O), 1);
}

/** @brief A box of a colour. */
static void put(Vec3 at, Vec3 size, Color color) {
    space_draw(box, (SpacePlace){.at = at, .size = size}, (SpaceLook){.color = color});
}

/** @brief A scene on a layer that is kept, with a shape that is not there any more when it is drawn. */
static void keep(void) {
    Mesh once = mesh_ground(1, 1);
    layer_begin(40, 40);
    space_begin(&ABOVE, &(SpaceLight){.fog = COLOR_WHITE}, 40, 40);
    space_draw(once, (SpacePlace){.size = {60, 1, 60}}, (SpaceLook){.color = color_hex(0x00FF00), .glow = 1});
    image_draw(space_end(), (Rect){0, 0, 40, 40});
    kept = layer_keep(layer_end());
    mesh_free(&once);
}

/** @brief The three scenes: what covers what, only a lamp, and fog. */
static void frame(void) {
    draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h, color_hex(0x0000FF));
    if (!kept.texture) {
        keep();
    }
    space_begin(&ABOVE, &(SpaceLight){.sun = {-1, -1, 0}, .shadows = 14}, HALF_W, 2 * HALF_H);
    put((Vec3){0, 0, 4}, (Vec3){2, .5f, 2}, (Color){0, 200, 0, 128});
    put((Vec3){4, 2, -4}, (Vec3){1, 1, 1}, color_hex(0xFFFF00));
    put((Vec3){4, 0, -4}, (Vec3){2, 1, 2}, color_hex(0x4040FF));
    put((Vec3){-4, 0, -4}, (Vec3){2, 2, 2}, color_hex(0xFF2020));
    space_draw(letter, (SpacePlace){.at = {4, 0, 4}}, (SpaceLook){.color = color_hex(0xC020C0)});
    space_draw(ground, (SpacePlace){.size = {14, 1, 14}}, (SpaceLook){0});
    image_draw(space_end(), (Rect){0, 0, HALF_W, 2 * HALF_H});
    space_begin(&ABOVE, &NOTHING, HALF_W, HALF_H);
    space_lamp((Vec3){0, 1, 0}, COLOR_WHITE, 5);
    space_draw(ground, (SpacePlace){.size = {60, 1, 60}}, (SpaceLook){0});
    image_draw(space_end(), (Rect){HALF_W, 0, HALF_W, HALF_H});
    SpaceLight fog = NOTHING;
    fog.fog_from = 5;
    fog.fog_to = 30;
    space_begin(&AHEAD, &fog, HALF_W, HALF_H);
    put((Vec3){0, 0, -40}, (Vec3){10, 10, 10}, COLOR_WHITE);
    image_draw(space_end(), (Rect){HALF_W, HALF_H, HALF_W, HALF_H});
    image_draw(kept, (Rect){4, 4, 40, 40});
}

/** What the engine has to know about this test. */
static const Game TEST = {.name = "Space test",
    .id = "dev.cindie.space_test",
    .version = "1",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .start = start,
    .frame = frame};

static const Uint8 *seen; ///< the picture

/** @brief The colour where a place of a scene is seen, whose corner is at x, y. */
static Color at(const SpaceView *view, float x, float y, float height, Vec3 place) {
    Vec2 p = {0, 0};
    space_seen(view, HALF_W, height, place, &p);
    const Uint8 *c = seen + ((size_t)(y + p.y) * 1280 + (size_t)(x + p.x)) * 4;
    return (Color){c[0], c[1], c[2], c[3]};
}

/** @brief The same, in the first scene. */
static Color first(float x, float y, float z) {
    return at(&ABOVE, 0, 0, 2 * HALF_H, (Vec3){x, y, z});
}

/** @brief Is each thing where it has to be, and as it has to be? */
static void look(void) {
    size_t size = 0;
    Uint8 *file = SDL_LoadFile("space.rgba", &size);
    check(size == 8 + 1280 * 720 * 4, "the picture is there");
    if (size != 8 + 1280 * 720 * 4) {
        return;
    }
    seen = file + 8;
    Color c = first(-4, 2, -4);
    check(c.r > 150 && c.g < 90 && c.b < 90, "a red box is red");
    c = first(4, 3, -4);
    check(c.r > 150 && c.g > 150 && c.b < 90, "what is over covers what is under, whichever was said first");
    c = first(0, 0, 7.8f);
    check(c.r < 5 && c.g < 5 && c.b == 255, "where there is nothing, what was behind is seen");
    Color shade = first(-6, 0, -4), sunny = first(-6, 0, 4);
    check(sunny.r > 200 && shade.r < sunny.r - 50, "a box gives shadow, and to the side that it has to");
    check(first(1.6f, 0, -2).r > 200 && first(6.5f, 0, -1).r > 200, "and a ground does not give any to itself");
    c = first(0, .5f, 4);
    check(c.g > c.r + 20 && c.r > 60, "what is behind a glass is seen");
    check(first(-1.6f, 0, 4).r > 200, "and it gives no shadow");
    c = first(3, .5f, 3);
    check(c.r > 120 && c.g < 90, "a letter is where it is");
    check(first(4.7f, 0, 3.3f).g > 100, "and its dent is a dent");
    Color near_ = at(&ABOVE, HALF_W, 0, HALF_H, (Vec3){0, 0, 0}), away = at(&ABOVE, HALF_W, 0, HALF_H, (Vec3){7, 0, 0});
    check(near_.r > 150 && away.r < 12 && away.b < 12, "a lamp gives light around, and only as far as it gets");
    c = at(&AHEAD, HALF_W, HALF_H, HALF_H, (Vec3){0, 5, -35});
    check(SDL_abs(c.r - 200) < 4 && c.g < 4 && c.b < 4, "what is far gets lost in the exact colour of the fog");
    const Uint8 *k = seen + (24 * 1280 + 24) * 4;
    check(k[1] > 200 && k[0] < 60 && k[2] < 60,
        "a scene that is kept is still there, though it was drawn in a picture that nobody saw");
    SDL_free(file);
}

/** @brief From a place to the screen and back. */
static void measure(void) {
    const SpaceView VIEWS[] = {ABOVE, AHEAD, {.from = {3, 5, 9}, .to = {-2, 1, -4}, .wide = 1.1f}};
    bool same = true, hits = true;
    for (size_t i = 0; i < SDL_arraysize(VIEWS); i++) {
        for (int k = 0; k < 25; k++) {
            Vec3 place = {(float)(k % 5) - 2, 0, (float)(k / 5) - 2}, back = {0};
            Vec2 p = {0, 0};
            float far = 0;
            bool there = space_seen(&VIEWS[i], 800, 500, place, &p);
            Vec3 towards = space_towards(&VIEWS[i], 800, 500, p);
            there = there && space_on_ground(VIEWS[i].from, towards, 0, &back);
            same = same && there && vec3_length(vec3_take(back, place)) < .01f;
            hits = hits && space_hits_ball(VIEWS[i].from, towards, place, .5f, &far) &&
                   SDL_fabsf(far + .5f - vec3_length(vec3_take(place, VIEWS[i].from))) < .01f;
        }
    }
    check(same, "what is seen in a place of the screen is what was there");
    check(hits, "and a ball is hit where it begins");
    Vec2 p;
    Vec3 none;
    check(!space_seen(&AHEAD, 800, 500, (Vec3){0, 2, 20}, &p), "what is behind is not seen");
    check(!space_on_ground((Vec3){0, 2, 0}, (Vec3){0, 1, 0}, 0, &none), "and who looks up does not see the ground");
}

/** @brief It is opened as a game, and then its picture is looked at. */
int main(int argc, char **argv) {
    SDL_RemovePath("space.rgba");
    check(!engine_run(&TEST, argc, argv), "it opens and closes well");
    check(box.count == 36 && SDL_fabsf(box.middle.y - .5f) < .001f && SDL_fabsf(box.reach - .866f) < .001f,
        "a shape knows where its middle is, and how far it gets");
    check(gull.count > 30, "a model is read");
    check(!broken.corners && !broken.count, "one that is broken gives nothing, and does not break the game");
    check(mended.count == 6, "and a face of four corners is two triangles, also if it counts backwards");
    check(lid.count == (128 - 2) * 3, "a face with a hundred sides is whole");
    check(slashes.count == (2 + 1) * 3,
        "a corner can leave out its last number, and a face with one that is not there is left out");
    check(closed.count == (4 * 2 + 2 * 2) * 3, "a shape can say its first corner again to close");
    check(ring.count == (10 * 2 + 8 * 2) * 3, "and have a hole, if it is cut up to it");
    measure();
    look();
    SDL_RemovePath("space_files/lid.obj");
    SDL_RemovePath("space_files/slashes.obj");
    SDL_RemovePath("space.rgba");
    SDL_RemovePath("space_files/broken.obj");
    SDL_RemovePath("space_files/mended.obj");
    SDL_RemovePath("space_files");
    return bad != 0;
}
