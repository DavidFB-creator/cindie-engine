/**
 * @file lights.c
 * @brief Lights, and the shadows of what is in their way.
 *
 * All the lights are added on a layer, over the colour of the dark, and what was drawn is multiplied by it. That layer has half the pixels
 * in each direction: light has no fine detail, and in an old graphics card it is a quarter of the work.
 *
 * A shadow is soft because what gives light is not a point: it is looked at from several places of it, and each one gives its part.
 */
#include "draw/lights.h"
#include "graphics/images.h"
#include "rules/sight.h"

/** From how many places of a light it is looked at, if it is not a point. */
#define PLACES 9
/** Side of the image of a light, in pixels. */
#define SPOT_SIDE 128
/** How much gets into what is solid, if it is not said, in design units. */
#define USUAL_INTO 16
/** How much bigger than what is seen the layer is, in design units: its edge is soft, and it cannot be seen. */
#define AROUND 8
/** How much of each half of a torch fades towards its side, from 0 to 1. */
#define SOFT_SIDES .55f
/** How much detail the layer has, of what the screen has. */
#define DETAIL .5f

static Light lights[LIGHTS_MOST]; ///< those of this picture
static int light_count; ///< how many
static SightWall *walls; ///< what gives shadow
static int wall_room; ///< for how many there is memory
static int wall_count; ///< how many
static Color dark_color; ///< what there is without light

/** @brief The image of a light: all of it in the middle, and nothing at its edge, without a step that can be noticed. */
static Image spot(void) {
    static Image made;
    if (!made.texture) {
        static Uint8 pixels[SPOT_SIDE * SPOT_SIDE * 4];
        for (int i = 0; i < SPOT_SIDE * SPOT_SIDE; i++) {
            float x = ((float)(i % SPOT_SIDE) + .5f) / SPOT_SIDE * 2 - 1,
                  y = ((float)(i / SPOT_SIDE) + .5f) / SPOT_SIDE * 2 - 1, left = SDL_max(1 - (x * x + y * y), 0);
            SDL_memset(pixels + 4 * i, (int)(255 * left * left + .5f), 4);
        }
        made = image_from_pixels(pixels, SPOT_SIDE, SPOT_SIDE, false);
    }
    return made;
}

/** @brief Starts again. */
void lights_begin(Color dark) {
    dark_color = dark;
    light_count = wall_count = 0;
}

/** @brief Is there memory for some walls more? */
static bool room_for(int more) {
    if (wall_count + more > wall_room) {
        int room = SDL_max(wall_count + more, 2 * wall_room);
        SightWall *bigger = SDL_realloc(walls, (size_t)room * sizeof *walls);
        if (!bigger) {
            return false;
        }
        walls = bigger;
        wall_room = room;
    }
    return true;
}

/** @brief One more wall. */
static void add_wall(Vec2 a, Vec2 b, bool back) {
    if (room_for(1)) {
        walls[wall_count++] = (SightWall){{a.x, a.y}, {b.x, b.y}, back};
    }
}

/** @brief Something thin. */
void lights_wall(Vec2 a, Vec2 b) {
    add_wall(a, b, false);
}

/** @brief A shape without dents. */
void lights_shape(const Vec2 *points, int count) {
    for (int i = 0; i < count; i++) {
        add_wall(points[i], points[(i + 1) % count], true);
    }
}

/** @brief A box. */
void lights_box(Rect r) {
    lights_shape((Vec2[]){{r.x, r.y}, {r.x + r.w, r.y}, {r.x + r.w, r.y + r.h}, {r.x, r.y + r.h}}, 4);
}

/** @brief A map. */
void lights_map(const TileMap *map) {
    Rect seen = transform_seen(); // and half a screen more: a light that is out can give a shadow that is in
    Rect around = {seen.x - seen.w / 2, seen.y - seen.h / 2, seen.w * 2, seen.h * 2};
    if (!map->cells || map->size <= 0) {
        return;
    }
    // a wall for each side of each tile is more than there can be
    int across = SDL_clamp((int)(around.w / map->size) + 3, 0, map->width + 1),
        down = SDL_clamp((int)(around.h / map->size) + 3, 0, map->height + 1), most = 2 * across * down;
    if (room_for(most)) {
        wall_count +=
            sight_walls(map, around.x, around.y, around.x + around.w, around.y + around.h, walls + wall_count, most);
    }
}

/** @brief A light. */
void lights_add(Light light) {
    Rect seen = transform_seen();
    bool out = light.at.x + light.reach < seen.x || light.at.x - light.reach > seen.x + seen.w ||
               light.at.y + light.reach < seen.y || light.at.y - light.reach > seen.y + seen.h;
    if (light.reach <= 0 || out || light_count == LIGHTS_MOST) {
        return;
    }
    const Color none = {0};
    light.color = !SDL_memcmp(&light.color, &none, sizeof none) ? COLOR_WHITE : light.color;
    light.into = light.into == 0 ? USUAL_INTO : SDL_max(light.into, 0);
    lights[light_count++] = light;
}

/** @brief How much a torch gives in a direction: all of it in the middle, and little by little less towards its sides. */
static float torch(const Light *light, float x, float y) {
    float angle = SDL_atan2f(y, x) - light->angle;
    angle -= 2 * SDL_PI_F * SDL_floorf((angle + SDL_PI_F) / (2 * SDL_PI_F));
    float part = SDL_clamp((1 - SDL_fabsf(angle) / (light->spread / 2)) / SOFT_SIDES, 0, 1);
    return part * part * (3 - 2 * part);
}

/** @brief A light, from all the places that it is looked at. */
static void draw_light(const Light *light, float much) {
    static SightPoint seen[SIGHT_CORNERS];
    static Vec2 edge[SIGHT_CORNERS];
    static float side[SIGHT_CORNERS];
    int places = light->size > 0 ? PLACES : 1;
    for (int i = 0; i < places; i++) {
        // around the middle, each one a bit further and with a turn that never comes to the same place, like the seeds of a sunflower
        float far = light->size * SDL_sqrtf((float)i / PLACES), turn = 2.39996f * (float)i;
        SightFrom from = {light->at.x + far * SDL_cosf(turn), light->at.y + far * SDL_sinf(turn), light->reach,
            light->angle, light->spread, light->into};
        int n = sight_from(&from, walls, wall_count, seen, SIGHT_CORNERS);
        for (int k = 0; k < n; k++) {
            edge[k] = (Vec2){seen[k].x, seen[k].y};
            side[k] = light->spread > 0 ? torch(light, edge[k].x - from.x, edge[k].y - from.y) : 1;
        }
        Rect area = {from.x - light->reach, from.y - light->reach, light->reach * 2, light->reach * 2};
        image_draw_seen(spot(), area, (Vec2){from.x, from.y}, edge, side, n,
            (ImageStyle){.tint = light->color, .opacity = much / (float)places, .light = true});
    }
}

/** @brief All the lights on a layer: over the dark, or only what stays in the air. */
static Image all_lights(Rect seen, bool in_the_air) {
    transform_push();
    transform_scale(DETAIL, DETAIL);
    layer_begin_light(seen.w, seen.h);
    transform_move(-seen.x, -seen.y);
    if (!in_the_air) {
        draw_sharp_rect(seen.x - AROUND, seen.y - AROUND, seen.w + 2 * AROUND, seen.h + 2 * AROUND, dark_color);
    }
    for (int i = 0; i < light_count; i++) {
        float much = in_the_air ? lights[i].glow : 1;
        if (much > 0) {
            draw_light(&lights[i], much);
        }
    }
    Image made = layer_end();
    transform_pop();
    return made;
}

/** @brief Everything gets its light. */
void lights_end(void) {
    Rect seen = transform_seen();
    seen = (Rect){seen.x - AROUND, seen.y - AROUND, seen.w + 2 * AROUND, seen.h + 2 * AROUND};
    image_draw_as(all_lights(seen, false), seen, (ImageStyle){.multiply = true});
    bool glows = false;
    for (int i = 0; i < light_count; i++) {
        glows = glows || lights[i].glow > 0;
    }
    if (glows) { // apart, and not right on the screen, where so little light each time would lose its colour
        image_draw_as(all_lights(seen, true), seen, (ImageStyle){.light = true});
    }
}
