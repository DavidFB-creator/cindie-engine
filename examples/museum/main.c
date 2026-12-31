/**
 * @file main.c
 * @brief A museum at night, to try the lights: a torch that whoever plays points, the moon through a skylight, a lamp that is failing and
 * an alarm. All the drawings are shapes, without knowing anything of light: it comes after them.
 */
#include "base/settings.h"
#include "base/text.h"
#include "base/window.h"
#include "draw/camera.h"
#include "draw/lights.h"
#include "draw/prompts.h"
#include "draw/tile_set.h"
#include "draw/ui.h"
#include "run/door.h"
#include "run/engine.h"

/** Side of a tile, in design units. */
#define TILE 64.f
/** How fast the guard walks, in units a second. */
#define WALK 230.f
/** Half of how wide the guard is. */
#define HALF 17.f

/** @brief The sounds, in the order of SOUNDS. */
enum { S_HUM, S_ALARM, S_STEP };

/** Their files. */
static const SoundFile SOUNDS[] = {{"hum"}, {"alarm"}, {"step", .takes = 3, .vary = .1f}};

/** Where the lamp that is failing is. */
static const Vec2 LAMP = {TILE * 26.5f, TILE * 11.5f};
/** And the light of the alarm. */
static const Vec2 ALARM = {TILE * 4.5f, TILE * 15.5f};

static TileMap map; ///< the museum
static TileBody guard; ///< whoever plays
static float facing; ///< where the torch points, in radians
static Camera camera; ///< what is seen
static float walked; ///< how far they have gone, for their steps
static bool dark = true; ///< the lights are used: without them, it is seen how it is drawn

/** @brief Everything as at the beginning. */
static void start(void) {
    map.kinds['#'] = TILE_SOLID;
    for (const char *thing = "vsbuc"; *thing; thing++) {
        map.kinds[(int)*thing] = TILE_LEDGE; // it does not stop by itself: see walk()
    }
    tile_map_load(&map, "maps/museum.txt", TILE);
    guard = (TileBody){.x = TILE * 11, .y = TILE * 10, .w = 2 * HALF, .h = 2 * HALF};
    camera.limits = (Rect){0, 0, (float)map.width * TILE, (float)map.height * TILE};
    camera_jump(&camera, guard.x, guard.y);
    door_number("guard.x", &guard.x);
    door_number("guard.y", &guard.y);
    door_flag("dark", &dark);
}

/** @brief The part of a tile that a thing takes, or an empty one. */
static Rect thing_at(int column, int row) {
    static const char KINDS[] = "vsbuc";
    static const float SIDES[] = {30, 44, 40, 34, 40};
    const char *kind = SDL_strchr(KINDS, tiles_at(&map, column, row));
    if (!kind || !*kind) {
        return (Rect){0};
    }
    float side = SIDES[kind - KINDS];
    return (Rect){((float)column + .5f) * TILE - side / 2, ((float)row + .5f) * TILE - side / 2, side, side};
}

/** @brief The guard moves, and does not walk over what is on show. */
static void walk(float dt) {
    Vec2 way = input_move(), look = input_look(), before = {guard.x, guard.y};
    guard.speed_x = way.x * WALK;
    guard.speed_y = way.y * WALK;
    tiles_move(&map, &guard, dt);
    int column = tiles_index(&map, guard.x + HALF), row = tiles_index(&map, guard.y + HALF);
    for (int i = 0; i < 9; i++) {
        Rect r = thing_at(column + i % 3 - 1, row + i / 3 - 1);
        float in_x = SDL_min(guard.x + guard.w, r.x + r.w) - SDL_max(guard.x, r.x),
              in_y = SDL_min(guard.y + guard.h, r.y + r.h) - SDL_max(guard.y, r.y);
        if (r.w > 0 && in_x > 0 && in_y > 0) {
            if (in_x < in_y) {
                guard.x += guard.x < r.x ? -in_x : in_x;
            } else {
                guard.y += guard.y < r.y ? -in_y : in_y;
            }
        }
    }
    walked += SDL_fabsf(guard.x - before.x) + SDL_fabsf(guard.y - before.y);
    Vec2 mouse = camera_from_screen(&camera, input.mouse), to = {mouse.x - guard.x - HALF, mouse.y - guard.y - HALF};
    bool aims = look.x * look.x + look.y * look.y > .1f, goes = way.x * way.x + way.y * way.y > .1f;
    static bool with_mouse; // the last thing that has pointed
    with_mouse = !aims && (with_mouse || input.mouse_moved) && !input.using_finger;
    float wanted = aims         ? SDL_atan2f(look.y, look.x)
                   : with_mouse ? SDL_atan2f(to.y, to.x)
                   : goes       ? SDL_atan2f(way.y, way.x)
                                : facing;
    float turn = wanted - facing;
    turn -= 2 * SDL_PI_F * SDL_floorf((turn + SDL_PI_F) / (2 * SDL_PI_F));
    facing += turn * SDL_min(dt * 12, 1);
}

/** @brief The floor, of planks, and the walls. */
static void draw_rooms(void) {
    Rect seen = transform_seen();
    int c0 = tiles_index(&map, seen.x), c1 = tiles_index(&map, seen.x + seen.w), r0 = tiles_index(&map, seen.y),
        r1 = tiles_index(&map, seen.y + seen.h);
    for (int row = r0; row <= r1; row++) {
        for (int column = c0; column <= c1; column++) {
            float x = (float)column * TILE, y = (float)row * TILE;
            if (tiles_kind(&map, column, row) == TILE_SOLID) {
                bool face = tiles_kind(&map, column, row + 1) != TILE_SOLID && row + 1 < map.height;
                draw_sharp_rect(x, y, TILE, TILE, color_hex(0x7A5C63));
                if (face) {
                    draw_sharp_rect(x, y + TILE - 22, TILE, 22, color_hex(0xD8BFA6));
                    draw_sharp_rect(x, y + TILE - 5, TILE, 5, color_hex(0x8E5F4B));
                }
                continue;
            }
            for (int k = 0; k < 4; k++) { // four planks, each one of its own wood
                unsigned chance = (unsigned)(column * 7 + row * 131 + k * 37 + (column + k) / 2 * 53) % 5;
                draw_sharp_rect(x, y + (float)k * TILE / 4, TILE, TILE / 4,
                    color_mix(color_hex(0xC98F5C), color_hex(0xB27A4B), (float)chance / 4));
                draw_sharp_rect(x, y + (float)k * TILE / 4, TILE, 2, color_hex(0x9A673F));
            }
        }
    }
}

/** @brief One of the things that are on show, seen from above. */
static void draw_thing(char kind, Rect r) {
    Vec2 m = {r.x + r.w / 2, r.y + r.h / 2};
    if (kind == 'c') { // a column
        draw_circle(m.x, m.y, 22, color_hex(0xB9AFA5));
        draw_circle(m.x, m.y - 2, 17, color_hex(0xEDE6DC));
        return;
    }
    draw_rect(r.x - 6, r.y - 6, r.w + 12, r.h + 12, 4, color_hex(0x8C8178));
    draw_rect(r.x - 4, r.y - 6, r.w + 8, r.h + 8, 3, color_hex(0xF3EDE3));
    if (kind == 'v') { // a vase
        draw_circle(m.x, m.y, 13, color_hex(0x2F6FB5));
        draw_ring(m.x, m.y, 9, 3, color_hex(0xF3EDE3));
        draw_circle(m.x, m.y, 5, color_hex(0x173A63));
    } else if (kind == 's') { // a star of gold
        Vec2 star[10];
        for (int i = 0; i < 10; i++) {
            float far = i % 2 ? 8 : 19, turn = (float)i * SDL_PI_F / 5 - SDL_PI_F / 2;
            star[i] = (Vec2){m.x + far * SDL_cosf(turn), m.y + far * SDL_sinf(turn)};
        }
        for (int i = 0; i < 10; i += 2) {
            draw_polygon(
                (Vec2[]){m, star[(i + 9) % 10], star[i], star[i + 1]}, 4, color_hex(i % 4 ? 0xF2B632 : 0xFFD25A));
        }
    } else if (kind == 'b') { // a book under glass
        draw_rect(m.x - 16, m.y - 11, 32, 22, 2, color_hex(0x8E2F3C));
        draw_rect(m.x - 14, m.y - 10, 13, 19, 1, color_hex(0xFFF8E8));
        draw_rect(m.x + 1, m.y - 10, 13, 19, 1, color_hex(0xFFF8E8));
    } else { // an urn
        draw_ellipse(m.x, m.y, 15, 15, color_hex(0x2E8B6F));
        draw_ellipse(m.x, m.y - 1, 10, 10, color_hex(0x49B391));
        draw_ellipse(m.x, m.y - 1, 6, 6, color_hex(0x174A3B));
    }
}

/** @brief Whoever plays, from above. */
static void draw_guard(void) {
    float x = guard.x + HALF, y = guard.y + HALF, step = SDL_sinf(walked * .06f) * 5;
    transform_push();
    transform_move(x, y);
    transform_rotate(facing);
    draw_rect(-6 + step, -14, 14, 9, 4, color_hex(0x1E2436));
    draw_rect(-6 - step, 5, 14, 9, 4, color_hex(0x1E2436));
    draw_rect(-11, -17, 21, 34, 10, color_hex(0x33508C));
    draw_rect(8, 7, 18, 7, 3, color_hex(0x2A2F3D)); // the torch
    draw_circle(0, 0, 11, color_hex(0x223663));
    draw_rect(2, -8, 11, 16, 6, color_hex(0x16203D));
    transform_pop();
}

/** @brief The shadow of a thing: a box or, if it is a column, round. */
static void shade(char kind, Rect r) {
    if (kind == 'c') {
        Vec2 round[12];
        curve_arc(round, r.x + r.w / 2, r.y + r.h / 2, 22, 22, 0, 2 * SDL_PI_F * 11 / 12, 11);
        lights_shape(round, 12);
    } else if (r.w > 0) {
        lights_box((Rect){r.x - 6, r.y - 6, r.w + 12, r.h + 12});
    }
}

/** @brief What gives light, and what is in its way. */
static void draw_lights(void) {
    float x = guard.x + HALF, y = guard.y + HALF, t = input.time;
    bool fails = SDL_sinf(t * 2.1f) * SDL_sinf(t * 5.3f) > .82f && !settings.calm;
    float beats = settings.calm ? .7f : .5f + .5f * SDL_sinf(t * 2.4f);
    lights_begin(color_hex(0x2A3156));
    lights_map(&map);
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            shade(tiles_at(&map, column, row), thing_at(column, row));
        }
    }
    Vec2 torch = {x + SDL_cosf(facing) * 24 - SDL_sinf(facing) * 10, y + SDL_sinf(facing) * 24 + SDL_cosf(facing) * 10};
    lights_add((Light){.at = torch,
        .reach = 620,
        .color = color_hex(0xFFE9C4),
        .size = 7,
        .angle = facing,
        .spread = .85f,
        .into = 26,
        .glow = .1f});
    lights_add(
        (Light){.at = {x, y}, .reach = 120, .color = color_hex(0x6B6A80), .size = 8}); // so that they are always seen
    lights_add((Light){.at = {TILE * 15.5f, TILE * 4.5f},
        .reach = 420,
        .color = color_hex(0x4B6FC4),
        .size = 40,
        .into = 26}); // the moon
    lights_add((Light){
        .at = LAMP, .reach = 360, .color = fails ? color_hex(0x40301C) : color_hex(0xE8A85A), .size = 12, .into = 26});
    lights_add((Light){.at = ALARM,
        .reach = 380,
        .color = color_mix(color_hex(0x200408), color_hex(0xE8283C), beats),
        .size = 14,
        .into = 26,
        .glow = .15f * beats});
    lights_end();
}

/** @brief What is heard, from where it is: the lamp, the alarm and the steps of the guard. */
static void hear(float before) {
    sound_ears(guard.x + HALF, guard.y + HALF, 1100);
    sound_stay(S_HUM, 0, LAMP.x, LAMP.y, .35f, 1);
    sound_stay(S_ALARM, 0, ALARM.x, ALARM.y, .5f, 1);
    if ((int)(walked / 62) != (int)(before / 62)) {
        sound_play(S_STEP, .5f, 1);
    }
}

/** @brief Every picture. */
static void frame(void) {
    float dt = SDL_min(input.dt, 1 / 30.f);
    float before = walked;
    walk(dt);
    hear(before);
    camera_follow(&camera, guard.x + HALF + SDL_cosf(facing) * 90, guard.y + HALF + SDL_sinf(facing) * 60, 4, dt);
    camera_begin(&camera);
    draw_rooms();
    for (int row = 0; row < map.height; row++) {
        for (int column = 0; column < map.width; column++) {
            Rect r = thing_at(column, row);
            if (r.w > 0) {
                draw_thing(tiles_at(&map, column, row), r);
            }
        }
    }
    draw_guard();
    if (dark) {
        draw_lights();
    }
    camera_end();
    text_draw(FONT_BOLD, 30, 0, safe_area.x + 40, safe_area.y + 46, ALIGN_LEFT, COLOR_WHITE, text_get("watch"));
    prompt_text(
        FONT_REGULAR, 24, safe_area.x + 40, safe_area.y + safe_area.h - 44, ALIGN_LEFT, COLOR_WHITE, text_get("how"));
    game_quit = game_quit || input.back;
}

/** @brief Before closing. */
static void stop(void) {
    tiles_free(&map);
}

/** What the engine has to know about this game. */
static const Game MUSEUM = {.name = "Museum",
    .id = "dev.cindie.museum",
    .version = "0.1.0",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .audio = {.sounds = SOUNDS, .sound_count = SDL_arraysize(SOUNDS)},
    .start = start,
    .stop = stop,
    .frame = frame};

/** @brief It opens the museum. */
int main(int argc, char **argv) {
    return engine_run(&MUSEUM, argc, argv);
}
