/**
 * @file corner.h
 * @brief The corner of a street, with a shop, drawn with the tools of any style.
 */
#pragma once
#include "graphics/images.h"

/** What has a colour. Each style has its own ones, and they come from a thing that exists: see its page in skills/art-direction. */
enum { SKY, CLOUD, SUN, FAR, NEAR, GROUND, ROAD, WALL, SHADE, MAIN, SECOND, LEAF, DARK, LIGHT, ACCENT, SKIN, ROLES };

/** @brief What a style does apart from its colours. */
typedef enum {
    PLAIN, ///< nothing else
    CUT, ///< each piece is a sheet, with its pale edge and its shadow
    HOLLOW, ///< only the lines, each one of its colour
    TILTED, ///< the whole street leans, as in a poster
} Way;

/** @brief All that changes from one style to another. */
typedef struct {
    const char *name; ///< in assets/lang, and that of its page
    Uint32 color[ROLES]; ///< of each thing
    float line; ///< how thick the outline is, in units, or 0
    Uint32 line_color; ///< its colour
    Uint32 shadow; ///< the colour of what is in the shade
    float shade; ///< how much it covers: 0 is no shadow at all
    Vec2 falls; ///< where shadows go, for each unit of height
    float haze; ///< how much of the sky each plane has, for each step away
    bool bare; ///< only what is needed: no houses behind, no clouds, and hardly anything inside of things
    float solid; ///< 1 if nothing is seen inside of things: silhouettes
    Way way; ///< what else it does
    int finish; ///< which effect of finishes.h goes over all of it, or -1
    float bloom; ///< as in screen_effects
    float grain; ///< the same
    float corners; ///< the same
    bool night; ///< it is drawn as if it were day, and then there are lamps
} Look;

void corner_draw(const Look *look, const char *sign, float time); ///< all of it; sign is what the shop is called
