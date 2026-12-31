/**
 * @file main.c
 * @brief A bay in 3D, with the module space: a boat that is rowed, six buoys to light, and a sun that goes down meanwhile. Nearly all of it is made
 * here, with the shapes of the module; the gulls come from a file. What is written over it is that of any other game.
 */
#include "audio/audio.h"
#include "base/settings.h"
#include "base/text.h"
#include "base/window.h"
#include "draw/prompts.h"
#include "draw/ui.h"
#include "run/door.h"
#include "run/engine.h"
#include "space/space.h"

/** Side of the piece of world that there is, in metres. */
#define WIDE 120.f
/** How far from the middle one can row. */
#define EDGE 44.f
/** The fastest that the boat goes, in metres a second. */
#define FASTEST 7.5f
/** The boat floats if the ground is at least this much under the water. */
#define DRAUGHT -.35f
/** How near a buoy has to be to light it. */
#define NEAR 3.2f
/** How long the sun takes to go down, in seconds. */
#define SUNSET 70.f
/** How many buoys there are. */
#define BUOYS 6
/** How many trees are tried: only those that fall on grass stay. */
#define TREES 420
/** How many gulls there are. */
#define GULLS 5

/** @brief The sounds, in the order of SOUNDS. */
enum { S_BELL, S_OAR, S_SAFE };

/** Their files. */
static const SoundFile SOUNDS[] = {{"bell"}, {"oar", .takes = 3, .vary = .12f}, {"safe"}};

/** @brief A hill that comes out of the water. */
typedef struct {
    float x; ///< its middle
    float z; ///< its middle
    float wide; ///< how far it gets
    float high; ///< of its top
} Hill;

/** All the ground that there is. */
static const Hill HILLS[] = {{0, -13, 10, 3.6f}, {9, -19, 9, 4}, {-11, -18, 8, 3.2f}, {-31, 6, 10, 4.5f},
    {-37, 15, 8, 3.5f}, {30, 13, 9, 4}, {36, 5, 8, 5}, {3, 33, 7, 2.6f}, {-24, -37, 9, 7}, {27, -36, 10, 8},
    {-52, -20, 14, 12}, {54, -22, 14, 13}, {0, -58, 22, 15}};
/** Where the buoys are. */
static const Vec2 PLACES[BUOYS] = {{-13, 3}, {15, 0}, {-20, 27}, {20, 31}, {-33, -14}, {27, -17}};
/** Where the lighthouse is. */
static const Vec2 TOWER = {0, -13};

/** @brief All the shapes. */
static struct {
    Mesh land; ///< the hills
    Mesh water; ///< the sea
    Mesh trunk; ///< of a tree
    Mesh leaves; ///< one of its three pieces
    Mesh hull; ///< the boat, outside
    Mesh deck; ///< and inside
    Mesh plank; ///< a box of one metre: seats, oars, walls and doors
    Mesh roof; ///< of a house
    Mesh body; ///< of whoever rows
    Mesh head; ///< the same
    Mesh hat; ///< the same
    Mesh float_; ///< a buoy, without its lamp
    Mesh lamp; ///< the round part of any lamp
    Mesh tower; ///< the lighthouse
    Mesh stripe; ///< one of its red bands
    Mesh cap; ///< its roof
    Mesh beam; ///< its light
    Mesh gull; ///< a gull
} shape; ///< the only ones

static SpacePlace trees[TREES]; ///< where each one is
static int tree_count; ///< how many
static Vec3 boat; ///< where it is
static Vec2 speed; ///< of the boat
static float heading; ///< where it points, in radians
static float rowed; ///< how far the oars have gone round
static bool lit[BUOYS]; ///< which ones give light
static int lit_count; ///< how many
static float hour; ///< seconds since the sun started to go down
static float took; ///< how many, when the last one was lit
static Vec3 eye; ///< where one looks from, which goes behind the boat

// ---------- the world

/** @brief How high the ground is. */
static float ground_at(float x, float z) {
    float high = -2.6f;
    for (size_t i = 0; i < SDL_arraysize(HILLS); i++) {
        const Hill *h = &HILLS[i];
        float dx = (x - h->x) / h->wide, dz = (z - h->z) / h->wide;
        high += (h->high + 2.6f) * SDL_expf(-(dx * dx + dz * dz) * 1.3f);
    }
    return high + SDL_sinf(x * .9f + SDL_sinf(z * .7f) * 2) * .22f + SDL_sinf(z * 1.3f + x * .4f) * .18f;
}

/** @brief Of what colour it is: sand, grass and rock. */
static Color ground_color(float x, float z) {
    float high = ground_at(x, z),
          slope = SDL_fabsf(ground_at(x + .5f, z) - high) + SDL_fabsf(ground_at(x, z + .5f) - high);
    float grain = SDL_sinf(x * 12.9f + z * 78.2f) * .5f + .5f;
    if (high < .55f + grain * .2f) {
        return color_mix(color_hex(0xEBCF9A), color_hex(0xDDBB82), grain);
    }
    if (slope > .95f || high > 9) {
        return color_mix(color_hex(0x9C9088), color_hex(0x857A78), grain);
    }
    return color_mix(color_hex(0x7FB356), color_hex(0x659C4C), grain);
}

/** @brief A number from 0 to 1 that seems to be by chance, and is always the same for each i. */
static float chance(int i) {
    float n = SDL_sinf((float)i * 127.1f + 11.7f) * 43758.5f;
    return n - SDL_floorf(n);
}

/** @brief Trees where there is grass. */
static void plant(void) {
    tree_count = 0;
    for (int i = 0; i < TREES; i++) {
        float x = (chance(i * 4) - .5f) * WIDE, z = (chance(i * 4 + 1) - .5f) * WIDE, high = ground_at(x, z),
              size = .75f + chance(i * 4 + 2) * .7f;
        bool near_tower = (x - TOWER.x) * (x - TOWER.x) + (z - TOWER.y) * (z - TOWER.y) < 14;
        if (high > 1 && high < 8 && !near_tower) {
            trees[tree_count++] =
                (SpacePlace){.at = {x, high - .1f, z}, .turn = chance(i * 4 + 3) * 6, .size = {size, size, size}};
        }
    }
}

/** @brief From the beginning. */
static void restart(void) {
    boat = (Vec3){2, 0, 10};
    speed = (Vec2){0, 0};
    heading = 0;
    SDL_zeroa(lit);
    lit_count = 0;
    hour = took = 0;
    eye = (Vec3){boat.x, 9.5f, boat.z + 19};
}

/** @brief The light of the lighthouse, towards -z. It gets lost little by little, and for that each corner says how much of it is seen. */
static Mesh make_beam(void) {
    enum { SIDES = 20 };

    const float LONG = 46, THIN = .35f, THICK = 3.2f;
    SpaceCorner all[SIDES * 6];
    for (int i = 0; i < SIDES * 6; i++) {
        static const int SIDE[6] = {0, 0, 1, 0, 1, 1}, FAR[6] = {0, 1, 1, 0, 1, 0};
        bool far = FAR[i % 6];
        float turn = (float)(i / 6 + SIDE[i % 6]) * 2 * PI / SIDES, radius = far ? THICK : THIN;
        all[i] = (SpaceCorner){.at = {SDL_cosf(turn) * radius, SDL_sinf(turn) * radius, far ? -LONG : 0},
            .out = {SDL_cosf(turn), SDL_sinf(turn), 0},
            .color = color_fade(COLOR_WHITE, far ? 0 : 1)};
    }
    return mesh_from(all, SDL_arraysize(all));
}

/** @brief All the shapes are made, only once. */
static void start(void) {
    static const Vec2 HULL[] = {{0, -1.9f}, {.55f, -1.1f}, {.78f, 0}, {.72f, 1}, {.5f, 1.5f}, {-.5f, 1.5f}, {-.72f, 1},
        {-.78f, 0}, {-.55f, -1.1f}};
    static const Vec2 BUOY[] = {{0, -.5f}, {.62f, -.35f}, {.75f, .1f}, {.6f, .35f}, {.24f, .45f}, {.14f, 1.35f},
        {.24f, 1.4f}, {.24f, 1.46f}, {0, 1.46f}};
    static const Vec2 WALL[] = {{1.3f, -1}, {1.2f, .3f}, {.8f, 4.9f}, {1.1f, 5.1f}, {1.1f, 5.3f}, {0, 5.3f}};
    static const Vec2 ROOF[] = {{-1.25f, 0}, {1.25f, 0}, {0, -1.05f}};
    Vec2 inside[SDL_arraysize(HULL)];
    for (size_t i = 0; i < SDL_arraysize(HULL); i++) {
        inside[i] = (Vec2){HULL[i].x * .8f, HULL[i].y * .86f};
    }
    shape.land = mesh_hills(WIDE, WIDE, 130, ground_at, ground_color);
    shape.water = mesh_ground(420, 420);
    shape.trunk = mesh_cylinder(.13f, .8f, 6);
    shape.leaves = mesh_cone(.85f, 1.15f, 7);
    shape.hull = mesh_raised(HULL, SDL_arraysize(HULL), .62f);
    shape.deck = mesh_raised(inside, SDL_arraysize(inside), .02f);
    shape.plank = mesh_box(1, 1, 1);
    shape.roof = mesh_raised(ROOF, SDL_arraysize(ROOF), 2.7f);
    shape.body = mesh_cylinder(.3f, .75f, 10);
    shape.head = mesh_ball(.24f, 14);
    shape.hat =
        mesh_turned((const Vec2[]){{0, 0}, {.36f, 0}, {.36f, .05f}, {.22f, .07f}, {.17f, .28f}, {0, .3f}}, 6, 14);
    shape.float_ = mesh_turned(BUOY, SDL_arraysize(BUOY), 14);
    shape.lamp = mesh_ball(.2f, 14);
    shape.tower = mesh_turned(WALL, SDL_arraysize(WALL), 20);
    shape.stripe = mesh_turned((const Vec2[]){{1.17f, 0}, {1.08f, 1}}, 2, 20);
    shape.cap = mesh_cone(.95f, .9f, 14);
    shape.beam = make_beam();
    shape.gull = mesh_load("models/gull.obj");
    plant();
    restart();
    door_number("boat.x", &boat.x);
    door_number("boat.z", &boat.z);
    door_number("hour", &hour);
    door_whole("lit", &lit_count);
}

// ---------- the game

/** @brief The boat turns to where it is asked to go, and the land stops it. */
static void row_boat(float dt) {
    Vec2 way = took > 0 ? (Vec2){0, 0} : input_move();
    float much = SDL_sqrtf(way.x * way.x + way.y * way.y);
    if (much > .1f) {
        float turn = SDL_atan2f(-way.x, -way.y) - heading;
        turn -= 2 * PI * SDL_floorf((turn + PI) / (2 * PI));
        heading += turn * SDL_min(dt * 3.2f, 1);
        speed.x -= SDL_sinf(heading) * much * 9 * dt;
        speed.y -= SDL_cosf(heading) * much * 9 * dt;
        float before = rowed;
        rowed += dt * 1.15f * much;
        if ((int)(rowed + .6f) != (int)(before + .6f)) {
            sound_play(S_OAR, .5f, 1);
        }
    }
    float slower = SDL_expf(-dt * 1.2f);
    speed = (Vec2){speed.x * slower, speed.y * slower};
    float x = SDL_clamp(boat.x + speed.x * dt, -EDGE, EDGE), z = SDL_clamp(boat.z + speed.y * dt, -EDGE, EDGE);
    // each way on its own, so that along a beach it goes on
    if (ground_at(x, boat.z) < DRAUGHT) {
        boat.x = x;
    } else {
        speed.x *= -.3f;
    }
    if (ground_at(boat.x, z) < DRAUGHT) {
        boat.z = z;
    } else {
        speed.y *= -.3f;
    }
}

/** @brief Is there any buoy to light? */
static void light_buoys(void) {
    for (int i = 0; i < BUOYS; i++) {
        float x = PLACES[i].x - boat.x, z = PLACES[i].y - boat.z;
        if (!lit[i] && x * x + z * z < NEAR * NEAR) {
            lit[i] = true;
            lit_count++;
            sound_play(S_BELL, .7f, 1 + .06f * (float)lit_count);
            if (lit_count == BUOYS) {
                took = SDL_max(hour, .1f);
                sound_play(S_SAFE, .8f, 1);
            }
        }
    }
}

// ---------- what is seen

/** @brief What the light is like at an hour, from 0, when the sun goes down, to 1, at night. */
static SpaceLight light_of(float late) {
    float dusk = SDL_clamp(late * 2, 0.f, 1.f), night = SDL_clamp(late * 2 - 1, 0.f, 1.f);
    SpaceLight l = {.shadows = 26, .fog_from = 45, .fog_to = 135};
    l.sun = (Vec3){-1, -.62f + .36f * dusk - .5f * night, -.55f}; // at night it is the moon, which is higher
    l.sun_color = color_mix(color_mix(color_hex(0xFFE9BF), color_hex(0xFF9A56), dusk), color_hex(0x4A5E96), night);
    l.sky = color_mix(color_mix(color_hex(0x9DB6DE), color_hex(0x8C7FB0), dusk), color_hex(0x35427A), night);
    l.ground = color_mix(color_hex(0x8A7C74), color_hex(0x2A2C4C), late);
    l.fog = color_mix(color_mix(color_hex(0xFFE3B8), color_hex(0xF79A72), dusk), color_hex(0x232B57), night);
    return l;
}

/** @brief The sky, behind everything: from the colour of the fog, where it touches the sea, upwards. */
static void draw_sky(const SpaceView *view, SpaceLight light, float late) {
    Vec2 horizon = {0, 0};
    space_seen(view, view_area.w, view_area.h, (Vec3){view->from.x, view->from.y, view->from.z - 1000}, &horizon);
    Color over = color_mix(color_hex(0x5E9BD6), color_hex(0x0B1030), late);
    const int bands = 48;
    for (int i = 0; i < bands; i++) {
        float y = horizon.y * (float)i / (float)bands;
        draw_sharp_rect(view_area.x, view_area.y + y, view_area.w, horizon.y / (float)bands + 1,
            color_mix(over, light.fog, (float)(i + 1) / (float)bands));
    }
    draw_sharp_rect(view_area.x, view_area.y + horizon.y, view_area.w, view_area.h - horizon.y, light.fog);
}

/** @brief A box of one colour. */
static void box(Vec3 at, float turn, Vec3 size, Color color, float glow) {
    space_draw(
        shape.plank, (SpacePlace){.at = at, .turn = turn, .size = size}, (SpaceLook){.color = color, .glow = glow});
}

/** @brief A place that goes with the boat: to its right, up, and to its back. */
static Vec3 aboard(float right, float up, float back) {
    float s = SDL_sinf(heading), c = SDL_cosf(heading);
    return (Vec3){boat.x + right * c + back * s, boat.y + up, boat.z - right * s + back * c};
}

/** @brief The boat, and whoever rows. */
static void draw_boat(void) {
    float round = rowed * 2 * PI, sway = SDL_sinf(input.time * 1.4f) * .04f, pull = SDL_sinf(round) * .22f;
    Color wood = color_hex(0xB5683C);
    boat.y = -.2f + SDL_sinf(input.time * 1.7f) * .05f;
    SpacePlace at = {.at = boat, .turn = heading, .roll = sway};
    space_draw(shape.hull, at, (SpaceLook){.color = color_hex(0xF4EFE6)});
    at.at.y += .61f;
    space_draw(shape.deck, at, (SpaceLook){.color = wood});
    box(aboard(0, .64f, .55f), heading, (Vec3){1.1f, .1f, .34f}, color_hex(0x7D4526), 0);
    space_draw(shape.body, (SpacePlace){.at = aboard(0, .7f, .5f - pull * .5f), .turn = heading, .tilt = pull},
        (SpaceLook){.color = color_hex(0xF2B632)});
    space_draw(
        shape.head, (SpacePlace){.at = aboard(0, 1.42f, .5f - pull * 1.1f)}, (SpaceLook){.color = color_hex(0xF1B48C)});
    space_draw(shape.hat, (SpacePlace){.at = aboard(0, 1.76f, .5f - pull * 1.2f), .turn = heading, .tilt = pull * .4f},
        (SpaceLook){.color = color_hex(0x2F5D9E)});
    for (int side = -1; side <= 1; side += 2) {
        float reach = SDL_cosf(round) * .5f, dip = SDL_sinf(round) * .22f - .1f;
        space_draw(shape.plank,
            (SpacePlace){.at = aboard((float)side * 1.25f, .75f + dip, .1f),
                .turn = heading + (float)side * reach,
                .roll = (float)side * dip,
                .size = {2.1f, .07f, .09f}},
            (SpaceLook){.color = wood});
    }
    box(aboard(0, .62f, -1.35f), heading, (Vec3){.07f, .8f, .07f}, color_hex(0x4A3A34), 0);
    space_draw(shape.lamp, (SpacePlace){.at = aboard(0, 1.35f, -1.35f)},
        (SpaceLook){.color = color_hex(0xFFE6A8), .glow = 1, .no_shadow = true});
}

/** @brief A house, with its door to where it is turned. */
static void draw_house(float x, float z, float turn, Color walls, float late) {
    float y = ground_at(x, z) - .35f, s = SDL_sinf(turn), c = SDL_cosf(turn);
    box((Vec3){x, y, z}, turn, (Vec3){2.1f, 1.7f, 2.3f}, walls, 0);
    space_draw(shape.roof, (SpacePlace){.at = {x - s * 1.35f, y + 1.7f, z - c * 1.35f}, .turn = turn, .tilt = PI / 2},
        (SpaceLook){.color = color_hex(0xC4553B)});
    Color glass = color_mix(color_hex(0x5B7A99), color_hex(0xFFD27A), late * 2);
    for (int side = -1; side <= 1; side += 2) {
        float across = (float)side * .58f;
        box((Vec3){x + across * c + s * 1.16f, y + .85f, z - across * s + c * 1.16f}, turn, (Vec3){.42f, .45f, .04f},
            glass, SDL_min(late * 2, 1));
    }
    box((Vec3){x + s * 1.16f, y + .3f, z + c * 1.16f}, turn, (Vec3){.42f, .95f, .05f}, color_hex(0x6B3E2A), 0);
}

/** @brief What stands on the ground. */
static void draw_land(float late) {
    space_draw(shape.land, (SpacePlace){0}, (SpaceLook){0});
    for (int i = 0; i < tree_count; i++) {
        SpacePlace at = trees[i];
        float size = at.size.x;
        space_draw(shape.trunk, at, (SpaceLook){.color = color_hex(0x7A5138)});
        for (int k = 0; k < 3; k++) {
            float less = size * (1 - (float)k * .24f);
            at.at.y = trees[i].at.y + size * (.5f + (float)k * .62f);
            at.size = (Vec3){less, less, less};
            space_draw(shape.leaves, at,
                (SpaceLook){
                    .color = color_mix(color_hex(0x2F6B4A), color_hex(0x4C8C4E), chance(i) * .6f + (float)k * .2f)});
        }
    }
    draw_house(5.6f, -10.2f, .5f, color_hex(0xF6EBDD), late);
    draw_house(-6.8f, -11.2f, -.5f, color_hex(0xBFD8E6), late);
    draw_house(-27.5f, 9.5f, 1.2f, color_hex(0xF3D9B1), late);
    draw_house(28.5f, 17, -.2f, color_hex(0xF6EBDD), late);
    float base = ground_at(TOWER.x, TOWER.y) - .2f;
    SpacePlace at = {.at = {TOWER.x, base, TOWER.y}};
    space_draw(shape.tower, at, (SpaceLook){.color = color_hex(0xFBF7F0), .shine = .2f});
    for (int i = 0; i < 2; i++) {
        float less = 1 - (float)i * .16f;
        at = (SpacePlace){.at = {TOWER.x, base + 1 + (float)i * 2, TOWER.y}, .size = {less, 1, less}};
        space_draw(shape.stripe, at, (SpaceLook){.color = color_hex(0xD2453C), .shine = .2f});
    }
    Vec3 top = {TOWER.x, base + 5.3f, TOWER.y};
    space_draw(shape.lamp, (SpacePlace){.at = top, .size = {3, 2.6f, 3}},
        (SpaceLook){
            .color = took > 0 ? color_hex(0xFFF0B8) : color_hex(0x9FB4C8), .glow = took > 0 ? 1 : 0, .shine = .8f});
    space_draw(shape.cap, (SpacePlace){.at = {top.x, top.y + .9f, top.z}}, (SpaceLook){.color = color_hex(0xD2453C)});
    if (took > 0) {
        float turn = settings.calm ? 2.4f : input.time * .5f;
        for (int i = 0; i < 2; i++) {
            space_draw(shape.beam,
                (SpacePlace){.at = {top.x, top.y + .55f, top.z}, .turn = turn + (float)i * PI, .tilt = -.03f},
                (SpaceLook){.color = color_fade(color_hex(0xFFF0B8), .45f), .glow = 1});
        }
        space_lamp((Vec3){top.x, top.y + 1, top.z + 2}, color_hex(0xFFE9B0), 26);
    }
}

/** @brief The buoys, which rock with the water. */
static void draw_buoys(void) {
    for (int i = 0; i < BUOYS; i++) {
        float t = input.time * 1.3f + (float)i * 2, tilt = SDL_sinf(t) * .1f, roll = SDL_cosf(t * .8f) * .1f;
        Vec3 at = {PLACES[i].x, SDL_sinf(t * 1.2f) * .06f, PLACES[i].y};
        space_draw(shape.float_, (SpacePlace){.at = at, .tilt = tilt, .roll = roll},
            (SpaceLook){.color = color_hex(0xE2513F), .shine = .5f});
        Vec3 lamp = {at.x - roll * 1.45f, at.y + 1.45f, at.z + tilt * 1.45f};
        space_draw(shape.lamp, (SpacePlace){.at = lamp, .size = {1.2f, 1.2f, 1.2f}},
            (SpaceLook){.color = lit[i] ? color_hex(0xFFE39A) : color_hex(0x5A6476),
                .glow = lit[i],
                .shine = .7f,
                .no_shadow = true});
        if (lit[i]) {
            space_lamp((Vec3){lamp.x, lamp.y + .5f, lamp.z}, color_hex(0xFFC45E), 13);
        }
    }
}

/** @brief Gulls that go round the lighthouse. */
static void draw_gulls(void) {
    for (int i = 0; i < GULLS; i++) {
        float turn = input.time * (.22f + .03f * (float)i) + (float)i * 1.7f, far = 9 + (float)i * 2.2f;
        space_draw(shape.gull,
            (SpacePlace){
                .at = {TOWER.x + SDL_cosf(turn) * far, 10 + SDL_sinf(turn * 2 + (float)i) * 1.2f + (float)i * .5f,
                    TOWER.y + 5 + SDL_sinf(turn) * far},
                .turn = -turn + PI,
                .roll = .35f},
            (SpaceLook){0});
    }
}

/** @brief A mark over each buoy that is still dark, or on the edge of the screen if it is out of it. */
static void draw_marks(const SpaceView *view) {
    for (int i = 0; i < BUOYS; i++) {
        Vec2 at;
        if (lit[i] || !space_seen(view, view_area.w, view_area.h, (Vec3){PLACES[i].x, 2.7f, PLACES[i].y}, &at)) {
            continue;
        }
        float x = SDL_clamp(view_area.x + at.x, safe_area.x + 40, safe_area.x + safe_area.w - 40),
              y = SDL_clamp(view_area.y + at.y, safe_area.y + 110, safe_area.y + safe_area.h - 120);
        draw_round_polygon((Vec2[]){{x - 9, y - 9}, {x + 9, y - 9}, {x, y + 4}}, 3, 8, color_hex(0x1C2347));
        draw_round_polygon((Vec2[]){{x - 9, y - 9}, {x + 9, y - 9}, {x, y + 4}}, 3, 3, color_hex(0xFFD27A));
    }
}

/** @brief What is written. */
static void draw_words(void) {
    float left = safe_area.x + 40, right = safe_area.x + safe_area.w - 40, top = safe_area.y + 48;
    Color ink = COLOR_WHITE, back = color_fade(color_hex(0x141A3A), .55f);
    char count[64];
    SDL_snprintf(count, sizeof count, "%s  %d/%d", text_get("lit"), lit_count, BUOYS);
    float wide = text_width(FONT_BOLD, 26, 0, count);
    draw_rect(right - wide - 22, top - 25, wide + 44, 50, 25, back);
    text_draw(FONT_BOLD, 26, 0, right, top, ALIGN_RIGHT, ink, count);
    wide = text_width(FONT_BOLD, 30, 0, text_get("title"));
    draw_rect(left - 22, top - 27, wide + 44, 54, 27, back);
    text_draw(FONT_BOLD, 30, 0, left, top, ALIGN_LEFT, ink, text_get("title"));
    float middle = safe_area.x + safe_area.w / 2, low = safe_area.y + safe_area.h - 60;
    if (took > 0) {
        char seconds[64];
        SDL_snprintf(seconds, sizeof seconds, "%.0f %s", took, text_get("time"));
        draw_rect(middle - 260, low - 150, 520, 184, 28, color_fade(color_hex(0x141A3A), .8f));
        text_draw(FONT_BOLD, 38, 0, middle, low - 106, ALIGN_CENTER, ink, text_get("all"));
        text_draw(FONT_REGULAR, 26, 0, middle, low - 58, ALIGN_CENTER, color_hex(0xFFD27A), seconds);
        prompt_text(FONT_REGULAR, 24, middle, low - 8, ALIGN_CENTER, ink, text_get("again"));
    } else if (hour < 9) {
        static float how_wide; // of the picture before: it is known once it is drawn
        wide = how_wide;
        draw_rect(middle - wide / 2 - 26, low - 28, wide + 52, 56, 28, back);
        how_wide = prompt_text(FONT_REGULAR, 24, middle, low, ALIGN_CENTER, ink, text_get("how"));
    }
}

/** @brief Every picture. */
static void frame(void) {
    float dt = SDL_min(input.dt, 1 / 30.f);
    hour += dt;
    row_boat(dt);
    light_buoys();
    if (took > 0 && input.ok) {
        restart();
    }
    float near_ = 1 - SDL_expf(-dt * 2.5f), late = SDL_clamp(hour / SUNSET, 0.f, 1.f);
    if (took > 0) { // the last one is lit: to see what it was for
        near_ = 1 - SDL_expf(-dt * .9f);
        eye.x += (TOWER.x + 1 - eye.x) * near_;
        eye.z += (TOWER.y + 38 - eye.z) * near_;
    } else {
        eye.x += (boat.x - eye.x) * near_;
        eye.z += (boat.z + 19 - eye.z) * near_;
    }
    SpaceView view = {.from = eye, .to = {eye.x, 2.9f, eye.z - 22}, .wide = .74f, .far_ = 190};
    SpaceLight light = light_of(late);
    draw_sky(&view, light, late);
    space_begin(&view, &light, view_area.w, view_area.h);
    space_lamp(aboard(0, 1.9f, -1.5f), color_mix(color_hex(0x302410), color_hex(0xFFB95A), late * 1.5f), 11);
    draw_buoys();
    draw_land(late);
    draw_boat();
    draw_gulls();
    space_draw(shape.water, (SpacePlace){.at = {eye.x, 0, eye.z}},
        (SpaceLook){
            .color = color_fade(color_mix(color_hex(0x3E9DB5), color_hex(0x2A4F86), late), .82f), .shine = .75f});
    image_draw(space_end(), view_area);
    draw_marks(&view);
    draw_words();
    game_quit = game_quit || input.back;
}

/** What the engine has to know about this game. */
static const Game BAY = {.name = "Before dark",
    .id = "dev.cindie.bay",
    .version = "0.1.0",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .audio = {.sounds = SOUNDS, .sound_count = SDL_arraysize(SOUNDS)},
    .start = start,
    .frame = frame};

/** @brief It opens the bay. */
int main(int argc, char **argv) {
    return engine_run(&BAY, argc, argv);
}
