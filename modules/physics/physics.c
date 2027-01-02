/**
 * @file physics.c
 * @brief Things that fall, hit, roll, hang and break.
 *
 * Box2D goes by equal steps, and pictures do not. It always goes a bit ahead of what is seen, less than a step, and what is drawn is between the
 * last two, in its exact moment: it moves smoothly, and nothing is seen late. That is why where each thing was in the step before is kept.
 */
#include "physics.h"
#include <SDL3/SDL.h>
#include <box2d/box2d.h>
#include <float.h>
#include <string.h>

/** Seconds of a step. */
#define STEP_S (1.f / 60)
/** In how many parts Box2D works out each step: with fewer, towers shake. */
#define PARTS 4
/** Steps in a picture, at most: if the computer cannot keep up, time goes slower instead of stopping. */
#define MOST_STEPS 5
/** What a box of a metre and of the usual weight weighs for Box2D. */
#define USUAL_MASS (PHYSICS_METRE * PHYSICS_METRE)

/** @brief A thing. */
typedef struct {
    b2BodyId body; ///< the one of Box2D
    uint16_t turn; ///< how many have been in this place: so the one before is not taken for this one
    bool here; ///< this place is taken
    int tag; ///< the one of the game
    b2Vec2 before; ///< where it was in the step before
    b2Vec2 now; ///< and where it is
    b2Rot turned_before; ///< the same, how it was turned
    b2Rot turned; ///< and how it is
    b2Vec2 pulled; ///< how much it is being pulled in this picture
    b2Vec2 owed; ///< what that comes to, as a blow, until the next step
} Thing;

/** @brief A join. */
typedef struct {
    b2JointId joint; ///< the one of Box2D
    b2BodyId hand; ///< of physics_grab(): what is moved, and goes with it
    uint16_t turn; ///< as in Thing
    bool here; ///< the same
    bool has_hand; ///< hand is one
    PhysicsJoinKind kind; ///< which one
    b2Vec2 wanted; ///< where the hand has to be
} Join;

/** @brief All of it. */
struct Physics {
    b2WorldId world; ///< the one of Box2D
    b2BodyId ground; ///< what does not move, for what is joined to the world
    Thing *things; ///< all of them
    int thing_count; ///< how many places there are, taken or not
    Join *joins; ///< the same
    int join_count; ///< the same
    PhysicsEvent *events; ///< what has happened in the last update
    int event_count; ///< how many
    int event_room; ///< how many fit
    float ahead; ///< seconds that the last step goes ahead of what is seen
};

// ---------- small things

/** @brief From one kind of place to the other. */
static b2Vec2 in(Vec2 v) {
    return (b2Vec2){v.x, v.y};
}

/** @brief And back. */
static Vec2 out(b2Vec2 v) {
    return (Vec2){v.x, v.y};
}

/** @brief A handle: in which place, from 1, and which turn. */
static uint32_t handle(int place, uint16_t turn) {
    return (uint32_t)turn << 16 | (uint32_t)(place + 1);
}

/** @brief A thing, or NULL if it is not there any more. */
static Thing *thing_of(const Physics *p, PhysicsThing thing) {
    int i = (int)(thing & 0xFFFF) - 1;
    return i >= 0 && i < p->thing_count && p->things[i].here && p->things[i].turn == thing >> 16 ? &p->things[i] : NULL;
}

/** @brief The same with a join, also if it has just gone with one of its things. */
static Join *join_of(const Physics *p, PhysicsJoin join) {
    int i = (int)(join & 0xFFFF) - 1;
    Join *j = i >= 0 && i < p->join_count && p->joins[i].here && p->joins[i].turn == join >> 16 ? &p->joins[i] : NULL;
    return j && b2Joint_IsValid(j->joint) ? j : NULL;
}

/** @brief The thing of a body: 0 for the world itself. */
static PhysicsThing thing_of_body(b2BodyId body) {
    return (PhysicsThing)(uintptr_t)b2Body_GetUserData(body);
}

/** @brief The thing of a shape, or 0 if it has just gone. */
static PhysicsThing thing_of_shape(b2ShapeId shape) {
    return b2Shape_IsValid(shape) ? thing_of_body(b2Shape_GetBody(shape)) : 0;
}

/** @brief All the shapes of a body, to be released with SDL_free(); or NULL. */
static b2ShapeId *shapes_of(b2BodyId body, int *count) {
    int room = b2Body_GetShapeCount(body);
    b2ShapeId *shapes = room ? SDL_malloc((size_t)room * sizeof *shapes) : NULL;
    *count = shapes ? b2Body_GetShapes(body, shapes, room) : 0;
    return shapes;
}

/** @brief All that touches a body now, to be released with SDL_free(); or NULL. */
static b2ContactData *contacts_of(b2BodyId body, int *count) {
    int room = b2Body_GetContactCapacity(body);
    b2ContactData *contacts = room ? SDL_malloc((size_t)room * sizeof *contacts) : NULL;
    *count = contacts ? b2Body_GetContactData(body, contacts, room) : 0;
    return contacts;
}

/** @brief Notes down where a thing is, without any way from before. */
static void settle(Thing *t) {
    t->before = t->now = b2Body_GetPosition(t->body);
    t->turned_before = t->turned = b2Body_GetRotation(t->body);
}

/** @brief How much of the last step has already been seen, from 0 to 1. */
static float part_of(const Physics *p) {
    return SDL_clamp(1 - p->ahead / STEP_S, 0, 1);
}

// ---------- the world

/** @brief An empty world. */
Physics *physics_new(Vec2 gravity) {
    b2SetLengthUnitsPerMeter(PHYSICS_METRE);
    Physics *p = SDL_calloc(1, sizeof *p);
    if (!p) {
        return NULL;
    }
    b2WorldDef world = b2DefaultWorldDef();
    world.gravity = in(gravity);
    world.workerCount = 1; // a game has few things, and threads would take more than they give
    p->world = b2CreateWorld(&world);
    if (!b2World_IsValid(p->world)) { // there are too many already
        SDL_free(p);
        return NULL;
    }
    b2BodyDef ground = b2DefaultBodyDef();
    p->ground = b2CreateBody(p->world, &ground);
    return p;
}

/** @brief All of it goes. */
void physics_free(Physics *p) {
    if (p) {
        b2DestroyWorld(p->world);
        SDL_free(p->things);
        SDL_free(p->joins);
        SDL_free(p->events);
        SDL_free(p);
    }
}

/** @brief Another gravity. What was resting has to notice. */
void physics_gravity(Physics *p, Vec2 gravity) {
    b2World_SetGravity(p->world, in(gravity));
    for (int i = 0; i < p->thing_count; i++) {
        if (p->things[i].here) {
            b2Body_SetAwake(p->things[i].body, true);
        }
    }
}

/** @brief Notes down something that has happened. */
static void note(Physics *p, PhysicsEvent event) {
    if (p->event_count == p->event_room) {
        int room = SDL_max(2 * p->event_room, 32);
        PhysicsEvent *more = SDL_realloc(p->events, (size_t)room * sizeof *more);
        if (!more) {
            return;
        }
        p->events = more;
        p->event_room = room;
    }
    p->events[p->event_count++] = event;
}

/** @brief All that has happened in a step. */
static void read_events(Physics *p) {
    b2ContactEvents touches = b2World_GetContactEvents(p->world);
    for (int i = 0; i < touches.beginCount; i++) {
        note(p, (PhysicsEvent){PHYSICS_STARTS, thing_of_shape(touches.beginEvents[i].shapeIdA),
                    thing_of_shape(touches.beginEvents[i].shapeIdB)});
    }
    for (int i = 0; i < touches.hitCount; i++) {
        const b2ContactHitEvent *hit = &touches.hitEvents[i];
        note(p, (PhysicsEvent){PHYSICS_HITS, thing_of_shape(hit->shapeIdA), thing_of_shape(hit->shapeIdB),
                    out(hit->point), hit->approachSpeed});
    }
    for (int i = 0; i < touches.endCount; i++) {
        note(p, (PhysicsEvent){PHYSICS_ENDS, thing_of_shape(touches.endEvents[i].shapeIdA),
                    thing_of_shape(touches.endEvents[i].shapeIdB)});
    }
    b2SensorEvents ghosts = b2World_GetSensorEvents(p->world);
    for (int i = 0; i < ghosts.beginCount; i++) {
        note(p, (PhysicsEvent){PHYSICS_STARTS, thing_of_shape(ghosts.beginEvents[i].sensorShapeId),
                    thing_of_shape(ghosts.beginEvents[i].visitorShapeId)});
    }
    for (int i = 0; i < ghosts.endCount; i++) {
        note(p, (PhysicsEvent){PHYSICS_ENDS, thing_of_shape(ghosts.endEvents[i].sensorShapeId),
                    thing_of_shape(ghosts.endEvents[i].visitorShapeId)});
    }
}

/** @brief The joins that have been pulled too hard break. */
static void break_joins(Physics *p) {
    b2JointEvents pulled = b2World_GetJointEvents(p->world);
    PhysicsJoin broken[64];
    int count = SDL_min(pulled.count, (int)SDL_arraysize(broken));
    for (int i = 0; i < count; i++) { // first who they are: to break one changes the list
        broken[i] = (PhysicsJoin)(uintptr_t)pulled.jointEvents[i].userData;
    }
    for (int i = 0; i < count; i++) {
        Join *j = join_of(p, broken[i]);
        if (j) {
            note(p, (PhysicsEvent){PHYSICS_BREAKS, thing_of_body(b2Joint_GetBodyA(j->joint)),
                        thing_of_body(b2Joint_GetBodyB(j->joint))});
            physics_unjoin(p, broken[i]);
        }
    }
}

/** @brief One step. */
static void step(Physics *p) {
    for (int i = 0; i < p->join_count; i++) {
        Join *j = &p->joins[i];
        if (j->here && !b2Joint_IsValid(j->joint)) { // what it held has gone
            physics_unjoin(p, handle(i, j->turn));
        } else if (j->here && j->has_hand) {
            b2Body_SetTargetTransform(j->hand, (b2WorldTransform){j->wanted, b2Rot_identity}, STEP_S, true);
        }
    }
    for (int i = 0; i < p->thing_count; i++) {
        Thing *t = &p->things[i];
        if (t->here && (t->owed.x != 0 || t->owed.y != 0)) {
            b2Body_ApplyLinearImpulseToCenter(t->body, b2MulSV(USUAL_MASS, t->owed), true);
            t->owed = b2Vec2_zero;
        }
    }
    b2World_Step(p->world, STEP_S, PARTS);
    for (int i = 0; i < p->thing_count; i++) {
        Thing *t = &p->things[i];
        if (t->here) {
            t->before = t->now;
            t->turned_before = t->turned;
            t->now = b2Body_GetPosition(t->body);
            t->turned = b2Body_GetRotation(t->body);
        }
    }
    read_events(p);
    break_joins(p);
}

/** @brief Time goes by. */
void physics_update(Physics *p, float dt) {
    p->event_count = 0;
    dt = SDL_clamp(dt, 0, MOST_STEPS * STEP_S);
    for (int i = 0; i < p->thing_count;
        i++) { // a pull is asked for in each picture, and there are not always as many as steps
        Thing *t = &p->things[i];
        t->owed = b2MulAdd(t->owed, dt, t->pulled);
        t->pulled = b2Vec2_zero;
    }
    p->ahead -= dt;
    while (p->ahead < -1e-5f) { // a picture of a sixtieth has to be a whole step, though a float is never exact
        step(p);
        p->ahead += STEP_S;
    }
}

/** @brief What has happened. */
int physics_events(const Physics *p, const PhysicsEvent **events) {
    *events = p->events;
    return p->event_count;
}

// ---------- things

/** @brief How the surface of a thing is. */
static b2ShapeDef surface_of(const PhysicsSetup *s) {
    b2ShapeDef def = b2DefaultShapeDef();
    def.density = s->weight > 0 ? s->weight : 1;
    def.material.friction = s->grip == 0 ? .6f : SDL_max(s->grip, 0);
    def.material.restitution = SDL_clamp(s->bounce, 0, 1);
    def.material.rollingResistance = SDL_max(s->rolls, 0);
    def.isSensor = s->ghost;
    def.enableSensorEvents = true;
    def.enableContactEvents = def.enableHitEvents = !s->ghost;
    def.filter.categoryBits = 1ull << SDL_clamp(s->layer, 0, 31);
    def.filter.maskBits = ~(uint64_t)s->ignores;
    return def;
}

/** @brief Puts a shape on a body. False if it is not good. */
static bool add_shape(b2BodyId body, const PhysicsSetup *s, Vec2 at, float angle) {
    b2ShapeDef def = surface_of(s);
    b2Rot turned = b2MakeRot(angle);
    const float least = .5f; // Box2D does not know what to do with something thinner
    if (s->points) {
        b2Vec2 points[PHYSICS_CORNERS];
        int count = SDL_clamp(s->count, 0, PHYSICS_CORNERS);
        for (int i = 0; i < count; i++) {
            points[i] = in(s->points[i]);
        }
        b2Hull hull = b2ComputeHull(points, count);
        if (hull.count < 3) {
            return false;
        }
        b2Polygon shape = b2MakeOffsetRoundedPolygon(&hull, in(at), turned, SDL_max(s->radius, 0));
        return B2_IS_NON_NULL(b2CreatePolygonShape(body, &def, &shape));
    }
    if (s->size.x <= 0 || s->size.y <= 0) {
        b2Circle circle = {in(at), s->radius};
        return s->radius >= least && B2_IS_NON_NULL(b2CreateCircleShape(body, &def, &circle));
    }
    if (s->size.x < 2 * least || s->size.y < 2 * least) {
        return false;
    }
    float half_w = s->size.x / 2, half_h = s->size.y / 2,
          radius = SDL_clamp(s->radius, 0, SDL_min(half_w, half_h) - least);
    b2Polygon box = b2MakeOffsetRoundedBox(half_w - radius, half_h - radius, in(at), turned, radius);
    return B2_IS_NON_NULL(b2CreatePolygonShape(body, &def, &box));
}

/**
 * @brief Looks for a free place in a list, and makes it twice as long if there is none, never with fewer than `least`.
 *
 * `here` is where each one says if it is taken. It gives the list, which may have moved, and in `place` which one is free: -1 if there is no memory.
 */
static void *with_place(void *list, int *count, size_t each, size_t here, int least, int *place) {
    for (*place = 0; *place < *count; ++*place) {
        if (!*(const bool *)((const Uint8 *)list + (size_t)*place * each + here)) {
            return list;
        }
    }
    int more = SDL_min(SDL_max(2 * *count, least), 0xFFFE);
    Uint8 *longer = more > *count ? SDL_realloc(list, (size_t)more * each) : NULL;
    if (!longer) {
        *place = -1;
        return list;
    }
    SDL_memset(longer + (size_t)*count * each, 0, (size_t)(more - *count) * each);
    *count = more;
    return longer;
}

/** @brief A free place for a thing, or -1 if there is no memory. */
static int free_thing(Physics *p) {
    int place;
    p->things = with_place(p->things, &p->thing_count, sizeof(Thing), offsetof(Thing, here), 64, &place);
    return place;
}

/** @brief A body without any shape yet, in its place. */
static PhysicsThing add_body(Physics *p, const PhysicsSetup *s) {
    static const b2BodyType KINDS[] = {b2_dynamicBody, b2_staticBody, b2_kinematicBody};
    int place = free_thing(p);
    if (place < 0) {
        return 0;
    }
    Thing *t = &p->things[place];
    PhysicsThing thing = handle(place, ++t->turn);
    b2BodyDef def = b2DefaultBodyDef();
    def.type = KINDS[SDL_clamp((int)s->kind, 0, 2)];
    def.position = in(s->at);
    def.rotation = b2MakeRot(s->angle);
    def.linearDamping = def.angularDamping = SDL_max(s->drag, 0);
    def.gravityScale = s->floats ? 0.f : 1.f;
    def.motionLocks.angularZ = s->upright;
    def.isBullet = s->fast;
    def.userData = (void *)(uintptr_t)thing;
    t->body = b2CreateBody(p->world, &def);
    t->here = true;
    t->pulled = t->owed = b2Vec2_zero;
    t->tag = s->tag;
    settle(t);
    return thing;
}

/** @brief A new thing. */
PhysicsThing physics_add(Physics *p, const PhysicsSetup *s) {
    PhysicsThing thing = add_body(p, s);
    if (thing && !add_shape(thing_of(p, thing)->body, s, (Vec2){0, 0}, 0)) {
        SDL_Log("a thing has no good shape: it needs a size, a radius or at least three points");
        physics_remove(p, thing);
        return 0;
    }
    return thing;
}

/** @brief Another piece of it. */
bool physics_add_piece(Physics *p, PhysicsThing thing, const PhysicsSetup *piece) {
    Thing *t = thing_of(p, thing);
    return t && add_shape(t->body, piece, piece->at, piece->angle);
}

/** @brief A thing goes. */
void physics_remove(Physics *p, PhysicsThing thing) {
    Thing *t = thing_of(p, thing);
    if (t) {
        b2DestroyBody(t->body);
        t->here = false;
    }
}

/** @brief Is it there? */
bool physics_here(const Physics *p, PhysicsThing thing) {
    return thing_of(p, thing) != NULL;
}

/** @brief Where it is, in this exact moment. */
Vec2 physics_at(const Physics *p, PhysicsThing thing) {
    const Thing *t = thing_of(p, thing);
    return t ? out(b2Lerp(t->before, t->now, part_of(p))) : (Vec2){0, 0};
}

/** @brief How it is turned. */
float physics_angle(const Physics *p, PhysicsThing thing) {
    const Thing *t = thing_of(p, thing);
    return t ? b2Rot_GetAngle(b2NLerp(t->turned_before, t->turned, part_of(p))) : 0;
}

/** @brief A point of it. */
Vec2 physics_point(const Physics *p, PhysicsThing thing, Vec2 from_middle) {
    Vec2 at = physics_at(p, thing);
    float angle = physics_angle(p, thing), c = SDL_cosf(angle), s = SDL_sinf(angle);
    return (Vec2){at.x + from_middle.x * c - from_middle.y * s, at.y + from_middle.x * s + from_middle.y * c};
}

/** @brief How fast it goes. */
Vec2 physics_speed(const Physics *p, PhysicsThing thing) {
    const Thing *t = thing_of(p, thing);
    return t ? out(b2Body_GetLinearVelocity(t->body)) : (Vec2){0, 0};
}

/** @brief How fast it turns. */
float physics_turning(const Physics *p, PhysicsThing thing) {
    const Thing *t = thing_of(p, thing);
    return t ? b2Body_GetAngularVelocity(t->body) : 0;
}

/** @brief The number of the game. */
int physics_tag(const Physics *p, PhysicsThing thing) {
    const Thing *t = thing_of(p, thing);
    return t ? t->tag : 0;
}

/** @brief How much it weighs. */
float physics_weight(const Physics *p, PhysicsThing thing) {
    const Thing *t = thing_of(p, thing);
    return t ? b2Body_GetMass(t->body) / USUAL_MASS : 0;
}

/** @brief Has it stopped? */
bool physics_resting(const Physics *p, PhysicsThing thing) {
    const Thing *t = thing_of(p, thing);
    return !t || !b2Body_IsAwake(t->body);
}

/** @brief Other layers that it goes through. */
void physics_ignores(Physics *p, PhysicsThing thing, uint32_t layers) {
    Thing *t = thing_of(p, thing);
    int count = 0;
    b2ShapeId *shapes = t ? shapes_of(t->body, &count) : NULL;
    for (int i = 0; i < count; i++) {
        b2Filter filter = b2Shape_GetFilter(shapes[i]);
        filter.maskBits = ~(uint64_t)layers;
        b2Shape_SetFilter(shapes[i], filter);
    }
    SDL_free(shapes);
}

/** @brief Somewhere else. */
void physics_place(Physics *p, PhysicsThing thing, Vec2 at, float angle) {
    Thing *t = thing_of(p, thing);
    if (t) {
        int count = 0;
        b2ContactData *contacts = contacts_of(t->body, &count);
        for (int i = 0; i < count; i++) { // what was resting on it does not stay asleep in the air
            b2Body_SetAwake(b2Shape_GetBody(contacts[i].shapeIdA), true);
            b2Body_SetAwake(b2Shape_GetBody(contacts[i].shapeIdB), true);
        }
        SDL_free(contacts);
        b2Body_SetTransform(t->body, in(at), b2MakeRot(angle));
        b2Body_SetLinearVelocity(t->body, b2Vec2_zero);
        b2Body_SetAngularVelocity(t->body, 0);
        b2Body_SetAwake(t->body, true);
        settle(t); // or it would be seen crossing the screen
    }
}

/** @brief Another speed. */
void physics_go(Physics *p, PhysicsThing thing, Vec2 speed) {
    Thing *t = thing_of(p, thing);
    if (t) {
        b2Body_SetLinearVelocity(t->body, in(speed));
    }
}

/** @brief It turns. */
void physics_turn(Physics *p, PhysicsThing thing, float speed) {
    Thing *t = thing_of(p, thing);
    if (t) {
        b2Body_SetAngularVelocity(t->body, speed);
    }
}

/** @brief A blow. */
void physics_push(Physics *physics, PhysicsThing thing, Vec2 push, Vec2 at) {
    Thing *t = thing_of(physics, thing);
    if (t) {
        b2Body_ApplyLinearImpulse(t->body, b2MulSV(USUAL_MASS, in(push)), in(at), true);
    }
}

/** @brief Little by little. */
void physics_pull(Physics *p, PhysicsThing thing, Vec2 force) {
    Thing *t = thing_of(p, thing);
    if (t) {
        t->pulled = b2Add(t->pulled, in(force));
    }
}

/** @brief An explosion. It pushes each thing from its nearest point, so what is big and near also turns. */
void physics_blast(Physics *p, Vec2 at, float reach, float push) {
    for (int i = 0; i < p->thing_count && reach > 0; i++) {
        Thing *t = &p->things[i];
        if (!t->here || b2Body_GetType(t->body) != b2_dynamicBody) {
            continue;
        }
        int count = 0;
        b2ShapeId *shapes = shapes_of(t->body, &count);
        b2Vec2 near_ = b2Vec2_zero, way = b2Sub(b2Body_GetWorldCenter(t->body), in(at));
        float far = FLT_MAX;
        for (int k = 0; k < count; k++) { // of all its pieces, the nearest one
            b2Vec2 point = b2Shape_GetClosestPoint(shapes[k], in(at));
            if (b2Distance(point, in(at)) < far) {
                far = b2Distance(point, in(at));
                near_ = point;
            }
        }
        SDL_free(shapes);
        if (far < reach && b2Length(way) > .01f) {
            Vec2 blow = out(b2MulSV(push * (1 - far / reach), b2Normalize(way)));
            physics_push(p, handle(i, t->turn), blow, out(near_));
        }
    }
}

// ---------- maps

/** @brief Is a tile solid? */
static bool solid(const TileMap *map, int column, int row) {
    return tiles_kind(map, column, row) == TILE_SOLID;
}

/** @brief The four edges of a tile, by the way that they go round it: the top one to the right, the right one down, and so on. */
enum { TOP, RIGHT, LOW, LEFT };

/** @brief Does a tile have an edge there? */
static bool has_edge(const TileMap *map, int column, int row, int side) {
    static const int BESIDE[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    return solid(map, column, row) && !solid(map, column + BESIDE[side][0], row + BESIDE[side][1]);
}

/** @brief The next edge of an outline. Of two that touch by a corner, it stays with the same one. */
static void follow(const TileMap *map, int *column, int *row, int *side) {
    static const int AHEAD[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}},
                     BESIDE[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    int ahead_x = *column + AHEAD[*side][0], ahead_y = *row + AHEAD[*side][1], corner_x = ahead_x + BESIDE[*side][0],
        corner_y = ahead_y + BESIDE[*side][1];
    if (!solid(map, ahead_x, ahead_y)) { // the corner of this tile
        *side = (*side + 1) % 4;
    } else if (solid(map, corner_x, corner_y)) { // a wall in front
        *column = corner_x;
        *row = corner_y;
        *side = (*side + 3) % 4;
    } else {
        *column = ahead_x;
        *row = ahead_y;
    }
}

/** @brief Where an edge starts. */
static b2Vec2 start_of(const TileMap *map, int column, int row, int side) {
    return (b2Vec2){(float)(column + (side == RIGHT || side == LOW)) * map->size,
        (float)(row + (side == LOW || side == LEFT)) * map->size};
}

/** @brief A line that is only solid from one side, with what goes before and after it. */
static void add_line(b2BodyId body, const b2Vec2 *points, int count, bool loop, float grip, float size) {
    b2ChainDef def = b2DefaultChainDef();
    b2SurfaceMaterial material = b2DefaultSurfaceMaterial();
    material.friction = SDL_max(grip, 0); // with less than nothing, Box2D does not take the line
    def.points = points;
    def.pointCount = count;
    def.isLoop = loop;
    def.ghost1 = (b2Vec2){points[0].x - size, points[0].y};
    def.ghost2 = (b2Vec2){points[count - 1].x + size, points[count - 1].y};
    def.materials = &material;
    def.materialCount = 1;
    def.enableSensorEvents = true;
    b2CreateChain(body, &def);
}

/** @brief Goes round a group of tiles, from an edge of it, and adds it as a line that closes. */
static void add_outline(b2BodyId body, const TileMap *map, int column, int row, int side, uint8_t *seen, float grip) {
    b2Vec2 *points = NULL;
    int count = 0, room = 0, c = column, r = row, s = side, before = -1;
    bool whole = true;
    do {
        seen[(size_t)r * (size_t)map->width + (size_t)c] |= (uint8_t)(1 << s);
        if (s != before && whole) { // only where it turns: what is straight is a single line, without joins to trip on
            if (count == room) {
                room = room ? 2 * room : 64;
                b2Vec2 *more = SDL_realloc(points, (size_t)room * sizeof *points);
                whole = more != NULL;
                points = more ? more : points;
            }
            if (whole) {
                points[count++] = start_of(map, c, r, s);
            }
        }
        before = s;
        follow(map, &c, &r, &s);
    } while (c != column || r != row || s != side);
    if (count >= 4 && whole) {
        add_line(body, points, count, true, grip, map->size);
    } else {
        SDL_Log("there is no memory for a group of tiles of the map: nothing stops there");
    }
    SDL_free(points);
}

/** @brief All that is solid in a map. */
PhysicsThing physics_add_map(Physics *p, const TileMap *map, float grip) {
    uint8_t *seen = map->cells ? SDL_calloc((size_t)map->width * (size_t)map->height, 1) : NULL;
    PhysicsThing thing = seen ? add_body(p, &(PhysicsSetup){.kind = PHYSICS_STILL}) : 0;
    for (int row = 0; thing && row < map->height; row++) {
        for (int column = 0; column < map->width; column++) {
            b2BodyId body = thing_of(p, thing)->body;
            for (int side = 0; side < 4; side++) {
                if (has_edge(map, column, row, side) &&
                    !(seen[(size_t)row * (size_t)map->width + (size_t)column] & 1 << side)) {
                    // it starts where it turns, so that there is no corner in the middle of what is straight
                    int c = column, r = row, s = side;
                    do {
                        follow(map, &c, &r, &s);
                    } while (s == side && (c != column || r != row));
                    add_outline(body, map, c, r, s, seen, grip);
                }
            }
            if (tiles_kind(map, column, row) == TILE_LEDGE && tiles_kind(map, column - 1, row) != TILE_LEDGE) {
                int end = column;
                while (tiles_kind(map, end, row) == TILE_LEDGE) {
                    end++;
                }
                // four points at least: the ones in the middle are only there because Box2D asks for them
                float left = (float)column * map->size, wide = (float)(end - column) * map->size,
                      y = (float)row * map->size;
                add_line(body, (b2Vec2[]){{left, y}, {left + wide / 3, y}, {left + wide * 2 / 3, y}, {left + wide, y}},
                    4, false, grip, map->size);
            }
        }
    }
    SDL_free(seen);
    return thing;
}

/** @brief The ground. */
PhysicsThing physics_add_ground(Physics *p, const Vec2 *points, int count, float grip) {
    b2Vec2 *all = count > 1 ? SDL_malloc((size_t)count * sizeof *all) : NULL;
    PhysicsThing thing = all ? add_body(p, &(PhysicsSetup){.kind = PHYSICS_STILL}) : 0;
    for (int i = 0; all && i < count; i++) {
        all[i] = in(points[i]);
    }
    if (thing) {
        add_line(thing_of(p, thing)->body, all, count, false, grip, PHYSICS_METRE);
    }
    SDL_free(all);
    return thing;
}

// ---------- what is there

/** @brief Who touches a thing now: calls back with each one, and with which way it is pushed. */
typedef bool (*Touching)(PhysicsThing other, b2Vec2 push, const void *with);

/** @brief Is there any contact of which that is true? */
static bool any_contact(const Physics *p, PhysicsThing thing, Touching is, const void *with) {
    const Thing *t = thing_of(p, thing);
    int count = 0;
    bool found = false;
    b2ContactData *contacts = t ? contacts_of(t->body, &count) : NULL;
    for (int i = 0; i < count && !found; i++) {
        PhysicsThing a = thing_of_shape(contacts[i].shapeIdA), b = thing_of_shape(contacts[i].shapeIdB);
        b2Vec2 normal = contacts[i].manifold.normal; // from the first one to the second one
        found =
            contacts[i].manifold.pointCount > 0 && is(a == thing ? b : a, a == thing ? b2Neg(normal) : normal, with);
    }
    SDL_free(contacts);
    return found;
}

/** @brief Is it this one? */
static bool is_other(PhysicsThing other, b2Vec2 push, const void *with) {
    (void)push;
    return other == *(const PhysicsThing *)with;
}

/** @brief Does it hold it up? */
static bool holds_up(PhysicsThing other, b2Vec2 push, const void *with) {
    (void)other;
    return b2Dot(push, *(const b2Vec2 *)with) < -.5f; // up to sixty degrees
}

/** @brief Are they touching? */
bool physics_touch(const Physics *p, PhysicsThing one, PhysicsThing other) {
    return any_contact(p, one, is_other, &other);
}

/** @brief Is it on something? */
bool physics_on_floor(const Physics *p, PhysicsThing thing) {
    b2Vec2 down = b2Normalize(b2World_GetGravity(p->world));
    return any_contact(p, thing, holds_up, &down);
}

/** @brief What is being looked for in a place. */
typedef struct {
    b2Vec2 at; ///< where
    PhysicsThing found; ///< the best one until now
    bool moves; ///< that one is not still
} Search;

/** @brief Something that is near that place. */
static bool consider(b2ShapeId shape, void *context) {
    Search *s = context;
    b2BodyId body = b2Shape_GetBody(shape);
    bool moves = b2Body_GetType(body) == b2_dynamicBody;
    if (thing_of_body(body) && !b2Shape_IsSensor(shape) && (!s->found || (moves && !s->moves)) &&
        b2Shape_TestPoint(shape, s->at)) {
        s->found = thing_of_body(body);
        s->moves = moves;
    }
    return !s->moves;
}

/** @brief What there is in a place. */
PhysicsThing physics_find(const Physics *p, Vec2 at) {
    Search s = {.at = in(at)};
    b2AABB box = {{at.x - 1, at.y - 1}, {at.x + 1, at.y + 1}};
    b2World_OverlapAABB(p->world, b2Pos_zero, box, b2DefaultQueryFilter(), consider, &s);
    return s.found;
}

/** @brief Something that is on the way. Ghosts do not count, nor does the one that one looks from inside of. */
static float see(b2ShapeId shape, b2Vec2 point, b2Vec2 normal, float part, void *context) {
    if (b2Shape_IsSensor(shape) || part <= 0) {
        return -1; // as if it were not there
    }
    *(PhysicsSeen *)context = (PhysicsSeen){thing_of_shape(shape), out(point), out(normal)};
    return part; // from now on, only what is nearer
}

/** @brief What is found first. */
PhysicsSeen physics_look(const Physics *p, Vec2 from, Vec2 to) {
    PhysicsSeen seen = {0};
    b2World_CastRay(p->world, in(from), b2Sub(in(to), in(from)), b2DefaultQueryFilter(), see, &seen);
    return seen;
}

// ---------- joins

/** @brief A free place for a join, or -1. */
static int free_join(Physics *p) {
    int place;
    p->joins = with_place(p->joins, &p->join_count, sizeof(Join), offsetof(Join, here), 32, &place);
    return place;
}

/** @brief What all the joins have: who, where, and when they break. */
static void base_of(
    b2JointDef *base, const PhysicsJoinSetup *s, b2BodyId one, b2BodyId other, Vec2 from, Vec2 to, PhysicsJoin join) {
    base->bodyIdA = one;
    base->bodyIdB = other;
    base->localFrameA.p = b2Body_GetLocalPoint(one, in(from));
    base->localFrameB.p = b2Body_GetLocalPoint(other, in(to));
    // both start being turned the same, however each one is: what it turns is counted from now
    base->localFrameA.q = b2InvMulRot(b2Body_GetRotation(one), b2Rot_identity);
    base->localFrameB.q = b2InvMulRot(b2Body_GetRotation(other), b2Rot_identity);
    base->collideConnected = s->touch;
    base->userData = (void *)(uintptr_t)join;
    if (s->breaks > 0) {
        base->forceThreshold = s->breaks * USUAL_MASS;
    }
}

/** @brief A hinge, a wheel, a rope, a rod or glue. */
static b2JointId make_joint(Physics *p, const PhysicsJoinSetup *s, b2BodyId one, b2BodyId other, PhysicsJoin join) {
    const float calm = s->calm > 0 ? s->calm : .7f,
                strength = s->strength * USUAL_MASS * PHYSICS_METRE * PHYSICS_METRE * 40;
    if (s->kind == JOIN_WHEEL) {
        b2WheelJointDef def = b2DefaultWheelJointDef();
        base_of(&def.base, s, one, other, s->at, s->at, join);
        def.base.localFrameA.q = b2MakeRot(SDL_PI_F / 2); // it goes up and down, as the vehicle is
        def.enableSpring = true;
        def.hertz = s->spring > 0 ? s->spring : 4;
        def.dampingRatio = calm;
        def.enableMotor = s->strength > 0;
        def.motorSpeed = s->speed;
        def.maxMotorTorque = strength;
        return b2CreateWheelJoint(p->world, &def);
    }
    if (s->kind == JOIN_ROPE || s->kind == JOIN_ROD) {
        b2DistanceJointDef def = b2DefaultDistanceJointDef();
        base_of(&def.base, s, one, other, s->from, s->to, join);
        def.length = SDL_max(s->length > 0 ? s->length : b2Distance(in(s->from), in(s->to)), 1);
        def.enableSpring =
            s->kind == JOIN_ROPE || s->spring > 0; // a rope is a spring that does nothing, and that does not get longer
        def.hertz = s->kind == JOIN_ROPE ? 0 : s->spring;
        def.dampingRatio = s->kind == JOIN_ROPE ? 0 : calm;
        def.enableLimit = s->kind == JOIN_ROPE;
        def.minLength = 0;
        def.maxLength = def.length;
        return b2CreateDistanceJoint(p->world, &def);
    }
    if (s->kind == JOIN_GLUE) {
        b2WeldJointDef def = b2DefaultWeldJointDef();
        base_of(&def.base, s, one, other, s->at, s->at, join);
        def.linearHertz = def.angularHertz = s->spring;
        def.linearDampingRatio = def.angularDampingRatio = calm;
        return b2CreateWeldJoint(p->world, &def);
    }
    b2RevoluteJointDef def = b2DefaultRevoluteJointDef();
    base_of(&def.base, s, one, other, s->at, s->at, join);
    def.enableSpring = s->spring > 0;
    def.hertz = s->spring;
    def.dampingRatio = calm;
    def.enableLimit = s->low < s->high;
    def.lowerAngle = SDL_max(s->low, -.99f * SDL_PI_F);
    def.upperAngle = SDL_min(s->high, .99f * SDL_PI_F);
    def.enableMotor = s->strength > 0;
    def.motorSpeed = s->speed;
    def.maxMotorTorque = strength;
    return b2CreateRevoluteJoint(p->world, &def);
}

/** @brief Joins two things. */
PhysicsJoin physics_join(Physics *p, const PhysicsJoinSetup *s) {
    const Thing *one = thing_of(p, s->one), *other = thing_of(p, s->other);
    if ((s->one && !one) || (s->other && !other) || s->one == s->other) {
        return 0;
    }
    int place = free_join(p);
    if (place < 0) {
        return 0;
    }
    Join *j = &p->joins[place];
    *j = (Join){.turn = (uint16_t)(j->turn + 1), .here = true, .kind = s->kind};
    PhysicsJoin join = handle(place, j->turn);
    j->joint = make_joint(p, s, one ? one->body : p->ground, other ? other->body : p->ground, join);
    return join;
}

/** @brief They are not joined any more. */
void physics_unjoin(Physics *p, PhysicsJoin join) {
    int i = (int)(join & 0xFFFF) - 1;
    if (i < 0 || i >= p->join_count || !p->joins[i].here || p->joins[i].turn != join >> 16) {
        return;
    }
    Join *j = &p->joins[i];
    if (b2Joint_IsValid(j->joint)) {
        b2Joint_WakeBodies(j->joint); // what it held has to fall
        b2DestroyJoint(j->joint);
    }
    if (j->has_hand) {
        b2DestroyBody(j->hand);
    }
    j->here = false;
}

/** @brief Is it still there? */
bool physics_joined(const Physics *p, PhysicsJoin join) {
    return join_of(p, join) != NULL;
}

/** @brief One of its ends, in this exact moment. */
static Vec2 end_of(const Physics *p, b2BodyId body, b2Vec2 local) {
    PhysicsThing thing = thing_of_body(body);
    return thing ? physics_point(p, thing, out(local)) : out(b2Body_GetWorldPoint(body, local));
}

/** @brief Where it holds each one. */
bool physics_join_ends(const Physics *p, PhysicsJoin join, Vec2 *from, Vec2 *to) {
    const Join *j = join_of(p, join);
    if (j) {
        *from = end_of(p, b2Joint_GetBodyA(j->joint), b2Joint_GetLocalFrameA(j->joint).p);
        *to = end_of(p, b2Joint_GetBodyB(j->joint), b2Joint_GetLocalFrameB(j->joint).p);
    }
    return j != NULL;
}

/** @brief Another speed for its motor. */
void physics_drive(Physics *p, PhysicsJoin join, float speed) {
    const Join *j = join_of(p, join);
    if (j && j->kind == JOIN_WHEEL) {
        b2WheelJoint_SetTargetMotorSpeed(j->joint, speed);
        b2Joint_WakeBodies(j->joint);
    } else if (j && j->kind == JOIN_HINGE) {
        b2RevoluteJoint_SetTargetMotorSpeed(j->joint, speed);
        b2Joint_WakeBodies(j->joint);
    }
}

/** @brief Holds a thing by a place. */
PhysicsJoin physics_grab(Physics *p, PhysicsThing thing, Vec2 at) {
    const Thing *t = thing_of(p, thing);
    int place = t && b2Body_GetType(t->body) == b2_dynamicBody ? free_join(p) : -1;
    if (place < 0) {
        return 0;
    }
    b2BodyDef hand = b2DefaultBodyDef();
    hand.type = b2_kinematicBody;
    hand.position = in(at);
    hand.enableSleep = false;
    Join *j = &p->joins[place];
    *j = (Join){.turn = (uint16_t)(j->turn + 1),
        .here = true,
        .has_hand = true,
        .hand = b2CreateBody(p->world, &hand),
        .kind = JOIN_GLUE,
        .wanted = in(at)};
    PhysicsJoin join = handle(place, j->turn);
    b2MotorJointDef def = b2DefaultMotorJointDef();
    def.base.bodyIdA = j->hand;
    def.base.bodyIdB = t->body;
    def.base.localFrameB.p = b2Body_GetLocalPoint(t->body, in(at));
    def.base.userData = (void *)(uintptr_t)join;
    float weight = b2Body_GetMass(t->body) * 1200, inertia = b2Body_GetRotationalInertia(t->body);
    def.linearHertz = 6;
    def.linearDampingRatio = 1;
    def.maxSpringForce = 12 * weight; // it can lift it with something on top, but not go through a wall
    def.maxVelocityTorque =
        .25f * SDL_sqrtf(inertia / SDL_max(b2Body_GetMass(t->body), 1)) * weight; // or it would swing for ever
    j->joint = b2CreateMotorJoint(p->world, &def);
    b2Body_SetAwake(t->body, true);
    return join;
}

/** @brief Where the hand is now. */
void physics_drag(Physics *p, PhysicsJoin hand, Vec2 to) {
    Join *j = join_of(p, hand);
    if (j && j->has_hand) {
        j->wanted = in(to);
    }
}

// ---------- to see it

/** @brief Draws a shape, in the place of its thing. */
static void draw_shape_of(const Physics *p, PhysicsThing thing, b2ShapeId shape, Color color) {
    const float thick = 2;
    b2ShapeType type = b2Shape_GetType(shape);
    if (type == b2_circleShape) {
        b2Circle c = b2Shape_GetCircle(shape);
        Vec2 at = physics_point(p, thing, out(c.center)),
             edge = physics_point(p, thing, (Vec2){c.center.x + c.radius, c.center.y});
        draw_ring(at.x, at.y, c.radius - thick / 2, thick, color);
        draw_line(at.x, at.y, edge.x, edge.y, thick, color);
    } else if (type == b2_polygonShape) {
        b2Polygon shown = b2Shape_GetPolygon(shape);
        Vec2 points[PHYSICS_CORNERS + 1];
        for (int i = 0; i < shown.count; i++) { // its corners, with what makes them round
            b2Vec2 out_ = b2Add(shown.normals[(i + shown.count - 1) % shown.count], shown.normals[i]);
            float far = shown.radius * 2 / SDL_max(b2Dot(out_, out_), .1f);
            points[i] = physics_point(p, thing, out(b2MulAdd(shown.vertices[i], far, out_)));
        }
        points[shown.count] = points[0];
        draw_stroke(points, shown.count + 1, thick, color);
    } else if (type == b2_chainSegmentShape) {
        b2ChainSegment line = b2Shape_GetChainSegment(shape);
        Vec2 a = physics_point(p, thing, out(line.segment.point1)),
             b = physics_point(p, thing, out(line.segment.point2));
        draw_line(a.x, a.y, b.x, b.y, thick, color);
    }
}

/** @brief Draws all of it. */
void physics_draw(const Physics *p) {
    for (int i = 0; i < p->thing_count; i++) {
        const Thing *t = &p->things[i];
        b2ShapeId shapes[64];
        int count = 0;
        b2ShapeId *all = shapes;
        if (t->here) {
            count = b2Body_GetShapeCount(t->body);
            all = count > (int)SDL_arraysize(shapes) ? SDL_malloc((size_t)count * sizeof *all) : shapes;
            count = all ? b2Body_GetShapes(t->body, all, count) : 0;
        }
        for (int k = 0; k < count; k++) {
            Color color = b2Shape_IsSensor(all[k])                    ? COLOR_YELLOW
                          : b2Body_GetType(t->body) != b2_dynamicBody ? COLOR_GREEN
                          : b2Body_IsAwake(t->body)                   ? COLOR_PINK
                                                                      : COLOR_BLUE;
            draw_shape_of(p, handle(i, t->turn), all[k], color);
        }
        if (all != shapes) {
            SDL_free(all);
        }
    }
    for (int i = 0; i < p->join_count; i++) {
        Vec2 from, to;
        if (p->joins[i].here && physics_join_ends(p, handle(i, p->joins[i].turn), &from, &to)) {
            draw_line(from.x, from.y, to.x, to.y, 2, COLOR_ORANGE);
            draw_circle(to.x, to.y, 4, COLOR_ORANGE);
        }
    }
}
