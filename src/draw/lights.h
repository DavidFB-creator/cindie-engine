/**
 * @file lights.h
 * @brief Lights, and the shadows of what is in their way.
 *
 * It goes over what is already drawn, so it works with any drawing, without preparing it:
 *
 *     camera_begin(&camera);
 *     draw_world();
 *     lights_begin(color_hex(0x20284A));   // how dark it is where no light gets
 *     lights_map(&map);                    // what is solid gives shadow
 *     lights_add((Light){.at = torch, .reach = 260, .color = color_hex(0xFFC070), .size = 10});
 *     lights_end();
 *     camera_end();
 *
 * What shines on its own, such as fire or a sign, is drawn after lights_end().
 */
#pragma once
#include "graphics/gfx.h"
#include "rules/tiles.h"

/** The most lights at once. Those that are out of what is seen do not count. */
#define LIGHTS_MOST 64

/** @brief A light. What is not said stays as usual. */
typedef struct {
    Vec2 at; ///< where it is
    float reach; ///< how far it gets, in design units: there it is already nothing
    Color color; ///< its colour; if it is not said, white. A darker one is a weaker light
    float
        size; ///< how big what gives light is, such as 4 for a candle and 24 for a lamp: the bigger, the softer the shadows. 0 is a sharp edge
    float angle; ///< for a torch, to where, in radians, clockwise; 0 is to the right
    float spread; ///< how wide, in radians: .9 is a torch, and 0, all around
    float
        into; ///< how much gets into what is solid, so that its face is seen; if it is not said, 16. With less than 0, nothing
    float
        glow; ///< how much light stays in the air, from 0 to 1: fog, dust or water. It is seen also where there is nothing
} Light;

void lights_begin(Color
        dark); ///< from here on: the lights and walls of before are forgotten. dark is what everything is multiplied by where there is no light
void lights_map(
    const TileMap *map); ///< what is solid in a map gives shadow; only what is near what is seen is looked at
/** Something smaller gives shadow, such as a crate or a person: all of it gets light, and what is behind does not. It is a shape without
 * dents, with its corners clockwise, or a box. */
void lights_shape(const Vec2 *points, int count);
void lights_box(Rect area); ///< the same, for a box
void lights_wall(Vec2 a, Vec2 b); ///< and so does something thin
void lights_add(Light light); ///< a light
void lights_end(void); ///< everything that has been drawn gets its light
