/**
 * @file physics.h
 * @brief Things that fall, hit, roll, hang and break, with Box2D inside.
 *
 * It is for when the fun is in how things move on their own: towers, vehicles, ropes, balls. For a hero that runs and jumps, rules/tiles.h is
 * easier, and answers better to whoever plays.
 *
 *     world = physics_new((Vec2){0, 1200});                       // what falls, falls downwards
 *     physics_add_map(world, &map, .6f);
 *     box = physics_add(world, &(PhysicsSetup){.at = {300, 100}, .size = {64, 64}});
 *
 *     physics_update(world, input.dt);                            // in every picture
 *     Vec2 at = physics_at(world, box);                           // its middle
 *     float angle = physics_angle(world, box);
 *
 * All is in design units, seconds and radians, clockwise. A box of 64 x 64 is what in life would measure a metre: things much smaller than 8
 * or bigger than 700 do not move as well. The same steps always give the same, in any computer, so it can be used in tests and online.
 */
#pragma once
#include "graphics/gfx.h"
#include "rules/tiles.h"
#include <stdbool.h>
#include <stdint.h>

/** Design units in a metre. */
#define PHYSICS_METRE 64.f
/** The most corners of a shape. */
#define PHYSICS_CORNERS 8

/** @brief A world: see physics_new(). */
typedef struct Physics Physics;

/** Something in the world. 0 is nothing; one that has been removed is not anything any more, and nothing happens if it is used. */
typedef uint32_t PhysicsThing;
/** What joins two things. 0 is nothing, and the same. */
typedef uint32_t PhysicsJoin;

/** @brief How a thing moves. */
typedef enum {
    PHYSICS_FREE, ///< everything moves it: what falls on it, what pushes it and its own weight
    PHYSICS_STILL, ///< nothing moves it: the floor
    PHYSICS_CARRIES ///< only its speed moves it, and nothing stops it: a lift, or a platform that goes and comes
} PhysicsKind;

/**
 * @brief How a thing is. What is not said stays as usual, so a place and a size are enough.
 *
 * Its shape is a box with `size`, a circle with `radius`, or a box with round corners with both; or a shape without dents, with `points`.
 */
typedef struct {
    PhysicsKind kind; ///< how it moves
    Vec2 at; ///< where its middle is
    float angle; ///< how it is turned
    Vec2 size; ///< its width and its height
    float radius; ///< of a circle or, with a size, of its corners
    const Vec2 *points; ///< its corners around its middle, instead of a size
    int count; ///< how many: PHYSICS_CORNERS at most
    float weight; ///< how heavy it is for its size: 1 is as usual, .3 is cork, and 4, iron. If it is not said, 1
    float
        grip; ///< how hard it is for it to slide: 0 is ice, and 1, rubber. If it is not said, .6; for none, less than 0
    float bounce; ///< how much it bounces: 0 is nothing, and 1, for ever
    float drag; ///< how much the air stops it: for what is seen from above, 3 or 4
    float rolls; ///< how hard it is for it to roll: with 0, a ball does not stop on its own; .05 is a ball on grass
    bool upright; ///< it never turns
    bool fast; ///< it is small and very fast, such as a bullet: it is watched more, so that it goes through nothing
    bool floats; ///< it does not fall
    bool ghost; ///< it is gone through, and only says who touches it: a goal, or a zone
    int layer; ///< from 0 to 31: which group it is of
    uint32_t ignores; ///< the layers that it goes through, one bit for each: 1u << 3 is layer 3
    int tag; ///< any number of the game, such as what kind of thing it is: physics_tag()
} PhysicsSetup;

/** @brief How two things are joined. */
typedef enum {
    JOIN_HINGE, ///< they turn around a place: a door, a pendulum or a wheel without a spring
    JOIN_WHEEL, ///< a wheel (the second one) of a vehicle (the first one), which goes up and down with a spring
    JOIN_ROPE, ///< they cannot go farther than its length, but they can come nearer
    JOIN_ROD, ///< they are always at that length or, with a spring, nearly
    JOIN_GLUE ///< they move as if they were one, until it breaks
} PhysicsJoinKind;

/** @brief A join. */
typedef struct {
    PhysicsJoinKind kind; ///< which one
    PhysicsThing one; ///< the first one; 0 is the world, which does not move
    PhysicsThing other; ///< the second one
    Vec2 at; ///< where, in the world: for a hinge, a wheel or glue
    Vec2 from; ///< where it holds the first one, in the world: for a rope or a rod
    Vec2 to; ///< and the second one
    float length; ///< of a rope or a rod; if it is not said, what there is now between the two places
    float
        spring; ///< how many times it goes and comes in a second: 2 is soft, and 8, hard. 0 is stiff, except for a wheel, where it is 4
    float calm; ///< how soon it stops doing so: 0 is never, and 1, at once. If it is not said, .7
    float low; ///< a hinge does not turn less than this, from how it is now; only if low and high are not the same
    float high; ///< nor more than this
    float speed; ///< of its motor, in radians a second, for a hinge or a wheel
    float strength; ///< of its motor: 0 is none; 1 moves a box of a metre with ease
    float
        breaks; ///< how strong it has to be pulled to break; 0 is never. The weight of a box of a metre, with the usual gravity, is about 1200
    bool touch; ///< the two of them also hit each other; if not, they go through
} PhysicsJoinSetup;

/** @brief What has happened between two things. */
typedef enum {
    PHYSICS_STARTS, ///< they have begun to touch or, if one is a ghost, the other one has come in
    PHYSICS_ENDS, ///< they do not touch any more
    PHYSICS_HITS, ///< a blow: at and speed say where and how strong. For sounds, dust and damage
    PHYSICS_BREAKS ///< a join has broken: one and other are those that it joined
} PhysicsWhat;

/** @brief Something that has happened. */
typedef struct {
    PhysicsWhat what; ///< which of those
    PhysicsThing one; ///< who
    PhysicsThing other; ///< and with whom
    Vec2 at; ///< where, for a blow
    float speed; ///< how fast they came together, for a blow: from 64 up; 300 is a good one
} PhysicsEvent;

/** @brief What is found in a straight line. */
typedef struct {
    PhysicsThing thing; ///< the first one that is found; 0 if nothing is
    Vec2 at; ///< where
    Vec2 out; ///< which way its surface looks there, with a length of 1
} PhysicsSeen;

Physics *physics_new(
    Vec2 gravity); ///< an empty world; {0, 1200} falls well, and {0, 0} is seen from above. NULL if there is no memory
void physics_free(Physics *physics); ///< all of it goes
void physics_gravity(Physics *physics, Vec2 gravity); ///< another gravity from now on
/** Time goes by: once per picture, with input.dt. Inside it goes by sixtieths of a second, and what is seen is always smooth. */
void physics_update(Physics *physics, float dt);
int physics_events(
    const Physics *physics, const PhysicsEvent **out); ///< what has happened in the last physics_update(), and how many

// ---------- things

PhysicsThing physics_add(Physics *physics, const PhysicsSetup *setup); ///< a new thing; 0 if its shape is not good
/** Another piece of the same thing, for shapes with dents: at and angle are from its middle, and only its shape, weight, grip and bounce count. */
bool physics_add_piece(Physics *physics, PhysicsThing thing, const PhysicsSetup *piece);
/** What is solid in a map, as a single thing that is still; its ledges can be jumped through from under. If the map changes, it is removed and added again. */
PhysicsThing physics_add_map(Physics *physics, const TileMap *map, float grip);
/** The ground, or anything still that is not made of boxes: a line through some points, from left to right, that is only solid from above. */
PhysicsThing physics_add_ground(Physics *physics, const Vec2 *points, int count, float grip);
void physics_remove(Physics *physics, PhysicsThing thing); ///< it goes, with all its joins
bool physics_here(const Physics *physics, PhysicsThing thing); ///< is it still there?
Vec2 physics_at(const Physics *physics, PhysicsThing thing); ///< where its middle is, to draw it
float physics_angle(const Physics *physics, PhysicsThing thing); ///< how it is turned
Vec2 physics_point(
    const Physics *physics, PhysicsThing thing, Vec2 from_middle); ///< where a point of it is in the world
Vec2 physics_speed(const Physics *physics, PhysicsThing thing); ///< in units a second
float physics_turning(const Physics *physics, PhysicsThing thing); ///< in radians a second
int physics_tag(const Physics *physics, PhysicsThing thing); ///< the one of its setup
float physics_weight(const Physics *physics, PhysicsThing thing); ///< 1 is a box of a metre of the usual weight
bool physics_resting(const Physics *physics,
    PhysicsThing thing); ///< it has stopped, and nothing will move it until something touches it

void physics_ignores(Physics *physics, PhysicsThing thing,
    uint32_t layers); ///< other layers that it goes through from now on: see PhysicsSetup.ignores
void physics_place(
    Physics *physics, PhysicsThing thing, Vec2 at, float angle); ///< puts it somewhere else at once, and still
void physics_go(Physics *physics, PhysicsThing thing,
    Vec2 speed); ///< gives it a speed; to a PHYSICS_CARRIES, this is how it is moved
void physics_turn(Physics *physics, PhysicsThing thing, float speed); ///< makes it turn, in radians a second
/**
 * @brief A blow, such as a kick: a box of a metre gets exactly this speed more, and what weighs twice as much, half.
 * @param physics the world
 * @param thing who gets it
 * @param push which way, and how much
 * @param at where, in the world: away from its middle, it also turns
 */
void physics_push(Physics *physics, PhysicsThing thing, Vec2 push, Vec2 at);
void physics_pull(Physics *physics, PhysicsThing thing,
    Vec2
        force); ///< the same little by little, such as a rocket: in every picture that it lasts, in units a second, each second
void physics_blast(Physics *physics, Vec2 at, float reach,
    float push); ///< an explosion: pushes away all that is near, and less what is farther

// ---------- what is there

bool physics_touch(const Physics *physics, PhysicsThing one, PhysicsThing other); ///< are they touching now?
bool physics_on_floor(const Physics *physics, PhysicsThing thing); ///< is it on something, against gravity?
PhysicsThing physics_find(const Physics *physics,
    Vec2
        at); ///< what there is in a place, such as under the mouse; what moves goes before the rest. 0 if nothing, and also inside of a map: of it there is only its outline
PhysicsSeen physics_look(
    const Physics *physics, Vec2 from, Vec2 to); ///< what is found first from one place to another; ghosts do not count

// ---------- joins

PhysicsJoin physics_join(Physics *physics, const PhysicsJoinSetup *setup); ///< joins two things; 0 if it cannot
void physics_unjoin(Physics *physics, PhysicsJoin join); ///< they are not joined any more
bool physics_joined(const Physics *physics, PhysicsJoin join); ///< is it still there, or has it broken?
bool physics_join_ends(const Physics *physics, PhysicsJoin join, Vec2 *from,
    Vec2 *to); ///< where it holds each one, to draw it; false if it is not there
void physics_drive(
    Physics *physics, PhysicsJoin join, float speed); ///< another speed for its motor: see PhysicsJoinSetup

/** Holds a thing by a place, as with a hand: it goes where physics_drag() says, with its weight, and hits what is in the way. */
PhysicsJoin physics_grab(Physics *physics, PhysicsThing thing, Vec2 at);
void physics_drag(
    Physics *physics, PhysicsJoin hand, Vec2 to); ///< where the hand is now; it is let go with physics_unjoin()

/** Draws the shape of everything as it really is, over the drawings of the game: to see why something does not fit. */
void physics_draw(const Physics *physics);
