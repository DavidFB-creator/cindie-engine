/**
 * @file main.c
 * @brief A game of platforms: run, jump, step on the slimes and get to the flag. The map is a text, assets/maps/cave.txt.
 *
 * It shows how maps, bodies, animations, the camera and particles go together. All that matters is shown with door.h, for agents.
 */
#include "base/settings.h"
#include "base/text.h"
#include "base/window.h"
#include "draw/camera.h"
#include "draw/confetti.h"
#include "draw/particles.h"
#include "draw/prompts.h"
#include "draw/sprite.h"
#include "draw/tile_set.h"
#include "draw/ui.h"
#include "graphics/screen.h"
#include "run/door.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** How big a pixel of the drawings is. */
#define PIXEL 3.f
/** How quickly the camera goes after the hero. */
#define QUICK 5.f
/** How big a tile is. */
#define TILE (16 * PIXEL)
/** How fast the hero runs, in units a second. */
#define RUN 330.f
/** How fast they leave the floor: enough for three tiles. */
#define JUMP 930.f
/** What is left of the speed upwards if the jump is let go: a short touch is a short jump. */
#define LET_GO .45f
/** How much everything falls, in units a second, every second. */
#define GRAVITY 2600.f
/** The fastest that anybody falls. */
#define FALL_MOST 1100.f
/** Seconds after leaving the floor, or before touching it, in which a jump still counts. Without them, it feels as if it failed. */
#define KIND_S .1f
/** Seconds without being hurt again. */
#define SAFE_S 1.2f
/** How far over the hero the camera looks: there is more to see in the air than under the floor. */
#define LOOK_UP 130.f

/** @brief What can be done, in the order of CONTROLS. */
enum { TO_JUMP };

/** With which key and which button; whoever plays can change them. */
static const Control CONTROLS[] = {{"jump", SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_SOUTH}};

/** The most slimes. */
#define MAX_SLIMES 32

/** @brief The effects of sound, in the order of SOUNDS. */
enum { S_PRESS, S_COIN, S_HURT, S_CHEER };

/** Their files. */
static const SoundFile SOUNDS[] = {{"press", .vary = .05f}, {"coin"}, {"boom", .vary = .1f}, {"cheer"}};
/** The songs. */
static const SongFile SONGS[] = {{"evening", .tempo = 84}};

static const Animation IDLE = {0, 0, 2, 2}; ///< the hero is still
static const Animation RUNNING = {0, 2, 4, 12}; ///< and runs
static const Animation RISING = {0, 6, 1, 1}; ///< and goes up
static const Animation FALLING = {0, 7, 1, 1}; ///< and falls
static const Animation CRAWL = {1, 0, 2, 3}; ///< the slimes
static const Animation COIN = {1, 2, 4, 9}; ///< the coins
static const Animation FLAG = {1, 6, 2, 4}; ///< the flag

/** What comes out of the feet. */
static const ParticleKind DUST = {
    -PI / 2, PI, 20, 90, -60, .8f, .2f, .45f, 9, 3, {233, 238, 250, 200}, {185, 195, 228, 0}};
/** What is left of a coin. */
static const ParticleKind SPARKS = {
    0, 2 * PI, 80, 260, 300, .7f, .25f, .5f, 9, 0, {255, 243, 176, 255}, {255, 201, 60, 255}};
/** What is left of a slime. */
static const ParticleKind SLIME_BITS = {
    -PI / 2, PI, 120, 420, 1500, .3f, .4f, .8f, 12, 3, {95, 208, 104, 255}, {28, 95, 82, 255}};

/** @brief What the game is doing. */
typedef enum { ON_PLAY, ON_WON, ON_LOST } Stage;

/** @brief A slime, which goes from one side to the other. */
typedef struct {
    bool here; ///< nobody has stepped on it
    TileBody body; ///< where it is
    Sprite look; ///< how it moves
} Slime;

static Stage stage; ///< what the game is doing
static TileMap drawn; ///< the map as it is in its file
static TileMap map; ///< the one that is played: its coins and its slimes are taken out of it
static TileSet tiles; ///< how it looks
static Image cloud; ///< the clouds
static Image heart; ///< a life
static Camera camera; ///< what is seen
static TileBody hero; ///< whoever plays
static Sprite hero_look; ///< how the hero moves
static Sprite coin_look; ///< how all the coins do
static Sprite flag_look; ///< how the flag does
static bool hero_left; ///< it looks to the left
static Slime slimes[MAX_SLIMES]; ///< all of them
static int slimes_left; ///< how many there still are
static float slime_ahead; ///< how far the nearest one on the right is, for the door: agents have no eyes for this
static float since_floor; ///< seconds since the hero was on the floor
static float since_jump; ///< seconds since they wanted to jump
static bool jumping; ///< they are going up because of a jump, which can still be cut
static float since_end; ///< seconds since the game was won or lost
static float safe; ///< seconds left without being hurt
static Vec2 start_at; ///< where the hero starts, and comes back
static int coins; ///< how many have been taken
static int coins_all; ///< how many there were
static int lives; ///< hearts left

/** @brief Puts a body in the middle of a tile, standing on its floor. */
static TileBody body_at(int column, int row, float w, float h) {
    return (TileBody){.x = ((float)column + .5f) * TILE - w / 2, .y = (float)(row + 1) * TILE - h, .w = w, .h = h};
}

/** @brief The cave from the start. What is somebody and not something is taken out of the map. */
static void begin(void) {
    SDL_zeroa(slimes);
    particles_clear();
    tiles_copy(&map, &drawn); // whole again: the coins and the slimes are taken out of it
    slimes_left = coins = coins_all = 0;
    for (int column = -1, row = 0; tiles_next(&map, 's', &column, &row) && slimes_left < MAX_SLIMES;) {
        slimes[slimes_left] = (Slime){true, body_at(column, row, 36, 24), {hero_look.sheet, 16, 16}};
        slimes[slimes_left++].body.speed_x = -70;
        tiles_set(&map, column, row, ' ');
    }
    for (int column = -1, row = 0; tiles_next(&map, 'o', &column, &row);) {
        coins_all++;
    }
    int column = -1, row = 0;
    if (tiles_next(&map, 'P', &column, &row)) {
        tiles_set(&map, column, row, ' ');
        TileBody first = body_at(column, row, 27, 39);
        start_at = (Vec2){first.x, first.y};
    }
    hero = (TileBody){.x = start_at.x, .y = start_at.y, .w = 27, .h = 39, .slips = 16};
    camera.limits = (Rect){0, 0, (float)map.width * TILE, (float)map.height * TILE};
    camera_jump(&camera, hero.x, hero.y - LOOK_UP);
    hero_left = false;
    lives = 3;
    since_floor = since_jump = 1;
    safe = 0;
    stage = ON_PLAY;
}

/** @brief The map has changed while it is being drawn: the new one is put, and whoever plays stays where they were. If it is not good, nothing. */
static void on_change(const char *name) {
    if (!SDL_strcmp(name, "maps/cave.txt") && tile_map_load(&drawn, name, TILE)) {
        Vec2 was = {hero.x, hero.y};
        begin();
        hero.x = was.x;
        hero.y = was.y;
        camera_jump(&camera, hero.x, hero.y - LOOK_UP);
    }
}

/** @brief Once, when everything is open. */
static void start(void) {
    hero_look = coin_look = flag_look = (Sprite){image_load("art/sheet.png", true), 16, 16};
    sprite_play(&coin_look, &COIN);
    sprite_play(&flag_look, &FLAG);
    cloud = image_load("art/cloud.png", true);
    heart = image_load("art/heart.png", true);
    tiles.sheet = image_load("art/tiles.png", true);
    tiles.size = 16;
    tiles.looks['#'] = (TileLook){.seen = true, .joined = true};
    tiles.looks['='] = (TileLook){.seen = true, .column = 4};
    tiles.looks['^'] = (TileLook){.seen = true, .column = 5};
    tiles.looks[','] = (TileLook){.seen = true, .column = 4, .row = 1};
    tiles.looks['*'] = (TileLook){.seen = true, .column = 5, .row = 1};
    map.kinds['#'] = TILE_SOLID;
    map.kinds['='] = TILE_LEDGE;
    door_number("hero.x", &hero.x);
    door_number("hero.y", &hero.y);
    door_flag("hero.on_floor", &hero.on_floor);
    door_whole("coins", &coins);
    door_whole("lives", &lives);
    door_whole("slimes", &slimes_left);
    door_number("slime_ahead", &slime_ahead);
    door_action("begin", begin);
    tile_map_load(&drawn, "maps/cave.txt", TILE);
    begin();
}

/** @brief The hero is hurt, and comes back to the start of the cave. */
static void hurt(void) {
    lives--;
    safe = SAFE_S;
    sound_play(S_HURT, .8f, 1);
    screen_effects.shake = settings.calm ? 0.f : 14.f;
    particles_throw(&DUST, hero.x + hero.w / 2, hero.y + hero.h / 2, 24);
    hero.x = start_at.x;
    hero.y = start_at.y;
    hero.speed_x = hero.speed_y = 0;
    if (lives <= 0) {
        stage = ON_LOST;
        door_note("the game is over");
    }
}

/** @brief The hero runs, jumps and falls. */
static void move_hero(float dt) {
    Vec2 stick = input_move();
    bool was_on_floor = hero.on_floor;
    since_jump = control_pressed(TO_JUMP) ? 0 : since_jump + dt;
    since_floor = hero.on_floor ? 0 : since_floor + dt;
    hero.speed_x += (stick.x * RUN - hero.speed_x) * SDL_min(dt * (hero.on_floor ? 16.f : 9.f), 1);
    hero.speed_y = SDL_min(hero.speed_y + GRAVITY * dt, FALL_MOST);
    if (jumping && !control_down(TO_JUMP) && hero.speed_y < 0) {
        hero.speed_y *= LET_GO;
        jumping = false;
    }
    hero.drops = stick.y > .6f;
    if (since_jump < KIND_S && since_floor < KIND_S) {
        hero.speed_y = -JUMP;
        since_jump = since_floor = 1;
        jumping = true;
        sound_play(S_PRESS, .6f, 1.5f);
        particles_throw(&DUST, hero.x + hero.w / 2, hero.y + hero.h, 8);
    }
    tiles_move(&map, &hero, dt);
    hero.x = SDL_clamp(hero.x, 0, camera.limits.w - hero.w);
    if (hero.on_floor && !was_on_floor) {
        particles_throw(&DUST, hero.x + hero.w / 2, hero.y + hero.h, 6);
    }
    hero_left = SDL_fabsf(stick.x) > .1f ? stick.x < 0 : hero_left;
    sprite_play(&hero_look, !hero.on_floor                 ? (hero.speed_y < 0 ? &RISING : &FALLING)
                            : SDL_fabsf(hero.speed_x) > 40 ? &RUNNING
                                                           : &IDLE);
}

/** @brief What the hero touches: coins, spikes and the flag. */
static void touch_things(void) {
    int column, row;
    while (tiles_touch(&map, &hero, 'o', &column, &row)) {
        tiles_set(&map, column, row, ' ');
        coins++;
        sound_play(S_COIN, .6f, SDL_powf(2, (float)(coins % 8) / 12));
        particles_throw(&SPARKS, ((float)column + .5f) * TILE, ((float)row + .5f) * TILE, 12);
    }
    TileBody feet = {
        hero.x + 6, hero.y + 24, hero.w - 12, hero.h - 24}; // to brush against a spike is not to step on it
    if (tiles_touch(&map, &feet, '^', NULL, NULL) || hero.y > camera.limits.h) {
        hurt();
    } else if (tiles_touch(&map, &hero, 'F', NULL, NULL)) {
        stage = ON_WON;
        door_note("the hero has got to the flag");
        sound_play(S_CHEER, .8f, 1);
        confetti_throw(640, 420, 120, 1100);
    }
}

/** @brief The slimes go from one side to the other, and turn round at the walls and before falling. */
static void move_slimes(float dt) {
    slime_ahead = 9999;
    for (int i = 0; i < MAX_SLIMES; i++) {
        Slime *slime = &slimes[i];
        TileBody *body = &slime->body;
        if (!slime->here) {
            continue;
        }
        float speed = body->speed_x, front = speed < 0 ? body->x : body->x + body->w;
        body->speed_y = SDL_min(body->speed_y + GRAVITY * dt, FALL_MOST);
        tiles_move(&map, body, dt);
        bool ends = body->on_floor &&
                    tiles_kind(&map, tiles_index(&map, front), tiles_index(&map, body->y + body->h + 4)) == TILE_OPEN;
        body->speed_x = body->on_wall || ends ? -speed : speed;
        sprite_play(&slime->look, &CRAWL);
        sprite_update(&slime->look, dt);
        float far = body->x - (hero.x + hero.w);
        slime_ahead = far > -hero.w && SDL_fabsf(body->y - hero.y) < 3 * TILE ? SDL_min(slime_ahead, far) : slime_ahead;
        bool touches = stage == ON_PLAY && hero.x < body->x + body->w && body->x < hero.x + hero.w &&
                       hero.y < body->y + body->h && body->y < hero.y + hero.h;
        if (touches && hero.speed_y > 0 && hero.y + hero.h < body->y + body->h * .8f) {
            slime->here = false;
            slimes_left--;
            hero.speed_y = -JUMP * .7f;
            jumping = false;
            sound_play(S_HURT, .5f, 1.8f);
            particles_throw(&SLIME_BITS, body->x + body->w / 2, body->y + body->h / 2, 22);
        } else if (touches && safe <= 0) {
            hurt();
        }
    }
}

/** @brief What is far away: it moves less than the camera, so it looks far. */
static void draw_far(void) {
    static const Uint32 SKY[8] = {0x1B1F5A, 0x2C2F80, 0x4A3F9F, 0x7A4FB0, 0xB45FB0, 0xE8799C, 0xFFA27F, 0xFFC98A};
    static const Uint32 HILLS[2] = {0x7A4FB0, 0x4A3F9F};
    float left = view_area.x, wide = view_area.w;
    for (int i = 0; i < 8; i++) {
        draw_sharp_rect(left, view_area.y + (float)i * 80, wide, 2000, color_hex(SKY[i]));
    }
    for (int i = 0; i < 5; i++) {
        float x = (float)i * 390 + (settings.calm ? 0 : input.time * 8) - camera.x * .1f;
        x = x - SDL_floorf(x / (wide + 260)) * (wide + 260);
        image_draw_as(
            cloud, (Rect){left + x - 220, 70 + 60 * (float)(i * 2 % 5), 204, 78}, (ImageStyle){.opacity = .5f});
    }
    for (int k = 0; k < 2; k++) {
        float moved = camera.x * (.2f + .2f * (float)k);
        for (float at = SDL_floorf((left + moved) / 16) * 16; at < left + moved + wide; at += 16) {
            float high = 60 * SDL_sinf(at * .006f + (float)k * 2) + 24 * SDL_sinf(at * .015f + (float)k);
            draw_sharp_rect(
                at - moved, SDL_floorf((430 + 90 * (float)k - high) / 16) * 16, 17, 2000, color_hex(HILLS[k]));
        }
    }
}

/** @brief The cave and everybody in it. */
static void draw_world(void) {
    camera_begin(&camera);
    tile_set_draw(&tiles, &map);
    for (int column = -1, row = 0; tiles_next(&map, 'o', &column, &row);) {
        sprite_draw(&coin_look, ((float)column + .5f) * TILE, (float)(row + 1) * TILE, PIXEL, false, (ImageStyle){0});
    }
    int column = -1, row = 0;
    if (tiles_next(&map, 'F', &column, &row)) {
        sprite_draw(&flag_look, ((float)column + .5f) * TILE, (float)(row + 1) * TILE, PIXEL, false, (ImageStyle){0});
    }
    for (int i = 0; i < MAX_SLIMES; i++) {
        const TileBody *body = &slimes[i].body;
        if (slimes[i].here) {
            sprite_draw(
                &slimes[i].look, body->x + body->w / 2, body->y + body->h, PIXEL, body->speed_x < 0, (ImageStyle){0});
        }
    }
    bool blinks = safe > 0 && SDL_fmodf(safe, .2f) < .1f;
    if (!blinks && stage != ON_LOST) {
        sprite_draw(&hero_look, hero.x + hero.w / 2, hero.y + hero.h, PIXEL, hero_left, (ImageStyle){0});
    }
    particles_draw();
    camera_end();
}

/** @brief What is over the world: the coins, the lives and, at the end, a button. */
static void draw_over(void) {
    char says[64];
    SDL_snprintf(says, sizeof says, "%s: %d/%d", text_get("coins"), coins, coins_all);
    text_draw(FONT_BOLD, 32, 0, safe_area.x + 40, safe_area.y + 48, ALIGN_LEFT, COLOR_WHITE, says);
    for (int i = 0; i < 3; i++) {
        Rect area = {safe_area.x + safe_area.w - 168 + 46 * (float)i, safe_area.y + 30, 11 * PIXEL, 10 * PIXEL};
        image_draw_as(heart, area,
            (ImageStyle){.effect = i < lives ? EFFECT_NONE : EFFECT_GRAY, .opacity = i < lives ? 1.f : .35f});
    }
    if (stage == ON_PLAY) {
        float seen = 1 - SDL_clamp((hero.x - start_at.x) / 300, 0, 1);
        if (seen > 0) {
            prompt_text(FONT_BOLD, 34 * seen, 640, 200, ALIGN_CENTER, COLOR_WHITE, text_get("how"));
        }
        return;
    }
    const char *title = text_get(stage == ON_WON ? "won" : "lost");
    text_draw(FONT_BOLD, 90, 0, 646, 236, ALIGN_CENTER, COLOR_INK, title);
    text_draw(FONT_BOLD, 90, 0, 640, 230, ALIGN_CENTER, COLOR_WHITE, title);
    if (ui_pixel_button(1, (Rect){500, 330, 280, 88}, 4, COLOR_BLUE, COLOR_WHITE, 38, text_get("again"),
            appear(since_end, .5f, .3f))) { // not at once: jump is the same button, and nobody would see how it ended
        sound_play(S_PRESS, .8f, 1);
        begin();
    }
}

/** @brief Every picture. */
static void frame(void) {
    float dt = SDL_min(input.dt, 1 / 30.f); // after a pause, nobody jumps ahead
    safe = SDL_max(safe - dt, 0);
    since_end = stage == ON_PLAY ? 0 : since_end + dt;
    if (stage == ON_PLAY) {
        move_hero(dt);
        touch_things();
    }
    move_slimes(dt);
    sprite_update(&hero_look, dt);
    sprite_update(&coin_look, dt);
    sprite_update(&flag_look, dt);
    particles_update(dt);
    confetti_update(dt);
    // what it stays behind is added, or looking ahead would be seen only when standing still
    camera_follow(&camera, hero.x + hero.w / 2 + (hero_left ? -90 : 90) + hero.speed_x / QUICK,
        hero.y - LOOK_UP + SDL_max(hero.speed_y - 600, 0) / QUICK, QUICK, dt);
    screen_effects.shake = SDL_max(screen_effects.shake - dt * 40, 0);
    draw_far();
    draw_world();
    confetti_draw();
    draw_over();
    game_quit = game_quit || input.back;
}

/** What the engine has to know about this game. */
static const Game CAVES = {
    .name = "Caves",
    .id = "dev.cindie.caves",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/CindiePixel-Regular.ttf", "fonts/CindiePixel-Bold.ttf"}},
    .audio = {.sounds = SOUNDS,
        .sound_count = SDL_arraysize(SOUNDS),
        .songs = SONGS,
        .song_count = SDL_arraysize(SONGS)},
    .controls = CONTROLS,
    .control_count = SDL_arraysize(CONTROLS),
    .start = start,
    .frame = frame,
    .on_change = on_change,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    return engine_run(&CAVES, argc, argv);
}
