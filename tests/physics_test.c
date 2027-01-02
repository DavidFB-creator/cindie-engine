/**
 * @file physics_test.c
 * @brief Tests of the physics: that things fall, stay, roll, hang and break as in life, and that the same steps always give the same.
 */
#include "physics/physics.h"
#include "check.h"
#include <SDL3/SDL.h>

/** Where everything is after five seconds, in a number: see test_same(). It only changes if the physics do. */
#define IN_ALL 0xf7d2d671u
/** Seconds of a picture. */
#define PICTURE (1.f / 60)

/** @brief Lets some seconds go by. */
static void go(Physics *p, float seconds) {
    for (int i = 0; i < (int)(seconds * 60 + .5f); i++) {
        physics_update(p, PICTURE);
    }
}

/** @brief How many times that has happened with a thing in the last update. */
static int happened(const Physics *p, PhysicsWhat what, PhysicsThing with) {
    const PhysicsEvent *events;
    int n = 0;
    for (int i = physics_events(p, &events) - 1; i >= 0; i--) {
        n += events[i].what == what && (events[i].one == with || events[i].other == with);
    }
    return n;
}

/** @brief A floor that is still, 40 high, with its top at a height. */
static PhysicsThing add_floor(Physics *p, float y) {
    return physics_add(p, &(PhysicsSetup){.kind = PHYSICS_STILL, .at = {0, y + 20}, .size = {4000, 40}});
}

/** @brief Falling, and what is known of a thing. */
static void test_fall(void) {
    Physics *p = physics_new((Vec2){0, 1200});
    PhysicsThing ball = physics_add(p, &(PhysicsSetup){.radius = 32, .tag = 5});
    go(p, .5f);
    Vec2 at = physics_at(p, ball), speed = physics_speed(p, ball);
    check(SDL_fabsf(speed.y - 600) < 5 && SDL_fabsf(at.y - 150) < 8,
        "what falls half a second has gone where Newton says");
    check(physics_tag(p, ball) == 5 && physics_here(p, ball) && at.x == 0, "and it is still the same one");
    PhysicsThing box = physics_add(p, &(PhysicsSetup){.at = {500, 0}, .size = {64, 64}}),
                 iron = physics_add(p, &(PhysicsSetup){.at = {900, 0}, .size = {64, 64}, .weight = 2});
    check(SDL_fabsf(physics_weight(p, box) - 1) < .01f && SDL_fabsf(physics_weight(p, iron) - 2) < .01f,
        "a box of a metre weighs 1");
    physics_push(p, box, (Vec2){300, 0}, physics_at(p, box));
    physics_push(p, iron, (Vec2){300, 0}, physics_at(p, iron));
    check(SDL_fabsf(physics_speed(p, box).x - 300) < 1 && SDL_fabsf(physics_speed(p, iron).x - 150) < 1,
        "a blow gives it that speed, and half to what weighs twice as much");
    physics_place(p, box, (Vec2){50, 60}, 1);
    check(physics_at(p, box).x == 50 && SDL_fabsf(physics_angle(p, box) - 1) < .01f && physics_speed(p, box).x == 0,
        "it can be put somewhere else, and it is still");
    PhysicsThing wall = physics_add(
                     p, &(PhysicsSetup){.kind = PHYSICS_STILL, .at = {3000, 200}, .size = {200, 20}, .layer = 3}),
                 over[2];
    for (int i = 0; i < 2; i++) {
        over[i] = physics_add(p, &(PhysicsSetup){.at = {2960 + 80 * (float)i, 100}, .radius = 20});
    }
    physics_ignores(p, over[0], 1u << 3);
    go(p, 1);
    check(physics_at(p, over[0]).y > 300 && physics_touch(p, over[1], wall), "some things can go through others");
    physics_remove(p, box);
    PhysicsThing next = physics_add(p, &(PhysicsSetup){.radius = 20});
    check(!physics_here(p, box) && next != box && physics_here(p, next) && physics_weight(p, box) == 0,
        "one that has gone is not taken for the one that comes in its place");
    physics_remove(p, box);
    check(physics_here(p, next) && !physics_add(p, &(PhysicsSetup){0}) &&
              !physics_add(p, &(PhysicsSetup){.points = (Vec2[]){{0, 0}, {9, 9}}, .count = 2}),
        "and what has no shape is not a thing");
    physics_free(p);
}

/** @brief A tower, which has to stay. */
static void test_tower(void) {
    Physics *p = physics_new((Vec2){0, 1200});
    PhysicsThing tower[10];
    add_floor(p, 0);
    for (int i = 0; i < 10; i++) {
        tower[i] = physics_add(p, &(PhysicsSetup){.at = {0, -32 - 64 * (float)i}, .size = {64, 64}});
    }
    go(p, 8);
    float worst = 0;
    bool still = true;
    for (int i = 0; i < 10; i++) {
        worst = SDL_max(
            worst, SDL_fabsf(physics_at(p, tower[i]).x) + SDL_fabsf(physics_at(p, tower[i]).y + 32 + 64 * (float)i));
        still = still && physics_resting(p, tower[i]);
    }
    printf("     the one that has moved the most, %.2f units\n", worst);
    check(worst < 8 && still, "a tower of ten boxes stays, and rests");
    check(
        physics_touch(p, tower[3], tower[4]) && !physics_touch(p, tower[3], tower[5]), "it is known who touches whom");
    check(physics_on_floor(p, tower[9]), "and who is on something");
    physics_blast(p, (Vec2){-60, -40}, 300, 900);
    go(p, 2);
    check(!physics_resting(p, tower[9]) || SDL_fabsf(physics_at(p, tower[9]).x) > 40, "an explosion throws it down");
    physics_free(p);
}

/** @brief What is heard and what comes in. */
static void test_events(void) {
    Physics *p = physics_new((Vec2){0, 1200});
    PhysicsThing floor_ = add_floor(p, 0),
                 ghost = physics_add(
                     p, &(PhysicsSetup){.kind = PHYSICS_STILL, .at = {0, -100}, .size = {200, 50}, .ghost = true}),
                 ball = physics_add(p, &(PhysicsSetup){.at = {0, -300}, .radius = 20, .bounce = .5f});
    int came = 0, went = 0, hits = 0;
    float strongest = 0;
    bool rose = false;
    for (int i = 0; i < 240; i++) {
        physics_update(p, PICTURE);
        came += happened(p, PHYSICS_STARTS, ghost);
        went += happened(p, PHYSICS_ENDS, ghost);
        const PhysicsEvent *events;
        for (int k = physics_events(p, &events) - 1; k >= 0; k--) {
            if (events[k].what == PHYSICS_HITS) {
                hits++;
                strongest = SDL_max(strongest, events[k].speed);
                check(hits > 1 ||
                          ((events[k].one == floor_ || events[k].other == floor_) && SDL_fabsf(events[k].at.y) < 6),
                    "a blow says who and where");
            }
        }
        rose = rose || (hits && physics_speed(p, ball).y < -100);
    }
    check(came >= 1 && came == went + (came > went),
        "a ghost says who comes in and who goes out, and does not stop them");
    check(hits >= 2 && strongest > 650 && strongest < 900 && rose, "and what bounces hits less each time");
    physics_free(p);
}

/** @brief A map, with a ball that rolls on it without tripping. */
static void test_map(void) {
    TileMap map = {0};
    map.kinds['#'] = TILE_SOLID;
    map.kinds['='] = TILE_LEDGE;
    tiles_read(&map, "#          #\n#          #\n#  ==      #\n#          #\n############\n####  ######", 64);
    Physics *p = physics_new((Vec2){0, 1200});
    PhysicsThing floor_ = physics_add_map(p, &map, .6f),
                 ball = physics_add(p, &(PhysicsSetup){.at = {600, 236}, .radius = 20});
    go(p, .3f);
    physics_go(p, ball, (Vec2){-250, 0});
    float highest = 999, slowest = 999;
    for (int i = 0; i < 90; i++) {
        physics_update(p, PICTURE);
        highest = SDL_min(highest, physics_at(p, ball).y);
        slowest = SDL_min(slowest, SDL_fabsf(physics_speed(p, ball).x));
    }
    printf("     it has not jumped more than %.2f units, and never gone slower than %.0f\n", 236 - highest, slowest);
    check(physics_touch(p, ball, floor_) && highest > 235 && slowest > 100,
        "a ball rolls over the tiles of a map without tripping on their joins");
    go(p, 3);
    check(physics_at(p, ball).x > 64, "and the wall stops it");
    PhysicsThing box = physics_add(p, &(PhysicsSetup){.at = {250, 200}, .size = {30, 30}, .upright = true});
    physics_go(p, box, (Vec2){0, -560});
    float top = 999;
    for (int i = 0; i < 150; i++) {
        physics_update(p, PICTURE);
        top = SDL_min(top, physics_at(p, box).y);
    }
    check(top < 100 && SDL_fabsf(physics_at(p, box).y - 113) < 3, "a ledge is jumped through from under, and stood on");
    PhysicsSeen seen = physics_look(p, (Vec2){400, 100}, (Vec2){400, 900});
    check(seen.thing == floor_ && SDL_fabsf(seen.at.y - 256) < 1 && seen.out.y < -.9f,
        "what is found in a straight line");
    check(physics_find(p, physics_at(p, box)) == box && !physics_find(p, (Vec2){400, 100}), "and in a place");
    physics_free(p);
    tiles_free(&map);
}

/** @brief What is joined. */
static void test_joins(void) {
    Physics *p = physics_new((Vec2){0, 1200});
    PhysicsThing ball = physics_add(p, &(PhysicsSetup){.at = {200, 0}, .radius = 20});
    PhysicsJoin rope =
        physics_join(p, &(PhysicsJoinSetup){.kind = JOIN_ROPE, .other = ball, .from = {0, 0}, .to = {200, 0}});
    float longest = 0, lowest = 0;
    Vec2 from, to;
    for (int i = 0; i < 180; i++) {
        physics_update(p, PICTURE);
        physics_join_ends(p, rope, &from, &to);
        longest = SDL_max(longest, SDL_sqrtf(to.x * to.x + to.y * to.y));
        lowest = SDL_max(lowest, to.y);
    }
    check(longest < 206 && lowest > 190 && from.x == 0,
        "what hangs from a rope swings, and the rope does not get longer");
    physics_unjoin(p, rope);
    go(p, 1);
    check(physics_at(p, ball).y > 400 && !physics_joined(p, rope), "without it, it falls");

    PhysicsThing load = physics_add(p, &(PhysicsSetup){.at = {900, 0}, .size = {64, 64}, .weight = 3});
    PhysicsJoin thin = physics_join(
                    p, &(PhysicsJoinSetup){.kind = JOIN_GLUE, .other = load, .at = {900, 0}, .breaks = 2000}),
                strong = physics_join(p, &(PhysicsJoinSetup){.kind = JOIN_GLUE,
                                             .one = physics_add(p, &(PhysicsSetup){.at = {1200, 0}, .size = {64, 64}}),
                                             .at = {1200, 0},
                                             .breaks = 2000});
    int broke = 0;
    for (int i = 0; i < 30; i++) {
        physics_update(p, PICTURE);
        broke += happened(p, PHYSICS_BREAKS, load);
    }
    check(broke == 1 && !physics_joined(p, thin) && physics_joined(p, strong),
        "what is too heavy breaks what holds it, and what is not, does not");

    PhysicsThing door = physics_add(p, &(PhysicsSetup){.at = {2050, 0}, .size = {100, 10}, .floats = true});
    PhysicsJoin hinge = physics_join(
        p, &(PhysicsJoinSetup){
               .kind = JOIN_HINGE, .other = door, .at = {2000, 0}, .low = -.5f, .high = 1, .speed = 2, .strength = 1});
    go(p, 2);
    check(SDL_fabsf(physics_angle(p, door) - 1) < .05f, "a hinge with a motor turns clockwise, as far as it can");
    physics_drive(p, hinge, -2);
    go(p, 2);
    check(SDL_fabsf(physics_angle(p, door) + .5f) < .05f, "and back");
    physics_remove(p, door);
    check(!physics_joined(p, hinge), "without what it held, a join is not there");
    go(p, .1f);
    physics_free(p);
}

/** @brief A vehicle with two wheels. */
static void test_vehicle(void) {
    Physics *p = physics_new((Vec2){0, 1200});
    add_floor(p, 0);
    PhysicsThing body = physics_add(p, &(PhysicsSetup){.at = {0, -70}, .size = {200, 50}}), wheels[2];
    PhysicsJoin axles[2];
    for (int i = 0; i < 2; i++) {
        Vec2 at = {i ? 70.f : -70.f, -30};
        wheels[i] = physics_add(p, &(PhysicsSetup){.at = at, .radius = 30, .grip = 1});
        axles[i] = physics_join(
            p, &(PhysicsJoinSetup){
                   .kind = JOIN_WHEEL, .one = body, .other = wheels[i], .at = at, .speed = 8, .strength = 1});
    }
    go(p, 3);
    Vec2 speed = physics_speed(p, body);
    check(physics_at(p, body).x > 300 && SDL_fabsf(speed.x - 240) < 25 && SDL_fabsf(physics_angle(p, body)) < .2f,
        "with its wheels turning clockwise, it goes to the right as fast as they turn");
    check(physics_at(p, body).y < -45 && physics_at(p, body).y > -80, "and its springs hold it");
    for (int i = 0; i < 2; i++) {
        physics_drive(p, axles[i], 0);
    }
    go(p, 2);
    check(SDL_fabsf(physics_speed(p, body).x) < 5, "and it brakes");
    physics_free(p);
}

/** @brief Holding something with the hand. */
static void test_hand(void) {
    Physics *p = physics_new((Vec2){0, 1200});
    PhysicsThing floor_ = add_floor(p, 0),
                 box = physics_add(p, &(PhysicsSetup){.at = {0, -32}, .size = {64, 64}, .weight = 3});
    go(p, .2f);
    PhysicsJoin hand = physics_grab(p, box, physics_at(p, box));
    physics_drag(p, hand, (Vec2){200, -300});
    go(p, 2);
    Vec2 at = physics_at(p, box);
    check(SDL_fabsf(at.x - 200) < 12 && SDL_fabsf(at.y + 300) < 12,
        "what is held goes where the hand goes, though it is heavy");
    physics_drag(p, hand, (Vec2){200, 400});
    go(p, 2);
    check(physics_at(p, box).y < -28, "but not through the floor");
    physics_unjoin(p, hand);
    check(!physics_grab(p, floor_, (Vec2){0, 0}), "what is still cannot be held");
    physics_drag(p, hand, (Vec2){0, 0});
    go(p, 1);
    check(SDL_fabsf(physics_at(p, box).y + 32) < 1, "and when it is let go, it falls");
    physics_free(p);
}

/** @brief A number that comes out of where everything is. */
static Uint32 all_of(int pictures, float dt, int *steps) {
    Physics *p = physics_new((Vec2){0, 1200});
    PhysicsThing things[60];
    add_floor(p, 0);
    for (int i = 0; i < 60; i++) {
        things[i] = physics_add(p, &(PhysicsSetup){.at = {(float)(i % 7) * 45 - 130, -60 - 50 * (float)(i / 7)},
                                       .size = i % 3 ? (Vec2){40, 30} : (Vec2){0, 0},
                                       .radius = i % 3 ? 0.f : 18.f,
                                       .angle = (float)i});
    }
    for (int i = 0; i < pictures; i++) {
        physics_update(p, dt);
    }
    Uint32 number = 0;
    for (int i = 0; i < 60; i++) {
        Vec2 at = physics_at(p, things[i]);
        float angle = physics_angle(p, things[i]);
        number = SDL_crc32(SDL_crc32(number, &at, sizeof at), &angle, sizeof angle);
    }
    *steps = pictures;
    physics_free(p);
    return number;
}

/** @brief The same steps, the same end; and pictures that do not go as the steps. */
static void test_same(void) {
    int n;
    Uint32 first = all_of(300, PICTURE, &n);
    printf("     after five seconds, everything is at %08x\n", (unsigned)first);
    check(first == all_of(300, PICTURE, &n), "the same steps give the same, to the last bit");
    check(first == IN_ALL, "and in any computer, whatever its system is");
    Physics *p = physics_new((Vec2){0, 0});
    PhysicsThing ball = physics_add(p, &(PhysicsSetup){.radius = 20});
    physics_go(p, ball, (Vec2){600, 0});
    float before = 0, least = 9, most = 0;
    for (int i = 0; i < 200; i++) { // at 144 pictures a second it moves in all of them, and always the same
        physics_update(p, 1 / 144.f);
        float x = physics_at(p, ball).x, moved = x - before;
        before = x;
        least = i > 5 ? SDL_min(least, moved) : least;
        most = i > 5 ? SDL_max(most, moved) : most;
    }
    check(most - least < .05f && SDL_fabsf(most - 600 / 144.f) < .05f,
        "at any number of pictures a second, what moves is seen moving smoothly");
    Uint64 start = SDL_GetTicksNS();
    all_of(300, PICTURE, &n);
    double ms = (double)(SDL_GetTicksNS() - start) / 1e6 / 300;
    printf("     %.3f ms each picture, with 60 things\n", ms);
    check(ms < 2, "and it takes nothing");
    physics_free(p);
}

/** @brief A pull lasts what it has to, however many pictures there are in a second. */
static void test_pull(void) {
    static const int A_SECOND[] = {20, 30, 60, 75, 144, 240, 500};
    float least = 1e9f, most = 0;
    for (size_t k = 0; k < SDL_arraysize(A_SECOND); k++) {
        Physics *p = physics_new((Vec2){0, 0});
        PhysicsThing box = physics_add(p, &(PhysicsSetup){.size = {64, 64}});
        for (int i = 0; i < A_SECOND[k]; i++) {
            physics_pull(p, box, (Vec2){600, 0});
            physics_update(p, 1.f / (float)A_SECOND[k]);
        }
        least = SDL_min(least, physics_speed(p, box).x);
        most = SDL_max(most, physics_speed(p, box).x);
        physics_free(p);
    }
    check(least > 580 && most < 602, "a second of pulling gives the same speed at 20 pictures a second and at 500");
}

/** @brief Many at once: more than what fits in a small list. */
static void test_many(void) {
    Physics *p = physics_new((Vec2){0, 1200});
    PhysicsThing under = add_floor(p, 0), box[45];
    for (int i = 0; i < 45; i++) {
        box[i] = physics_add(p, &(PhysicsSetup){.at = {-1900 + 80 * (float)i, -32}, .size = {64, 64}});
    }
    go(p, 1);
    int touching = 0;
    for (int i = 0; i < 45; i++) {
        touching += physics_touch(p, under, box[i]) && physics_touch(p, box[i], under);
    }
    check(touching == 45, "a floor touches all that is on it, and all of it touches the floor");
    physics_free(p);

    enum { TEETH = 2200 };

    char *text = SDL_malloc(2 * TEETH + 4), *at = text;
    for (int row = 0; row < 2; row++) {
        for (int i = 0; i < TEETH; i++) {
            *at++ = row || i % 2 == 0 ? '#' : ' ';
        }
        *at++ = '\n';
    }
    *at = 0;
    TileMap map = {.kinds['#'] = TILE_SOLID};
    bool read = tiles_read(&map, text, 64);
    SDL_free(text);
    p = physics_new((Vec2){0, 1200});
    PhysicsThing ground = physics_add_map(p, &map, -1), ball[30]; // less than no grip is none
    for (int i = 0; i < 30; i++) {
        ball[i] = physics_add(p, &(PhysicsSetup){.at = {64 * 20 * (float)i + 96, 0}, .radius = 15, .layer = 3});
    }
    go(p, 1.5f);
    int there = 0, gone = 0;
    for (int i = 0; i < 30; i++) {
        there += physics_at(p, ball[i]).y < 70;
    }
    check(read && there == 30, "a map with thousands of corners is solid in all of it, also without grip");
    physics_ignores(p, ground, 1u << 3);
    go(p, 1.5f);
    for (int i = 0; i < 30; i++) {
        gone += physics_at(p, ball[i]).y > 300;
    }
    check(gone == 30, "and if it ignores a layer, all of it does");
    physics_free(p);
    tiles_free(&map);
}

/** @brief Looking, blasts, and what was resting on something that goes. */
static void test_around(void) {
    Physics *p = physics_new((Vec2){0, 0});
    PhysicsThing wall = physics_add(p, &(PhysicsSetup){.kind = PHYSICS_STILL, .at = {900, 0}, .size = {100, 100}});
    physics_add(p, &(PhysicsSetup){.kind = PHYSICS_STILL, .at = {600, 0}, .size = {100, 100}, .ghost = true});
    PhysicsThing mine = physics_add(p, &(PhysicsSetup){.at = {300, 0}, .size = {60, 60}});
    go(p, .1f);
    PhysicsSeen seen = physics_look(p, (Vec2){400, 0}, (Vec2){1000, 0});
    check(seen.thing == wall && SDL_fabsf(seen.at.x - 850) < 1, "one sees through a ghost");
    check(physics_look(p, (Vec2){300, 0}, (Vec2){1000, 0}).thing == wall && mine, "and from inside of oneself");
    PhysicsThing two[2];
    for (int i = 0; i < 2; i++) { // the same shape, made from one end and from the other one
        float y = 1000 * (float)i + 500, x = i ? 400 : 0;
        two[i] = physics_add(p, &(PhysicsSetup){.at = {x, y}, .size = {64, 64}});
        physics_add_piece(p, two[i], &(PhysicsSetup){.at = {i ? -400 : 400, 0}, .size = {64, 64}});
        physics_blast(p, (Vec2){400, y + 60}, 100, 900);
    }
    float first = physics_speed(p, two[0]).y, second = physics_speed(p, two[1]).y;
    check(first < -20 && SDL_fabsf(first - second) < 1, "a blast pushes the nearest piece, whichever was put first");
    physics_free(p);
    p = physics_new((Vec2){0, 1200});
    PhysicsThing shelf = physics_add(p, &(PhysicsSetup){.kind = PHYSICS_STILL, .at = {0, 20}, .size = {400, 40}}),
                 book = physics_add(p, &(PhysicsSetup){.at = {0, -32}, .size = {64, 64}});
    go(p, 4);
    bool rests = physics_resting(p, book);
    physics_place(p, shelf, (Vec2){0, 900}, 0);
    go(p, 1);
    check(rests && physics_at(p, book).y > 300, "what was asleep on something falls when that is put somewhere else");
    physics_free(p);
}

/** @brief All the tests of the physics. */
int main(int argc, char **argv) {
    (void)argc, (void)argv;
    test_fall();
    test_tower();
    test_events();
    test_map();
    test_joins();
    test_vehicle();
    test_hand();
    test_same();
    test_pull();
    test_many();
    test_around();
    return bad != 0;
}
