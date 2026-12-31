/**
 * @file main.c
 * @brief Moving day: all the furniture is piled up on a van, and then somebody has to drive it to the new house. Nothing is written about how
 * it falls: it is the physics module that does it, and that is the game.
 */
#include "base/settings.h"
#include "base/text.h"
#include "base/layout.h"
#include "base/window.h"
#include "draw/camera.h"
#include "draw/motion.h"
#include "draw/prompts.h"
#include "draw/ui.h"
#include "draw/widgets.h"
#include "physics/physics.h"
#include "run/door.h"
#include "run/engine.h"

/** How high the road is where it is flat. */
#define ROAD 520.f
/** Where the hills start. */
#define HILLS 1500.f
/** Where the new house is. */
#define HOME 7300.f
/** How far one point of the road is from the next. */
#define STRETCH 40.f
/** How many there are. */
#define POINTS 220
/** Where the van waits. */
#define VAN_X 1010.f
/** Radius of a wheel. */
#define WHEEL 27.f
/** How fast the wheels can turn, in radians a second. */
#define FASTEST 14.f
/** The group of the van, for what has fallen to go through it. */
#define VAN_LAYER 1
/** Seconds until what has fallen is out of the way. */
#define OUT_S 1.2f
/** Pieces of furniture. */
#define PIECES 9

/** @brief The sounds, in the order of SOUNDS. */
enum { S_THUD, S_ENGINE, S_HORN };

/** Their files. */
static const SoundFile SOUNDS[] = {{"thud", .takes = 3, .vary = .2f}, {"engine"}, {"horn"}};

/** @brief The furniture, in the order of FURNITURE. */
enum { FRIDGE, SOFA, WARDROBE, PIANO, TABLE, PLANT, SCREEN, BOX, LITTLE_BOX };

/** @brief A piece of furniture. */
typedef struct {
    Vec2 size; ///< around all of it
    float weight; ///< see PhysicsSetup
    float grip; ///< the same
    float x; ///< where it waits
} Furniture;

/** All of it. */
static const Furniture FURNITURE[PIECES] = {[FRIDGE] = {{60, 122}, 1.6f, .5f, 785},
    [SOFA] = {{150, 66}, .7f, .9f, 466},
    [WARDROBE] = {{84, 132}, 1, .5f, 196},
    [PIANO] = {{118, 92}, 2.2f, .5f, 613},
    [TABLE] = {{120, 62}, .8f, .5f, 316},
    [PLANT] = {{44, 86}, .5f, .7f, 116},
    [SCREEN] = {{88, 58}, .6f, .6f, 316},
    [BOX] = {{58, 48}, .5f, .7f, 713},
    [LITTLE_BOX] = {{40, 36}, .5f, .7f, 713}};

static Physics *world; ///< where all of it happens
static PhysicsThing pieces[PIECES]; ///< the furniture
static PhysicsThing van; ///< the van
static PhysicsThing wheels[2]; ///< the one behind, and the one in front
static PhysicsJoin axles[2]; ///< what holds them
static PhysicsJoin brake; ///< the handbrake: while the van is loaded, nobody pushes it away
static PhysicsJoin hand; ///< what is being carried, or 0
static Vec2 road[POINTS]; ///< the points of the road
static Vec2 cursor = {420, 300}; ///< where the hand is, in the world
static Camera camera; ///< what is seen

/** @brief What can be going on. */
enum { LOADING, DRIVING, THERE };

static int stage; ///< which of them

static float since_stage; ///< seconds since it began
static int carried; ///< how many pieces are on the van
static float gas; ///< how much the pedal is pushed, from -1 to 1
static bool with_mouse = true; ///< the last thing that moved the hand
static float fallen[PIECES]; ///< seconds that each piece has been on the road
static bool bones; ///< for tests: what the physics see is drawn too

// ---------- the world

/** @brief How high the road is in a place: flat at both ends, and with more hills the farther it is. */
static float road_at(float x) {
    float in = SDL_clamp((x - HILLS) / 700, 0, 1), end = SDL_clamp((HOME - 350 - x) / 500, 0, 1), much = in * end,
          far = SDL_clamp((x - HILLS) / (HOME - HILLS), 0, 1);
    float hills = SDL_sinf((x - HILLS) * .0043f) * (45 + 50 * far) +
                  SDL_sinf((x - HILLS) * .0101f + 1) * (12 + 22 * far) + SDL_sinf(x * .031f) * 5 * far;
    return ROAD - much * (30 + 40 * far) + hills * much;
}

/** @brief Adds a piece of furniture. Some have dents, so they are made of several shapes. */
static PhysicsThing add_piece(int which, Vec2 at) {
    static const Vec2 SEAT[4] = {{-75, -4}, {75, -4}, {75, 33}, {-75, 33}},
                      TOP[4] = {{-60, -31}, {60, -31}, {60, -19}, {-60, -19}},
                      POT[4] = {{-20, 5}, {20, 5}, {14, 43}, {-14, 43}};
    const Furniture *f = &FURNITURE[which];
    PhysicsSetup s = {
        .at = at, .size = f->size, .weight = f->weight, .grip = f->grip, .bounce = .05f, .radius = 3, .tag = which};
    PhysicsSetup more = {.weight = f->weight, .grip = f->grip, .radius = 3};
    if (which == SOFA || which == TABLE || which == PLANT) {
        s.points = which == SOFA ? SEAT : which == TABLE ? TOP : POT;
        s.count = 4;
        s.radius = 0;
    }
    PhysicsThing thing = physics_add(world, &s);
    if (which == SOFA) { // its two arms
        more.at = (Vec2){-62, -15};
        more.size = (Vec2){26, 36};
        physics_add_piece(world, thing, &more);
        more.at = (Vec2){62, -10};
        more.size = (Vec2){26, 24};
        physics_add_piece(world, thing, &more);
    } else if (which == TABLE) { // and its legs
        for (int i = 0; i < 2; i++) {
            more.at = (Vec2){i ? 51.f : -51.f, 6};
            more.size = (Vec2){12, 50};
            physics_add_piece(world, thing, &more);
        }
    } else if (which == PLANT) { // its leaves are light, and soft
        physics_add_piece(world, thing, &(PhysicsSetup){.at = {0, -18}, .radius = 24, .weight = .1f, .grip = .9f});
    }
    return thing;
}

/** @brief The van: a floor, a cab, and a low board behind, so that not everything falls. */
static void add_van(void) {
    float y = ROAD - WHEEL - 26;
    van = physics_add(world,
        &(PhysicsSetup){.at = {VAN_X, y}, .size = {330, 22}, .weight = 5, .grip = .9f, .layer = VAN_LAYER, .tag = -1});
    physics_add_piece(world, van,
        &(PhysicsSetup){.at = {118, -56}, .size = {92, 92}, .radius = 8, .weight = .8f, .layer = VAN_LAYER});
    physics_add_piece(world, van,
        &(PhysicsSetup){
            .at = {-159, -40}, .size = {12, 64}, .radius = 3, .weight = .8f, .grip = .9f, .layer = VAN_LAYER});
    for (int i = 0; i < 2; i++) {
        Vec2 at = {VAN_X + (i ? 104.f : -96.f), ROAD - WHEEL};
        wheels[i] = physics_add(world,
            &(PhysicsSetup){.at = at, .radius = WHEEL, .grip = 1.6f, .weight = 1.5f, .layer = VAN_LAYER, .tag = -1});
        axles[i] = physics_join(world, &(PhysicsJoinSetup){.kind = JOIN_WHEEL,
                                           .one = van,
                                           .other = wheels[i],
                                           .at = at,
                                           .spring = 4.5f,
                                           .calm = .75f,
                                           .strength = 1.4f});
    }
}

/** @brief Everything as at the beginning. */
static void begin(void) {
    physics_free(world);
    world = physics_new((Vec2){0, 1200});
    for (int i = 0; i < POINTS; i++) {
        float x = -600 + STRETCH * (float)i;
        road[i] = (Vec2){x, road_at(x)};
    }
    physics_add_ground(world, road, POINTS, .8f);
    for (int i = 0; i < 2; i++) { // nobody goes farther than this
        physics_add(
            world, &(PhysicsSetup){.kind = PHYSICS_STILL, .at = {i ? HOME + 520.f : -60.f, 0}, .size = {40, 2000}});
    }
    add_van();
    for (int i = 0; i < PIECES; i++) {
        float under = i == LITTLE_BOX ? FURNITURE[BOX].size.y
                      : i == SCREEN   ? FURNITURE[TABLE].size.y
                                      : 0; // two of them are on another one
        fallen[i] = 0;
        pieces[i] = add_piece(i, (Vec2){FURNITURE[i].x, ROAD - FURNITURE[i].size.y / 2 - under});
    }
    brake = physics_join(
        world, &(PhysicsJoinSetup){.kind = JOIN_GLUE, .other = van, .at = physics_at(world, van), .spring = 3});
    hand = 0;
    gas = 0;
    stage = LOADING;
    since_stage = 0;
    camera.limits = (Rect){-100, -1000, HOME + 700, 1720};
    camera_jump(&camera, 540, 360);
}

/** @brief Is a piece on the van? */
static bool is_on(PhysicsThing piece) {
    Vec2 at = physics_at(world, piece), middle = physics_at(world, van), from = {at.x - middle.x, at.y - middle.y};
    float angle = physics_angle(world, van), across = from.x * SDL_cosf(angle) + from.y * SDL_sinf(angle),
          down = from.y * SDL_cosf(angle) - from.x * SDL_sinf(angle);
    return across > -170 && across < 170 && down < 0 && down > -600;
}

/** @brief The van sets off. */
static void set_off(void) {
    physics_unjoin(world, hand);
    physics_unjoin(world, brake);
    hand = 0;
    stage = DRIVING;
    since_stage = 0;
    sound_play(S_HORN, .5f, 1);
}

/** @brief For tests: all of it is piled up, as somebody would. */
static void load_all(void) {
    // from the floor of the van up, without any of them inside another
    static const Vec2 WHERE[PIECES] = {[WARDROBE] = {-108, 68},
        [PIANO] = {-2, 48},
        [FRIDGE] = {-2, 158},
        [SOFA] = {-70, 258},
        [TABLE] = {-60, 326},
        [SCREEN] = {-60, 390},
        [BOX] = {-86, 447},
        [LITTLE_BOX] = {-36, 441},
        [PLANT] = {-60, 520}};
    for (int i = 0; i < PIECES; i++) {
        physics_place(world, pieces[i], (Vec2){VAN_X + WHERE[i].x, ROAD - WHEEL - 38 - WHERE[i].y}, 0);
    }
}

/** @brief Once. */
static void start(void) {
    ui_style = ui_style_from(color_hex(0xFFF6E6), color_hex(0x33304A), color_hex(0xD9482B), color_hex(0x33304A));
    begin();
    door_whole("carried", &carried);
    door_number("van.x", &camera.x);
    door_flag("bones", &bones);
    door_action("load_all", load_all);
    door_action("set_off", set_off);
    door_action("begin", begin);
}

// ---------- what happens

/** @brief The hand, with the mouse, a finger or the stick. */
static void carry(float dt) {
    Vec2 way = input_move();
    if (way.x * way.x + way.y * way.y > .05f) {
        with_mouse = false;
        cursor.x = SDL_clamp(cursor.x + way.x * 620 * dt, -40, 1230);
        cursor.y = SDL_clamp(cursor.y + way.y * 620 * dt, 20, ROAD);
    } else if (input.mouse_moved || input.click) {
        with_mouse = true;
    }
    if (with_mouse) {
        cursor = camera_from_screen(&camera, input.mouse);
    }
    bool takes = with_mouse ? input.click && !ui_covered() : input.ok && !hand,
         holds = with_mouse ? input.mouse_down : hand && !input.ok;
    if (takes) {
        PhysicsThing thing = physics_find(world, cursor);
        if (thing && physics_tag(world, thing) >= 0) {
            hand = physics_grab(world, thing, cursor);
        }
    } else if (hand && !holds) {
        physics_unjoin(world, hand);
        hand = 0;
    }
    physics_drag(world, hand, (Vec2){cursor.x, SDL_min(cursor.y, ROAD - 8)});
}

/** @brief The pedals: the wheels do the rest. */
static void drive(float dt) {
    float wanted = stage == DRIVING ? input_move().x : 0;
    gas += SDL_clamp(wanted - gas, -1.6f * dt, .8f * dt); // nobody steps on it at once
    for (int i = 0; i < 2; i++) {
        physics_drive(world, axles[i], gas * FASTEST);
    }
    Vec2 at = physics_at(world, van), speed = physics_speed(world, van);
    if (stage == DRIVING && at.x > HOME - 60 && SDL_fabsf(speed.x) < 60) {
        stage = THERE;
        since_stage = 0;
        sound_play(S_HORN, .5f, 1.2f);
    }
    sound_ears(camera.x, camera.y, 1500);
    sound_stay(S_ENGINE, 0, at.x, at.y, .16f + .2f * SDL_fabsf(gas), .8f + SDL_fabsf(speed.x) / 380);
}

/** @brief What hits is heard, and felt if it is on the van. */
static void hear(void) {
    const PhysicsEvent *events;
    for (int i = physics_events(world, &events) - 1; i >= 0; i--) {
        const PhysicsEvent *e = &events[i];
        int piece = SDL_max(physics_tag(world, e->one), physics_tag(world, e->other));
        if (e->what == PHYSICS_HITS && since_stage > .1f) {
            float loud = SDL_clamp(e->speed / 700, 0, 1), weight = piece >= 0 ? FURNITURE[piece].weight : 1;
            sound_play_at(S_THUD, e->at.x, e->at.y, loud * .9f, 1.35f - .25f * weight);
            if (e->speed > 260) {
                input_rumble(0, loud * .7f, loud * .3f, .12f);
            }
        }
    }
}

// ---------- the drawing

/** @brief A rectangle around 0, 0 with its corners a bit round. */
static void box(float x, float y, float w, float h, float round_, Uint32 color) {
    draw_rect(x, y, w, h, round_, color_hex(color));
}

/** @brief A piece of furniture, around its middle. */
static void draw_furniture(int which) {
    const Vec2 half = {FURNITURE[which].size.x / 2, FURNITURE[which].size.y / 2};
    if (which == FRIDGE) {
        box(-half.x, -half.y, 60, 122, 7, 0xBFE0D6);
        box(-half.x, -half.y, 46, 122, 7, 0xE3F4EE);
        box(-half.x, -19, 60, 4, 0, 0x8DB8AC);
        box(-half.x + 8, -44, 5, 18, 2, 0x5E8379);
        box(-half.x + 8, -6, 5, 28, 2, 0x5E8379);
        box(4, 14, 12, 10, 1, 0xF2B544); // a magnet, and a drawing of somebody
        box(-4, 28, 18, 22, 1, 0xFFFFFF);
        draw_circle(5, 36, 4, color_hex(0xD9482B));
    } else if (which == SOFA) {
        box(-75, -33, 26, 58, 9, 0x4F3B7D);
        box(49, -21, 26, 46, 9, 0x4F3B7D);
        box(-66, -8, 132, 30, 4, 0x5E4891);
        box(-52, -10, 50, 17, 6, 0x8068B8);
        box(0, -10, 50, 17, 6, 0x8068B8);
        box(-66, 24, 8, 9, 1, 0x33304A);
        box(58, 24, 8, 9, 1, 0x33304A);
    } else if (which == WARDROBE) {
        box(-half.x, -half.y, 84, 132, 4, 0x8C4F2B);
        box(-half.x + 6, -half.y + 7, 34, 112, 2, 0xB56C3D);
        box(2, -half.y + 7, 34, 112, 2, 0xB56C3D);
        box(-6, -2, 4, 14, 2, 0xF2D39B);
        box(2, -2, 4, 14, 2, 0xF2D39B);
    } else if (which == PIANO) {
        box(-half.x, -half.y, 118, 92, 4, 0x2B2838);
        box(-half.x + 8, -half.y + 8, 102, 30, 2, 0x413D55);
        box(-half.x + 4, -2, 110, 9, 1, 0xFFFDF5);
        for (int i = 0; i < 12; i++) {
            if (i % 7 != 2 && i % 7 != 6) {
                box(-half.x + 10 + 9 * (float)i, -2, 4, 5, 0, 0x2B2838);
            }
        }
        box(-half.x + 4, 7, 110, 5, 1, 0x1B1926);
    } else if (which == TABLE) {
        box(-57, -20, 12, 51, 2, 0xA8743F);
        box(45, -20, 12, 51, 2, 0xA8743F);
        box(-60, -31, 120, 12, 3, 0xD79A57);
    } else if (which == PLANT) {
        for (int i = 0; i < 5; i++) {
            float turn = -2.6f + .52f * (float)i;
            transform_push();
            transform_move(0, 2);
            transform_rotate(turn);
            draw_ellipse(20, 0, 25, 8, color_hex(i % 2 ? 0x3E8E5A : 0x57AB6E));
            transform_pop();
        }
        draw_polygon((Vec2[]){{-20, 5}, {20, 5}, {14, 43}, {-14, 43}}, 4, color_hex(0xD9783F));
        box(-22, 3, 44, 9, 2, 0xE8935A);
    } else if (which == SCREEN) {
        box(-half.x, -half.y, 88, 58, 5, 0x2B2838);
        box(-half.x + 5, -half.y + 5, 78, 44, 2, 0x4A7A9C);
        draw_polygon((Vec2[]){{-26, -24}, {-6, -24}, {-24, 20}, {-39, 20}}, 4, color_hex(0x6B9ABA));
    } else {
        box(-half.x, -half.y, half.x * 2, half.y * 2, 2, 0xCF9F66);
        box(-5, -half.y, 10, half.y * 2, 0, 0xE6C493);
        box(-half.x, -half.y, half.x * 2, 5, 0, 0xDDB27C);
    }
}

/** @brief Draws something where the physics say that it is. */
static void at_thing(PhysicsThing thing) {
    Vec2 at = physics_at(world, thing);
    transform_push();
    transform_move(at.x, at.y);
    transform_rotate(physics_angle(world, thing));
}

/** @brief What of the van is behind what it carries: the cab and the floor. */
static void draw_van(void) {
    at_thing(van);
    box(72, -102, 92, 113, 10, 0xD9482B);
    box(100, -92, 56, 38, 6, 0xCBE8EC);
    draw_polygon((Vec2[]){{112, -92}, {128, -92}, {114, -54}, {102, -54}}, 4, color_hex(0xE8F7F8));
    box(96, -44, 62, 3, 1, 0xA93420);
    box(100, -38, 12, 4, 2, 0xFFF6E6);
    box(-165, -11, 330, 22, 4, 0xA93420);
    box(152, -22, 14, 14, 5, 0xFFE08A);
    box(-165, -72, 12, 64, 3, 0xD9482B);
    transform_pop();
    for (int i = 0; i < 2; i++) {
        at_thing(wheels[i]);
        draw_circle(0, 0, WHEEL, color_hex(0x2B2838));
        draw_circle(0, 0, WHEEL * .52f, color_hex(0xFFF6E6));
        draw_circle(0, 0, WHEEL * .2f, color_hex(0x2B2838));
        for (int k = 0; k < 4; k++) {
            float turn = (float)k * SDL_PI_F / 2;
            draw_circle(9 * SDL_cosf(turn), 9 * SDL_sinf(turn), 2, color_hex(0xA7A0A8));
        }
        transform_pop();
    }
}

/** @brief A house: the one that is left, or the new one. */
static void draw_house(float x, Uint32 wall, Uint32 roof, bool lit) {
    box(x - 150, ROAD - 250, 300, 252, 0, wall);
    draw_polygon((Vec2[]){{x - 185, ROAD - 245}, {x, ROAD - 380}, {x + 185, ROAD - 245}}, 3, color_hex(roof));
    box(x + 70, ROAD - 372, 34, 80, 2, roof);
    box(x - 34, ROAD - 116, 68, 118, 4, 0x33304A);
    box(x - 28, ROAD - 110, 56, 112, 2, lit ? 0xF2B544 : 0x5E4891);
    for (int i = 0; i < 2; i++) {
        float at = x + (i ? 62.f : -120.f);
        box(at, ROAD - 200, 58, 58, 3, 0xFFF6E6);
        box(at + 5, ROAD - 195, 48, 48, 1, lit ? 0xFFE08A : 0x7FA7AD);
        box(at + 27, ROAD - 195, 4, 48, 0, 0xFFF6E6);
    }
}

/** @brief The sky, the sun and the hills that are far, which move less. */
static void draw_far(void) {
    for (int i = 0; i < 60; i++) {
        float part = (float)i / 59;
        draw_sharp_rect(view_area.x, view_area.y + view_area.h * (float)i / 60, view_area.w, view_area.h / 60 + 1,
            color_mix(color_hex(0x9ED2D6), color_hex(0xFFE9C9), part));
    }
    draw_circle(view_area.x + view_area.w - 250 - camera.x * .015f, 170, 58, color_hex(0xFFF6E6));
    static const Uint32 HILL[2] = {0xA5D0B4, 0x7DB894};
    for (int k = 0; k < 2; k++) {
        float moved = camera.x * (.12f + .16f * (float)k), step = 32;
        for (float at = SDL_floorf((view_area.x + moved) / step) * step; at < view_area.x + view_area.w + moved;
            at += step) {
            float a = 420 + 60 * (float)k + 46 * SDL_sinf(at * .0042f + (float)k * 2) + 20 * SDL_sinf(at * .011f),
                  b = 420 + 60 * (float)k + 46 * SDL_sinf((at + step) * .0042f + (float)k * 2) +
                      20 * SDL_sinf((at + step) * .011f);
            draw_polygon(
                (Vec2[]){{at - moved, a}, {at - moved + step + 1, b}, {at - moved + step + 1, 900}, {at - moved, 900}},
                4, color_hex(HILL[k]));
        }
    }
}

/** @brief The road, and what is beside it. */
static void draw_road(void) {
    Rect seen = transform_seen();
    for (float x = SDL_floorf(seen.x / 520) * 520; x < seen.x + seen.w + 200; x += 520) { // trees and posts, behind
        float y = road_at(x), high = 120 + 50 * SDL_sinf(x * 1.7f);
        if (x > 1500 && x < HOME - 500) {
            box(x - 6, y - high, 12, high + 10, 3, 0x8C5A3C);
            draw_circle(x, y - high - 18, 52, color_hex(0x4F9A66));
            draw_circle(x - 26, y - high + 10, 34, color_hex(0x5FAE75));
        }
    }
    for (int i = 0; i + 1 < POINTS; i++) {
        Vec2 a = road[i], b = road[i + 1];
        if (b.x < seen.x || a.x > seen.x + seen.w) {
            continue;
        }
        draw_polygon((Vec2[]){{a.x, a.y}, {b.x + 1, b.y}, {b.x + 1, 1500}, {a.x, 1500}}, 4, color_hex(0xC98B5A));
        draw_polygon((Vec2[]){{a.x, a.y + 24}, {b.x + 1, b.y + 24}, {b.x + 1, b.y + 34}, {a.x, a.y + 34}}, 4,
            color_hex(0xB5774A));
        draw_polygon(
            (Vec2[]){{a.x, a.y}, {b.x + 1, b.y}, {b.x + 1, b.y + 25}, {a.x, a.y + 25}}, 4, color_hex(0x565069));
        if (i % 2) {
            draw_polygon((Vec2[]){{a.x + 6, a.y + 10}, {b.x - 4, b.y + 10}, {b.x - 4, b.y + 14}, {a.x + 6, a.y + 14}},
                4, color_hex(0xFFE08A));
        }
    }
}

/** @brief The hand of whoever is loading. */
static void draw_hand(void) {
    PhysicsThing under = hand ? 0 : physics_find(world, cursor);
    if (with_mouse && !hand) {
        return; // there is already an arrow
    }
    float big = hand ? 9.f : under && physics_tag(world, under) >= 0 ? 15.f : 12.f;
    draw_circle(cursor.x, cursor.y, big + 3, color_hex(0x33304A));
    draw_circle(cursor.x, cursor.y, big, color_hex(hand ? 0xF2B544 : 0xFFF6E6));
}

/** @brief What is over the world. */
static void draw_over(void) {
    char says[80];
    Color ink = color_hex(0x33304A);
    if (stage == LOADING) {
        text_draw(FONT_BOLD, 50, 0, safe_area.x + 48, safe_area.y + 58, ALIGN_LEFT, ink, text_get("title"));
        text_draw(FONT_REGULAR, 25, 0, safe_area.x + 48, safe_area.y + 104, ALIGN_LEFT, ink, text_get("load"));
        prompt_text(FONT_REGULAR, 26, safe_area.x + 48, safe_area.y + 148, ALIGN_LEFT, ink,
            prompts_with() == WITH_KEYBOARD  ? "{click}"
            : prompts_with() == WITH_FINGERS ? ""
                                             : "{move}  {ok}");
    }
    if (stage != THERE) {
        SDL_snprintf(says, sizeof says, "%s: %d/%d", text_get("left"), carried, PIECES);
        text_draw(FONT_BOLD, 28, 0, safe_area.x + safe_area.w - 48, safe_area.y + 56, ALIGN_RIGHT, ink, says);
    }
    if (stage == LOADING && carried > 0) {
        Rect go = {safe_area.x + safe_area.w - 288, safe_area.y + safe_area.h - 100, 240, 64};
        ui_cover(go);
        if (ui_press(1, go, text_get("go"), true)) {
            set_off();
        }
    } else if (stage == DRIVING) {
        // a fridge under the van can leave it stuck, and nobody should have to close the game for that
        if (ui_press(3, (Rect){safe_area.x + 48, safe_area.y + 34, 210, 48}, text_get("again"), false)) {
            begin();
        }
    }
    if (stage == DRIVING && since_stage < 6) {
        prompt_text(FONT_BOLD, 34, 640, safe_area.y + 120, ALIGN_CENTER, ink, text_get("keys"));
    } else if (stage == THERE) {
        float shown = motion(EASE_BOUNCE, since_stage, .6f, .5f);
        Rect area = rect_place(safe_area, 620, 270, .5f, .3f);
        come_begin(COME_UP, area, shown);
        ui_panel(area);
        SDL_snprintf(says, sizeof says, "%d/%d", carried, PIECES);
        text_draw(FONT_BOLD, 84, 0, area.x + area.w / 2, area.y + 76, ALIGN_CENTER, color_hex(0xD9482B), says);
        text_draw(FONT_REGULAR, 26, 0, area.x + area.w / 2, area.y + 148, ALIGN_CENTER, ink,
            text_get(carried == PIECES ? "all"
                     : carried         ? "some"
                                       : "none"));
        if (ui_press(2, (Rect){area.x + area.w / 2 - 130, area.y + 186, 260, 60}, text_get("again"), true) &&
            since_stage > 1) {
            begin();
        }
        come_end();
    }
}

/** @brief Every picture. */
static void frame(void) {
    touch_plays = stage == DRIVING ? TOUCH_AUTO : TOUCH_NOTHING; // before, a finger takes things
    float dt = SDL_min(input.dt, 1 / 30.f);
    since_stage += dt;
    if (stage == LOADING) {
        carry(dt);
    }
    drive(dt);
    physics_update(world, dt);
    hear();
    carried = 0;
    for (int i = 0; i < PIECES; i++) {
        carried += is_on(pieces[i]);
        // what has fallen does not get in the way for ever: a fridge under the wheels, and nobody would get there
        fallen[i] = stage == DRIVING && !is_on(pieces[i]) ? fallen[i] + dt : 0;
        if (fallen[i] > OUT_S && fallen[i] - dt <= OUT_S) {
            physics_ignores(world, pieces[i], 1u << VAN_LAYER);
        }
    }
    Vec2 at = physics_at(world, van);
    camera_follow(&camera, stage == LOADING ? 540 : at.x + 170, stage == LOADING ? 360 : at.y - 110, 3, dt);
    draw_far();
    camera_begin(&camera);
    draw_house(-10 + 60, 0xE8C9A0, 0x9C4A3A, false);
    draw_house(HOME + 260, 0xF4DDB8, 0x3F7F86, true);
    draw_road();
    draw_van();
    for (int i = 0; i < PIECES; i++) {
        at_thing(pieces[i]);
        draw_furniture(i);
        transform_pop();
    }
    if (bones) {
        physics_draw(world);
    }
    if (stage == LOADING) {
        draw_hand();
    }
    camera_end();
    draw_over();
    game_quit = game_quit || input.back;
}

/** @brief Before closing. */
static void stop(void) {
    physics_free(world);
}

/** What the engine has to know about this game. */
static const Game MOVING = {.name = "Moving day",
    .id = "dev.cindie.moving",
    .version = "0.1.0",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .audio = {.sounds = SOUNDS, .sound_count = SDL_arraysize(SOUNDS)},
    .start = start,
    .stop = stop,
    .frame = frame};

/** @brief It opens the game. */
int main(int argc, char **argv) {
    return engine_run(&MOVING, argc, argv);
}
