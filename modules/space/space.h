/**
 * @file space.h
 * @brief Scenes in 3D: things with a shape, a sun with its shadows, lamps and fog. What comes out is an Image, as that of a layer.
 *
 * So a game in 3D has the same menus, texts, effects and buttons as the others, and one in 2D can have a piece in 3D in the middle:
 *
 *     tree = mesh_cone(.6f, 1.4f, 7);                                    // in start(): shapes are made only once
 *
 *     space_begin(&view, &light, view_area.w, view_area.h);              // in every picture
 *     space_draw(tree, (SpacePlace){.at = {2, 0, -1}}, (SpaceLook){.color = COLOR_GREEN});
 *     image_draw(space_end(), view_area);
 *
 * It is measured in metres, or in whatever the game wants. x goes to the right, y goes up, and z comes towards whoever looks. Angles are in
 * radians. Colours are those that are seen in the light.
 */
#pragma once
#include "graphics/images.h"
#include <stdbool.h>

/** The most lamps in a scene. The first ones that are said are those that count. */
#define SPACE_LAMPS 8

/** @brief A place, or a direction. */
typedef struct {
    float x; ///< to the right
    float y; ///< up
    float z; ///< towards whoever looks
} Vec3;

/** @brief A corner of a shape. */
typedef struct {
    Vec3 at; ///< where it is
    Vec3 out; ///< which way its surface looks there, with a length of 1
    Vec2 in_image; ///< where it is in the image that covers it, from 0 to 1
    Color color; ///< its own colour, which is multiplied by that of the SpaceLook
} SpaceCorner;

/** @brief A shape, already in the graphics card. It is copied without any cost, like a number. */
typedef struct {
    SDL_GPUBuffer *corners; ///< each three are a triangle; NULL if it could not be made, and then nothing is drawn
    int count; ///< how many corners
    Vec3 middle; ///< of all of it
    float reach; ///< how far it gets from there: what is out of what is seen is not drawn
} Mesh;

/** @brief Where a thing is. With all at 0 it is in the middle of everything, as it was made. */
typedef struct {
    Vec3 at; ///< where
    float turn; ///< around itself, as somebody who looks to one side; from above, to the left
    float tilt; ///< forwards or backwards, after turning
    float roll; ///< to a side, after the other two
    Vec3 size; ///< how many times bigger in each direction; if it is not said, 1
} SpacePlace;

/** @brief What a thing is like. What is not said stays as usual. */
typedef struct {
    Color color; ///< its colour; if it is not said, white. With less opacity, what is behind is seen
    Image image; ///< what covers it, or nothing
    float shine; ///< how polished it is, from 0, as chalk, to 1, as glazed china
    float glow; ///< how much it lights up on its own, without giving light to the rest, from 0 to 1: a window at night
    bool no_shadow; ///< it does not give shadow
} SpaceLook;

/** @brief From where it is looked at. */
typedef struct {
    Vec3 from; ///< where the eye is
    Vec3 to; ///< what is in the middle
    float
        wide; ///< how much is seen from top to bottom, in radians: .6 is a model on a table, and 1.2, somebody who walks. If it is not said, .8
    float near_; ///< nothing nearer than this is seen; if it is not said, .1
    float far_; ///< nor farther than this; if it is not said, 200
} SpaceView;

/** @brief The light of a scene. */
typedef struct {
    Vec3 sun; ///< which way its light goes, such as {-1, -2, -1}; if it is not said, that one
    Color sun_color; ///< its colour; if it is not said, nearly white. Black is a night without a moon
    Color sky; ///< the light that comes from everywhere above; if it is not said, a soft blue
    Color ground; ///< and that comes back from the ground; if it is not said, a soft brown
    float
        shadows; ///< how far from what is looked at there are shadows, such as 12; 0 is without them. The less, the sharper they are
    Color fog; ///< the colour in which what is far gets lost: nearly always that of what is behind
    float fog_from; ///< where it starts
    float fog_to; ///< and where nothing is seen any more; 0 is without fog
} SpaceLight;

// ---------- shapes: in start(), and not in every picture. All of them have their base at 0, and are as wide as they are asked to be

Mesh mesh_box(float wide, float high, float deep); ///< a box
Mesh mesh_ball(float radius,
    int detail); ///< a ball that rests on the ground; with a detail of 8 its faces are seen, and with 24 it is round
Mesh mesh_cylinder(float radius, float high, int sides); ///< a column, a wheel or a coin
Mesh mesh_cone(float radius, float high, int sides); ///< a roof, or a fir
Mesh mesh_ground(float wide, float deep); ///< something flat that looks up
/** A shape that is made by turning a line around: a vase, a bottle, a pawn. x is how far from the middle, and y, how high; from under to over. */
Mesh mesh_turned(const Vec2 *line, int count, int sides);
/** A flat shape with some height, such as a letter or a biscuit: its corners go clockwise seen from above, with x to the right and y towards whoever
 * looks. It can have dents. */
Mesh mesh_raised(const Vec2 *points, int count, float high);
/**
 * @brief A ground with hills.
 * @param wide how wide all of it is
 * @param deep the same, towards the back
 * @param cells in how many squares each side is cut: 60 is a good number
 * @param high how high it is at a place, with 0, 0 in the middle
 * @param color of what colour it is there; NULL for white
 * @return the shape
 */
Mesh mesh_hills(float wide, float deep, int cells, float (*high)(float x, float z), Color (*color)(float x, float z));
Mesh mesh_from(const SpaceCorner *corners,
    int count); ///< any shape: each three corners are a triangle, anticlockwise seen from outside
/** A shape of assets, in the format .obj, which all programs write: `mesh_load("models/tree.obj")`. The colours of its .mtl come with it. */
Mesh mesh_load(const char *name);
void mesh_free(Mesh *mesh); ///< gives its memory back

// ---------- drawing

/**
 * @brief From here to space_end(), a scene.
 * @param view from where
 * @param light with which light; NULL for that of a day
 * @param width how wide it will be seen, in design units
 * @param height the same, downwards
 */
void space_begin(const SpaceView *view, const SpaceLight *light, float width, float height);
void space_draw(Mesh mesh, SpacePlace place,
    SpaceLook look); ///< something in the scene. It does not matter in which order, unless something is seen through
void space_lamp(
    Vec3 at, Color color, float reach); ///< something that gives light around, without shadows: a lantern, a fire
Image space_end(void); ///< the image, which is only good for this picture. Where there was nothing, it is transparent

// ---------- between what is seen and where it is

/** Where a place of the scene is seen, from 0, 0, the top left corner of the image, to width, height: to write a name over somebody. False if it is behind. */
bool space_seen(const SpaceView *view, float width, float height, Vec3 at, Vec2 *out);
/** The other way round: which way one looks through a point of the image, such as the mouse, with a length of 1. It starts at view->from. */
Vec3 space_towards(const SpaceView *view, float width, float height, Vec2 point);
/** Where that look gets to the ground, at a height. False if it does not. */
bool space_on_ground(Vec3 from, Vec3 towards, float height, Vec3 *out);
bool space_hits_ball(
    Vec3 from, Vec3 towards, Vec3 middle, float radius, float *far_); ///< does it go through a ball, and how far is it?

// ---------- places and directions

Vec3 vec3_add(Vec3 a, Vec3 b); ///< the two together
Vec3 vec3_take(Vec3 a, Vec3 b); ///< from b to a
Vec3 vec3_times(Vec3 a, float much); ///< longer or shorter
float vec3_dot(Vec3 a, Vec3 b); ///< how much one goes along the other
Vec3 vec3_cross(Vec3 a, Vec3 b); ///< what is square to both
float vec3_length(Vec3 a); ///< how long it is
Vec3 vec3_unit(Vec3 a); ///< with a length of 1; up, if it had none
