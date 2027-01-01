/**
 * @file main.c
 * @brief Seen from above: a ship that shoots on its own at whatever is nearer, and more and more shapes that look for it round the walls.
 *
 * It has no drawings at all: lines, light and particles. The enemies find the way with rules/paths.h, and every ten of them something can
 * be chosen, so each game is different.
 */
#include "base/random.h"
#include "base/settings.h"
#include "base/text.h"
#include "base/window.h"
#include "draw/particles.h"
#include "draw/prompts.h"
#include "draw/tile_set.h"
#include "draw/widgets.h"
#include "graphics/screen.h"
#include "rules/chance.h"
#include "rules/paths.h"
#include "run/door.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** The most enemies at once. */
#define MAX_FOES 160
/** The most shots at once. */
#define MAX_SHOTS 200
/** How big a tile is: 32 x 18 of them are the screen exactly. */
#define TILE 40.f
/** How big the ship is. */
#define SHIP 13.f
/** Seconds without being hurt again. */
#define SAFE_S 1.2f
/** Seconds without flashing after doing it: more than three flashes in a second can make somebody ill. */
#define FLASH_REST .27f

/** @brief The effects, in the order of SOUNDS. */
enum { S_HOVER, S_PRESS, S_CHEER, S_SHOOT, S_HIT, S_HURT, S_BOOM, S_POWER, S_LOSE };

/** The files of the effects. */
static const SoundFile SOUNDS[] = {{"hover"}, {"press"}, {"cheer"}, {"shoot", .vary = .06f}, {"hit", .vary = .1f},
    {"hurt"}, {"boom", .vary = .1f}, {"power"}, {"lose"}};

/** @brief The buttons. */
enum { B_AGAIN = 1, B_CHOICE = 10 };

/** @brief A kind of enemy. */
typedef struct {
    int sides; ///< of its shape
    float size; ///< how big it is
    float speed; ///< in units a second
    int health; ///< shots that it takes
    Uint32 color; ///< its colour
} Kind;

/** All of them: the first ones come out first. */
static const Kind KINDS[] = {
    {3, 13, 95, 1, 0xFF4FA3}, {4, 15, 70, 2, 0xFFB03A}, {5, 17, 165, 1, 0xB46BFF}, {6, 27, 45, 9, 0x4DFF9E}};

/** @brief An enemy. */
typedef struct {
    bool here; ///< this place is taken
    int kind; ///< which one of KINDS
    Vec2 at; ///< where it is
    Vec2 speed; ///< how fast it goes
    int health; ///< shots that it still takes
    float flash; ///< seconds that it is seen in white; under 0, the rest until it can flash again
} Foe;

/** @brief A shot. */
typedef struct {
    bool here; ///< this place is taken
    Vec2 at; ///< where it is
    Vec2 speed; ///< how fast it goes
} Shot;

/** What is left of an enemy. */
static ParticleKind bits = {.spread = 2 * PI,
    .speed_low = 60,
    .speed_high = 420,
    .drag = .94f,
    .life_low = .25f,
    .life_high = .7f,
    .size_from = 7,
    .size_to = 1};

/** @brief What the game is doing. */
typedef enum { ON_PLAY, ON_CHOICE, ON_LOST } Stage;

/** @brief What can be chosen. */
enum { FASTER, MORE, QUICKER, HEART, CHOICE_COUNT };

/** Their names, as keys of assets/lang; what they do is NAME_is. */
static const char *const CHOICES[CHOICE_COUNT] = {"faster", "more", "quicker", "heart"};

static Stage stage; ///< what the game is doing
static TileMap map; ///< the walls
static PathMap paths; ///< how far everything is from the ship
static int measured_column; ///< where the ship was when it was measured
static int measured_row; ///< the same, downwards
static Foe foes[MAX_FOES]; ///< all of them
static Shot shots[MAX_SHOTS]; ///< the same
static TileBody ship; ///< whoever plays
static float ship_turn; ///< where it looks, in radians
static float next_shot; ///< seconds until the next one
static float next_foe; ///< the same
static float played; ///< seconds of this game
static float safe; ///< seconds without being hurt
static float stop; ///< seconds that everything stands still, after a blow
static float since_screen; ///< seconds since the choice, or the end, came out
static int level[CHOICE_COUNT]; ///< how many times each thing has been chosen
static int offered[2]; ///< what can be chosen now
static int fallen; ///< enemies that have fallen
static int best; ///< the most ever: a setting of this game, which is kept
static int hearts; ///< lives left
static unsigned seed = 1; ///< where chance is
static int test_seed = 7; ///< where it starts in a test
static float nearest_foe; ///< how far the nearest enemy is, for the door

/** @brief A new game. */
static void begin(void) {
    SDL_zeroa(foes);
    SDL_zeroa(shots);
    SDL_zeroa(level);
    particles_clear();
    stage = ON_PLAY;
    ship = (TileBody){.x = 640 - SHIP, .y = 560, .w = 2 * SHIP, .h = 2 * SHIP};
    played = safe = stop = next_shot = 0;
    next_foe = 1;
    fallen = 0;
    hearts = 3;
    measured_column = -1;
    seed = game_testing ? (unsigned)test_seed : (unsigned)SDL_rand_bits();
}

/** @brief Once, when everything is open. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    ui_style = ui_style_from(color_hex(0x10132B), color_hex(0xE6F4FF), color_hex(0x35E0FF), color_hex(0xFFFFFF));
    ui_style.line = color_hex(0x35E0FF);
    ui_style.radius = 6;
    ui_style.thick = 2;
    map.kinds['#'] = TILE_SOLID;
    tile_map_load(&map, "maps/arena.txt", TILE);
    door_number("ship.x", &ship.x);
    door_number("ship.y", &ship.y);
    door_whole("fallen", &fallen);
    door_whole("hearts", &hearts);
    door_number("seconds", &played);
    door_number("nearest_foe", &nearest_foe);
    door_whole("test_seed", &test_seed);
    door_action("begin", begin);
    begin();
}

/** @brief The middle of the ship. */
static Vec2 ship_at(void) {
    return (Vec2){ship.x + SHIP, ship.y + SHIP};
}

/** @brief Another enemy comes in, far from the ship. With time, more kinds, and sooner. */
static void add_foe(void) {
    int kinds = SDL_min(1 + (int)(played / 14), (int)SDL_arraysize(KINDS)), kind = chance_index(&seed, kinds);
    kind = kind == 3 && !chance_yes(&seed, .4f) ? 0 : kind; // the big ones are few
    for (int i = 0; i < MAX_FOES; i++) {
        if (foes[i].here) {
            continue;
        }
        for (int tries = 0; tries < 30; tries++) {
            Vec2 at = {chance_between(&seed, 70, 1210), chance_between(&seed, 70, 650)};
            if (distance(at, ship_at()) > 330 &&
                tiles_kind(&map, tiles_index(&map, at.x), tiles_index(&map, at.y)) == TILE_OPEN) {
                foes[i] = (Foe){.flash = -FLASH_REST,
                    .here = true,
                    .kind = kind,
                    .at = at,
                    .health = KINDS[kind].health * (1 + (int)(played / 16))};
                break;
            }
        }
        break;
    }
}

/** @brief Which enemy is the nearest one that can be seen, or NULL. */
static Foe *target(void) {
    Foe *best_one = NULL;
    float least = 620;
    nearest_foe = 9999;
    for (int i = 0; i < MAX_FOES; i++) {
        float far = foes[i].here ? distance(foes[i].at, ship_at()) : 9999;
        nearest_foe = SDL_min(nearest_foe, far);
        if (far < least && tiles_sees(&map, ship_at().x, ship_at().y, foes[i].at.x, foes[i].at.y)) {
            best_one = &foes[i];
            least = far;
        }
    }
    return best_one;
}

/** @brief The ship moves with anything, and shoots on its own: so it can be played with one hand. */
static void move_ship(float dt) {
    Vec2 way = input_move();
    float speed = 270 + 45 * (float)level[QUICKER], soft = SDL_min(dt * 14, 1);
    ship.speed_x += (way.x * speed - ship.speed_x) * soft;
    ship.speed_y += (way.y * speed - ship.speed_y) * soft;
    tiles_move(&map, &ship, dt);
    Foe *foe = target();
    next_shot -= dt;
    if (!foe) {
        return;
    }
    ship_turn = SDL_atan2f(foe->at.y - ship_at().y, foe->at.x - ship_at().x);
    if (next_shot > 0) {
        return;
    }
    next_shot = .36f * SDL_powf(.85f, (float)level[FASTER]);
    sound_play(S_SHOOT, .22f, 1);
    int count = 1 + level[MORE];
    for (int k = 0, i = 0; i < MAX_SHOTS && k < count; i++) {
        if (!shots[i].here) {
            float turn = ship_turn + ((float)k - (float)(count - 1) / 2) * .14f;
            shots[i] = (Shot){true, {ship_at().x + SDL_cosf(turn) * 16, ship_at().y + SDL_sinf(turn) * 16},
                {SDL_cosf(turn) * 760, SDL_sinf(turn) * 760}};
            k++;
        }
    }
}

/** @brief Something breaks into bits of its colour. */
static void burst(Vec2 at, Uint32 color, int count) {
    bits.from = color_hex(color);
    bits.to = color_fade(color_hex(color), 0);
    static ParticleKind kept[8]; // each one keeps its colour while it flies
    static int next;
    kept[next] = bits;
    particles_throw(&kept[next], at.x, at.y, settings.calm ? count / 3 : count);
    next = (next + 1) % 8;
}

/** @brief An enemy falls. Every ten, something can be chosen. */
static void fall(Foe *foe) {
    foe->here = false;
    fallen++;
    burst(foe->at, KINDS[foe->kind].color, 14 + 8 * KINDS[foe->kind].health);
    sound_play(S_BOOM, .35f, foe->kind == 3 ? .8f : 1.5f);
    screen_effects.shake = settings.calm ? 0.f : SDL_max(screen_effects.shake, foe->kind == 3 ? 12.f : 3.f);
    stop = foe->kind == 3 ? .06f : 0;
    if (fallen % (10 + 6 * (level[0] + level[1] + level[2] + level[3])) == 0) {
        stage = ON_CHOICE;
        since_screen = 0;
        offered[0] = chance_index(&seed, CHOICE_COUNT);
        offered[1] = (offered[0] + 1 + chance_index(&seed, CHOICE_COUNT - 1)) % CHOICE_COUNT;
        ui_select(B_CHOICE);
        sound_play(S_POWER, .6f, 1);
    }
}

/** @brief The shots fly until they find something. */
static void move_shots(float dt) {
    for (int i = 0; i < MAX_SHOTS; i++) {
        Shot *shot = &shots[i];
        if (!shot->here) {
            continue;
        }
        Vec2 next = {shot->at.x + shot->speed.x * dt, shot->at.y + shot->speed.y * dt};
        if (!tiles_sees(&map, shot->at.x, shot->at.y, next.x, next.y)) {
            shot->here = false;
            burst(shot->at, 0x35E0FF, 3);
            continue;
        }
        shot->at = next;
        for (int k = 0; k < MAX_FOES && shot->here; k++) {
            Foe *foe = &foes[k];
            if (foe->here && distance(foe->at, shot->at) < KINDS[foe->kind].size + 7) {
                shot->here = false;
                foe->flash = foe->flash > -FLASH_REST ? foe->flash : .07f;
                foe->at.x += shot->speed.x * .008f;
                foe->at.y += shot->speed.y * .008f;
                if (--foe->health <= 0) {
                    fall(foe);
                } else {
                    sound_play(S_HIT, .25f, 1.4f);
                }
            }
        }
    }
}

/** @brief The enemies come: straight if they see the ship and, if not, by the way that has been measured. */
static void move_foes(float dt) {
    int column = tiles_index(&map, ship_at().x), row = tiles_index(&map, ship_at().y);
    if (column != measured_column || row != measured_row) {
        paths_measure(&paths, &map, measured_column = column, measured_row = row);
    }
    for (int i = 0; i < MAX_FOES; i++) {
        Foe *foe = &foes[i];
        if (!foe->here) {
            continue;
        }
        // they go to where the ship is going to be: to go round and round is not enough
        float ahead = SDL_min(distance(foe->at, ship_at()) / 420, .8f);
        Vec2 goal = {ship_at().x + ship.speed_x * ahead, ship_at().y + ship.speed_y * ahead};
        if (!tiles_sees(&map, foe->at.x, foe->at.y, goal.x, goal.y)) {
            int x = tiles_index(&map, foe->at.x), y = tiles_index(&map, foe->at.y);
            if (paths_next(&paths, &x, &y)) {
                goal = (Vec2){((float)x + .5f) * TILE, ((float)y + .5f) * TILE};
            }
        }
        float far = SDL_max(distance(goal, foe->at), 1),
              speed = KINDS[foe->kind].speed * (1 + SDL_min(played * .009f, .9f));
        Vec2 want = {(goal.x - foe->at.x) / far * speed, (goal.y - foe->at.y) / far * speed};
        for (int k = 0; k < MAX_FOES; k++) { // they do not stand on each other
            float near = k != i && foes[k].here ? distance(foes[k].at, foe->at) : 999;
            if (near < 30 && near > .1f) {
                want.x += (foe->at.x - foes[k].at.x) / near * 50;
                want.y += (foe->at.y - foes[k].at.y) / near * 50;
            }
        }
        foe->speed.x += (want.x - foe->speed.x) * SDL_min(dt * 5, 1);
        foe->speed.y += (want.y - foe->speed.y) * SDL_min(dt * 5, 1);
        TileBody body = {
            .x = foe->at.x - 9, .y = foe->at.y - 9, .w = 18, .h = 18, .speed_x = foe->speed.x, .speed_y = foe->speed.y};
        tiles_move(&map, &body, dt);
        foe->at = (Vec2){body.x + 9, body.y + 9};
        foe->flash = SDL_max(foe->flash - dt, -FLASH_REST);
        if (safe <= 0 && distance(foe->at, ship_at()) < KINDS[foe->kind].size + SHIP - 4) {
            hearts--;
            safe = SAFE_S;
            stop = .12f;
            burst(ship_at(), 0x35E0FF, 40);
            sound_play(S_HURT, .8f, 1);
            screen_effects.shake = settings.calm ? 0.f : 18.f;
            screen_effects.split = settings.calm ? 0.f : 1.f;
            if (hearts <= 0) {
                stage = ON_LOST;
                since_screen = 0;
                if (fallen > best) {
                    best = fallen;
                    settings_save();
                }
                sound_play(S_LOSE, .8f, 1);
                door_note("the ship is lost");
                return;
            }
        }
    }
}

/** @brief A shape of so many sides, only its line. */
static void draw_outline(Vec2 at, int sides, float size, float turn, float thick, Color color) {
    Vec2 points[8];
    for (int i = 0; i <= sides; i++) {
        float angle = turn + 2 * PI * (float)i / (float)sides;
        points[i] = (Vec2){at.x + SDL_cosf(angle) * size, at.y + SDL_sinf(angle) * size};
    }
    draw_stroke(points, sides + 1, thick, color);
}

/** @brief The floor, the walls and everything that is alive. */
static void draw_world(void) {
    draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h, color_hex(0x070916));
    float beats = settings.calm ? 0 : .5f + .5f * SDL_sinf(input.time * 2);
    for (int i = 1; i < 32; i++) {
        draw_sharp_rect((float)i * TILE, TILE, 1, 640, color_fade(color_hex(0x2B3C8F), .3f + .1f * beats));
    }
    for (int j = 1; j < 18; j++) {
        draw_sharp_rect(TILE, (float)j * TILE, 1200, 1, color_fade(color_hex(0x2B3C8F), .3f + .1f * beats));
    }
    for (int j = 0; j < map.height; j++) { // only the sides of the walls that can be seen
        for (int i = 0; i < map.width; i++) {
            if (tiles_kind(&map, i, j) != TILE_SOLID) {
                continue;
            }
            float x = (float)i * TILE, y = (float)j * TILE;
            Color line = color_hex(0x3E5BFF);
            draw_sharp_rect(x, y, TILE, TILE, color_hex(0x0C1028));
            if (i + 1 < map.width && tiles_kind(&map, i + 1, j) == TILE_OPEN) {
                draw_line(x + TILE, y, x + TILE, y + TILE, 3, line);
            }
            if (i > 0 && tiles_kind(&map, i - 1, j) == TILE_OPEN) {
                draw_line(x, y, x, y + TILE, 3, line);
            }
            if (j + 1 < map.height && tiles_kind(&map, i, j + 1) == TILE_OPEN) {
                draw_line(x, y + TILE, x + TILE, y + TILE, 3, line);
            }
            if (j > 0 && tiles_kind(&map, i, j - 1) == TILE_OPEN) {
                draw_line(x, y, x + TILE, y, 3, line);
            }
        }
    }
    particles_draw();
    for (int i = 0; i < MAX_SHOTS; i++) {
        const Shot *s = &shots[i];
        if (s->here) {
            draw_line(
                s->at.x - s->speed.x * .018f, s->at.y - s->speed.y * .018f, s->at.x, s->at.y, 4, color_hex(0xBDF6FF));
        }
    }
    for (int i = 0; i < MAX_FOES; i++) {
        const Foe *foe = &foes[i];
        if (foe->here) {
            const Kind *kind = &KINDS[foe->kind];
            float turn = settings.calm ? 0 : input.time * (1 + .2f * (float)(i % 5)) * (i % 2 ? 1 : -1);
            draw_outline(
                foe->at, kind->sides, kind->size, turn, 3.5f, foe->flash > 0 ? COLOR_WHITE : color_hex(kind->color));
        }
    }
    bool blinks = safe > 0 && SDL_fmodf(safe, .2f) < .1f;
    if (stage != ON_LOST && !blinks) {
        transform_push();
        transform_move(ship_at().x, ship_at().y);
        transform_rotate(ship_turn);
        draw_polygon((Vec2[]){{17, 0}, {-12, -12}, {-6, 0}}, 3, COLOR_WHITE);
        draw_polygon((Vec2[]){{17, 0}, {-6, 0}, {-12, 12}}, 3, color_hex(0x35E0FF));
        transform_pop();
    }
}

/** @brief One of the two things that can be chosen. True if it is. */
static bool draw_choice(int id, float x, int choice) {
    float hot, press, comes = appear(since_screen, .08f * (float)(id - B_CHOICE), .35f);
    Rect area = {x, 230 + (1 - comes) * 60, 300, 230};
    bool hit = ui_area(id, area, &hot, &press) && since_screen > .35f; // whoever was playing does not choose by mistake
    ui_name(id, text_get(CHOICES[choice]));
    char is[32];
    SDL_snprintf(is, sizeof is, "%s_is", CHOICES[choice]);
    ui_style.line = color_mix(color_hex(0x2B3C8F), COLOR_WHITE, SDL_clamp(hot, 0, 1));
    ui_panel(area);
    ui_style.line = color_hex(0x35E0FF);
    draw_outline(
        (Vec2){area.x + 150, area.y + 68}, 3 + choice, 26 + 4 * hot, input.time, 4, color_hex(KINDS[choice].color));
    text_draw(FONT_BOLD, 26, 0, area.x + 150, area.y + 132, ALIGN_CENTER, ui_style.letters, text_get(CHOICES[choice]));
    text_block(FONT_REGULAR, 19, area.x + 150, area.y + 156, 250, ALIGN_CENTER, ui_style.quiet, text_get(is), -1);
    return hit;
}

/** @brief What is over the world. */
static void draw_over(void) {
    char says[64];
    SDL_snprintf(says, sizeof says, "%d", fallen);
    text_draw(FONT_BOLD, 40, 0, 640, 78, ALIGN_CENTER, color_fade(COLOR_WHITE, .9f), says);
    for (int i = 0; i < SDL_max(hearts, 3); i++) {
        draw_outline(
            (Vec2){78 + 30 * (float)i, 76}, 4, 10, 0, 3, i < hearts ? color_hex(0x35E0FF) : color_hex(0x2B3C8F));
    }
    if (stage == ON_PLAY && played < 4) {
        prompt_text(FONT_BOLD, 34 * SDL_min(4 - played, 1), 640, 630, ALIGN_CENTER, COLOR_WHITE, text_get("how"));
    }
    if (stage == ON_CHOICE) {
        text_draw(FONT_BOLD, 40, 0, 640, 180, ALIGN_CENTER, COLOR_WHITE, text_get("choose"));
        for (int k = 0; k < 2; k++) {
            if (draw_choice(B_CHOICE + k, 325 + 330 * (float)k, offered[k])) {
                level[offered[k]]++;
                hearts += offered[k] == HEART;
                stage = ON_PLAY;
                safe = SDL_max(safe, .6f);
                sound_play(S_CHEER, .5f, 1);
            }
        }
    } else if (stage == ON_LOST) {
        text_draw(FONT_BOLD, 80, 0, 640, 280, ALIGN_CENTER, COLOR_WHITE, text_get("lost"));
        SDL_snprintf(says, sizeof says, "%s: %d   %s: %d", text_get("fallen"), fallen, text_get("best"), best);
        text_draw(FONT_REGULAR, 26, 0, 640, 352, ALIGN_CENTER, ui_style.quiet, says);
        if (since_screen > .6f && ui_press(B_AGAIN, (Rect){530, 400, 220, 66}, text_get("again"), true)) {
            sound_play(S_PRESS, .8f, 1);
            begin();
        }
    }
}

/** @brief Every picture. */
static void frame(void) {
    float dt = SDL_min(input.dt, 1 / 30.f);
    since_screen += dt;
    screen_effects.shake = SDL_max(screen_effects.shake - dt * 50, 0);
    screen_effects.split = SDL_max(screen_effects.split - dt * 2.2f, 0);
    screen_effects.bloom = .75f;
    screen_effects.bloom_from = .35f;
    if (stage == ON_PLAY && (stop -= dt) <= 0) {
        played += dt;
        safe = SDL_max(safe - dt, 0);
        if ((next_foe -= dt) <= 0) {
            for (int i = 0; i < 1 + (int)(played / 25); i++) { // first one by one, and then in groups
                add_foe();
            }
            next_foe = SDL_max(.95f - played * .008f, .42f);
        }
        move_ship(dt);
        move_shots(dt);
        if (stage == ON_PLAY) {
            move_foes(dt);
        }
    }
    particles_update(stage == ON_CHOICE ? dt * .2f : dt);
    draw_world();
    draw_over();
    game_quit = game_quit || input.back;
}

/** What the engine has to know about this game. */
static const Game NEON = {
    .name = "Neon",
    .id = "dev.cindie.neon",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .audio = {.sounds = SOUNDS, .sound_count = SDL_arraysize(SOUNDS)},
    .start = start,
    .frame = frame,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    settings_add("best", &best, 0, 1000000);
    return engine_run(&NEON, argc, argv);
}
