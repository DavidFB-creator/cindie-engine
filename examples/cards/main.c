/**
 * @file main.c
 * @brief A duel of cards, by turns: three points to spend in each one, and a golem that says what it is going to do.
 *
 * It shows another way of making a game: nothing depends on how fast you are, everything is drawn with soft shapes, and each card is a
 * layer, so that it can be tilted, shine and burn.
 */
#include "base/settings.h"
#include "base/text.h"
#include "draw/particles.h"
#include "draw/widgets.h"
#include "graphics/images.h"
#include "graphics/screen.h"
#include "rules/chance.h"
#include "run/door.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** How many cards are held at most. */
#define HAND 6
/** How many are taken in each turn. */
#define DRAWN 4
/** The points of a turn. */
#define POINTS 3
/** Size of a card. */
#define CARD_W 168.f
/** The same, downwards. */
#define CARD_H 232.f

/** @brief The effects, in the order of SOUNDS. */
enum { S_HOVER, S_PRESS, S_CHEER, S_HIT, S_HURT, S_POWER, S_LOSE };

/** The files of the effects. */
static const SoundFile SOUNDS[] = {
    {"hover"}, {"press", .vary = .06f}, {"cheer"}, {"hit", .vary = .1f}, {"hurt"}, {"power"}, {"lose"}};

/** @brief The buttons. */
enum { B_END = 1, B_AGAIN, B_CARD = 10 };

/** @brief A kind of card: what it costs and what it does. */
typedef struct {
    const char *name; ///< as a key of assets/lang; what it does is NAME_is
    int cost; ///< points
    int blow; ///< life that it takes from the golem
    int shield; ///< blows that it stops in this turn
    int heal; ///< life that it gives back
    int more; ///< cards that it brings
    Uint32 color; ///< its colour
} Kind;

/** @brief All of them. */
enum { SWORD, SHIELD, FIRE, LEAF, WIND, KIND_COUNT };

/** What each one does. */
static const Kind KINDS[KIND_COUNT] = {{"sword", 1, 6, 0, 0, 0, 0xD9583B}, {"shield", 1, 0, 6, 0, 0, 0x3F7CC4},
    {"fire", 2, 14, 0, 0, 0, 0xE39A2D}, {"leaf", 1, 0, 0, 4, 1, 0x4E9B63}, {"wind", 0, 2, 0, 0, 1, 0x7D6BB5}};
/** The deck with which one starts. */
static const int DECK[] = {SWORD, SWORD, SWORD, SWORD, SHIELD, SHIELD, SHIELD, FIRE, LEAF, WIND};

/** What comes out of a blow. */
static const ParticleKind CHIPS = {.spread = 2 * PI,
    .speed_low = 120,
    .speed_high = 520,
    .gravity = 900,
    .drag = .5f,
    .life_low = .3f,
    .life_high = .7f,
    .size_from = 13,
    .size_to = 2,
    .from = {214, 203, 184, 255},
    .to = {120, 110, 100, 255}};

/** @brief What the game is doing. */
typedef enum { ON_TURN, ON_GOLEM, ON_WON, ON_LOST } Stage;

/** @brief A card in the hand. */
typedef struct {
    bool here; ///< this place is taken
    int kind; ///< which one
    Spring x; ///< where it is
    Spring y; ///< the same, downwards
    Spring turn; ///< how it is turned, in radians
    Spring up; ///< how much it is lifted, from 0 to 1
    float played; ///< seconds since it was played, or 0 if it has not been
} Card;

static Stage stage; ///< what the game is doing
static Card hand[HAND]; ///< the cards
static Bag deck; ///< what is left to take
static int life; ///< of whoever plays
static int foe_life; ///< of the golem
static int shield; ///< blows that are still stopped in this turn
static int foe_shield; ///< the same, for the golem
static int points; ///< to spend in this turn
static int plan; ///< what the golem is going to do: see PLANS
static int blow_next; ///< how strong the next blow of the golem is, for the door
static int turn; ///< how many there have been
static float late_life; ///< for the bar of whoever plays
static float late_foe; ///< for that of the golem
static float waits; ///< seconds until what comes next
static float since_end; ///< seconds since it was won or lost
static Spring shaken; ///< the golem, after a blow
static float flash; ///< the same, in white
static unsigned seed = 1; ///< where chance is
static int test_seed = 7; ///< where it starts in a test

/** Life of whoever plays, and of the golem. */
#define LIFE 40
/** The same. */
#define FOE_LIFE 84
/** What the golem does, turn after turn: blow, shield. */
static const int PLANS[][2] = {{7, 0}, {5, 5}, {12, 0}, {0, 10}};

/** @brief Takes some cards. They come from the deck, on the left. */
static void take(int count) {
    for (int i = 0; i < HAND && count > 0; i++) {
        if (!hand[i].here) {
            hand[i] = (Card){
                .here = true, .kind = DECK[bag_take(&deck, SDL_arraysize(DECK), &seed)], .x = {-120, 0}, .y = {700, 0}};
            count--;
        }
    }
}

/** @brief How strong its next blow is: more and more, so that nobody can only cover. */
static int golem_blow(void) {
    return PLANS[plan][0] ? PLANS[plan][0] + turn - 1 : 0;
}

/** @brief A new turn. */
static void new_turn(void) {
    stage = ON_TURN;
    points = POINTS;
    shield = 0;
    plan = turn++ % (int)SDL_arraysize(PLANS);
    blow_next = golem_blow();
    take(DRAWN);
    ui_select(B_CARD);
}

/** @brief A new duel. */
static void begin(void) {
    SDL_zeroa(hand);
    SDL_zero(deck);
    particles_clear();
    life = LIFE;
    foe_life = FOE_LIFE;
    foe_shield = turn = 0;
    since_end = 0;
    seed = game_testing ? (unsigned)test_seed : (unsigned)SDL_rand_bits();
    new_turn();
}

/** @brief Once, when everything is open. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    ui_style = ui_style_from(color_hex(0xF6EBD9), color_hex(0x2F3A38), color_hex(0x1F5E52), color_hex(0xFFD36B));
    ui_style.radius = 18;
    door_whole("life", &life);
    door_whole("foe_life", &foe_life);
    door_whole("shield", &shield);
    door_whole("points", &points);
    door_whole("turn", &turn);
    door_whole("test_seed", &test_seed);
    door_whole("blow_next", &blow_next);
    door_action("begin", begin);
    begin();
}

/** @brief A blow, which the shield stops first. How much gets through. */
static int strike(int blow, int *stops, int *health) {
    int stopped = SDL_min(blow, *stops), through = blow - stopped;
    *stops -= stopped;
    *health = SDL_max(*health - through, 0);
    return through;
}

/** @brief The duel ends. */
static void finish(Stage how) {
    stage = how;
    since_end = 0;
    sound_play(how == ON_WON ? S_CHEER : S_LOSE, .8f, 1);
    door_note(how == ON_WON ? "the golem has fallen" : "the golem has won");
}

/** @brief Plays a card, if there are points for it. */
static void play_card(Card *card) {
    const Kind *kind = &KINDS[card->kind];
    if (kind->cost > points) {
        card->turn.speed += 6; // no
        sound_play(S_PRESS, .6f, .6f);
        return;
    }
    points -= kind->cost;
    card->played = .001f;
    shield += kind->shield;
    life = SDL_min(life + kind->heal, LIFE);
    sound_play(kind->blow ? S_HIT : S_POWER, .7f, kind->blow > 10 ? .7f : 1);
    if (kind->blow) {
        int through = strike(kind->blow, &foe_shield, &foe_life);
        shaken.speed += 4 + (float)through * .5f;
        flash = .12f;
        particles_throw(&CHIPS, 640, 210, 6 + through * 2);
        screen_effects.shake = settings.calm ? 0.f : 2 + (float)through * .6f;
    }
    take(kind->more);
    if (foe_life <= 0) {
        finish(ON_WON);
    }
}

/** @brief The golem does what it had said. */
static void golem_acts(void) {
    foe_shield = PLANS[plan][1];
    if (golem_blow()) {
        int through = strike(golem_blow(), &shield, &life);
        sound_play(through ? S_HURT : S_PRESS, .8f, through ? 1 : .6f);
        screen_effects.shake = settings.calm ? 0.f : 3 + (float)through;
        screen_effects.split = settings.calm || !through ? 0.f : .8f;
    }
    if (life <= 0) {
        finish(ON_LOST);
    } else {
        new_turn();
    }
}

/** @brief The drawing of a kind of card, in a square of 100 with its middle at 0, 0. */
static void draw_icon(int kind) {
    Color white = color_hex(0xFFF8EC), soft = color_fade(white, .55f);
    if (kind == SWORD) {
        draw_line(-22, 24, 26, -26, 11, white);
        draw_line(-28, 8, -8, 28, 9, soft);
        draw_line(-22, 24, -32, 34, 11, soft);
    } else if (kind == SHIELD) {
        draw_round_polygon((Vec2[]){{-26, -26}, {26, -26}, {24, 6}, {0, 32}, {-24, 6}}, 5, 10, white);
        draw_polygon((Vec2[]){{0, -30}, {30, -30}, {27, 8}, {0, 37}}, 4, soft);
    } else if (kind == FIRE) {
        draw_round_polygon((Vec2[]){{0, -36}, {22, 0}, {16, 26}, {-16, 26}, {-22, 2}}, 5, 12, white);
        draw_ellipse(0, 18, 12, 17, color_hex(0xE39A2D));
    } else if (kind == LEAF) {
        transform_push();
        transform_rotate(.7f);
        draw_ellipse(0, -4, 18, 34, white);
        draw_line(0, -26, 0, 42, 5, soft);
        transform_pop();
    } else {
        Vec2 line[20];
        for (int i = 0; i < 3; i++) {
            int count = curve_quadratic(line, (Vec2){-36, -18 + 20 * (float)i}, (Vec2){10, -34 + 20 * (float)i},
                (Vec2){32 - 9 * (float)i, -8 + 20 * (float)i}, 19);
            draw_stroke(line, count, 9, i == 1 ? white : soft);
        }
    }
}

/** @brief A card, as an image. */
static Image card_image(int which) {
    const Kind *kind = &KINDS[which];
    char key[24], cost[4];
    SDL_snprintf(key, sizeof key, "%s_is", kind->name);
    SDL_snprintf(cost, sizeof cost, "%d", kind->cost);
    layer_begin(CARD_W, CARD_H);
    draw_rect(0, 0, CARD_W, CARD_H, 16, color_hex(0xFFF8EC));
    draw_rect(8, 8, CARD_W - 16, 118, 11, color_hex(kind->color));
    draw_circle(CARD_W / 2, 67, 50, color_fade(COLOR_WHITE, .16f));
    transform_push();
    transform_move(CARD_W / 2, 67);
    draw_icon(which);
    transform_pop();
    draw_circle(26, 26, 19, color_hex(0xFFF8EC));
    text_draw(FONT_BOLD, 25, 0, 26, 26, ALIGN_CENTER, color_hex(kind->color), cost);
    text_draw(FONT_BOLD, 21, 0, CARD_W / 2, 147, ALIGN_CENTER, ui_style.letters, text_get(kind->name));
    text_block(FONT_REGULAR, 16, CARD_W / 2, 163, CARD_W - 22, ALIGN_CENTER, ui_style.quiet, text_get(key), -1);
    return layer_end();
}

/** @brief The cards of the hand, open like a fan. */
static void draw_hand(void) {
    int count = 0, at = 0, lifted = -1;
    float apart; // how far each one is from the next: with few, all of them are read
    for (int i = 0; i < HAND; i++) {
        count += hand[i].here && !hand[i].played;
    }
    apart = SDL_min(CARD_W + 8, 800 / (float)SDL_max(count, 1));
    for (int pass = 0; pass < 2; pass++) { // the one that is looked at goes the last, over the others
        at = 0;
        for (int i = 0; i < HAND; i++) {
            Card *card = &hand[i];
            if (!card->here) {
                continue;
            }
            float from = (float)at - (float)(count - 1) / 2, hot = 0;
            if (!card->played) {
                at++;
            }
            if (pass == 0) {
                Rect area = {640 + from * apart - 69, 478, 138, 242};
                bool hit = !card->played && stage == ON_TURN && ui_area(B_CARD + i, area, &hot, NULL);
                if (!card->played && stage == ON_TURN) {
                    ui_name(B_CARD + i, text_get(KINDS[card->kind].name));
                }
                lifted = hot > .5f ? i : lifted;
                float x = card->played ? 640 : 640 + from * apart, y = card->played ? 330 : 606 + from * from * 9;
                spring_move(&card->x, x, 190, 24, input.dt);
                spring_move(&card->y, y, 190, 24, input.dt);
                spring_move(
                    &card->turn, card->played ? 0 : from * .07f * (1 - SDL_clamp(hot, 0, 1)), 260, 14, input.dt);
                spring_move(&card->up, hot, 420, 26, input.dt);
                if (hit) {
                    play_card(card);
                }
                if (card->played && (card->played += input.dt) > .75f) {
                    card->here = false;
                }
            }
            if (!card->here || (pass == 0) == (lifted == i || card->played > 0)) {
                continue;
            }
            float big = 1 + .2f * card->up.value,
                  burnt = card->played ? SDL_clamp((card->played - .25f) / .5f, 0, 1) : 0;
            ImageStyle style = {.effect = card->played ? EFFECT_DISSOLVE : EFFECT_NONE,
                .amount = burnt,
                .color = color_hex(0xFFB347),
                .seed = (float)i,
                .tilt_x = settings.calm || input.using_keys
                              ? 0
                              : (input.mouse.x - card->x.value) * .0022f * SDL_clamp(card->up.value, 0, 1)};
            if (KINDS[card->kind].cost > points && !card->played) {
                style.tint = color_hex(0xB9B4AC);
            }
            Image image = card_image(card->kind);
            transform_push();
            transform_move(card->x.value, card->y.value - 62 * card->up.value);
            transform_rotate(card->turn.value);
            transform_scale(big, big);
            Rect area = {-CARD_W / 2, -CARD_H / 2, CARD_W, CARD_H};
            image_draw_as(image, (Rect){area.x + 3, area.y + 8, area.w, area.h},
                (ImageStyle){.tint = {0, 0, 0, 255}, .opacity = .22f * (1 - burnt) + .001f});
            image_draw_as(image, area, style);
            transform_pop();
        }
    }
}

/** @brief The golem: some stones that breathe. */
static void draw_golem(void) {
    float breathes = settings.calm ? 0 : SDL_sinf(input.time * 2) * 4,
          gone = stage == ON_WON ? SDL_clamp(since_end / 1.2f, 0, 1) : 0;
    Color stone = color_hex(0x8E9C93), dark = color_hex(0x6B7A73), moss = color_hex(0x6FA35A);
    layer_begin(420, 330);
    draw_round_polygon((Vec2[]){{60, 170 + breathes}, {100, 150 + breathes}, {112, 250}, {64, 262}}, 4, 26, dark);
    draw_round_polygon((Vec2[]){{320, 150 + breathes}, {360, 170 + breathes}, {356, 262}, {308, 250}}, 4, 26, dark);
    draw_round_polygon((Vec2[]){{130, 110 + breathes}, {290, 110 + breathes}, {276, 290}, {144, 290}}, 4, 40, stone);
    draw_round_polygon((Vec2[]){{160, 42 + breathes * 1.6f}, {262, 38 + breathes * 1.6f}, {270, 96 + breathes * 1.6f},
                           {152, 98 + breathes * 1.6f}},
        4, 34, stone);
    draw_round_polygon(
        (Vec2[]){{150, 30 + breathes * 1.6f}, {210, 20 + breathes * 1.6f}, {236, 34 + breathes * 1.6f}}, 3, 20, moss);
    draw_ellipse(250, 262, 34, 14, moss);
    bool blinks = SDL_fmodf(input.time, 3.4f) < .12f;
    for (int k = 0; k < 2; k++) {
        draw_ellipse(188 + 46 * (float)k, 74 + breathes * 1.6f, 9, blinks ? 1.5f : 11, color_hex(0xFFD36B));
    }
    draw_line(150, 190, 186, 214, 5, dark);
    draw_line(186, 214, 176, 246, 5, dark);
    Image image = layer_end();
    spring_move(&shaken, 0, 300, 12, input.dt);
    flash = SDL_max(flash - input.dt, 0);
    ImageStyle style = {.effect = flash > 0 && !settings.calm ? EFFECT_FLASH : EFFECT_NONE, .amount = .8f};
    if (gone > 0) {
        style = (ImageStyle){.effect = EFFECT_DISSOLVE, .amount = gone, .color = color_hex(0xFFD36B)};
    }
    draw_ellipse(640, 392, 170 * (1 - gone), 20 * (1 - gone), color_fade(COLOR_INK, .25f));
    image_draw_as(image, (Rect){430 + shaken.value * 26, 84, 420, 330}, style);
}

/** @brief A bar with its number and its shield. */
static void draw_health(Rect area, const char *name, int now, int most, int stops, float *late) {
    char says[32];
    SDL_snprintf(says, sizeof says, "%d/%d", now, most);
    text_draw(FONT_BOLD, 24, 0, area.x, area.y - 21, ALIGN_LEFT, color_hex(0xFFF8EC), name);
    text_draw(FONT_BOLD, 24, 0, area.x + area.w, area.y - 21, ALIGN_RIGHT, color_hex(0xFFF8EC), says);
    ui_bar(area, (float)now / (float)most, late, color_hex(0xD9583B));
    if (stops) {
        SDL_snprintf(says, sizeof says, "%d", stops);
        draw_circle(area.x + area.w + 28, area.y + area.h / 2, 19, color_hex(0x3F7CC4));
        text_draw(FONT_BOLD, 21, 0, area.x + area.w + 28, area.y + area.h / 2, ALIGN_CENTER, COLOR_WHITE, says);
    }
}

/** @brief What the golem is going to do: whoever plays can always know. */
static void draw_plan(void) {
    char says[64];
    const int next[2] = {golem_blow(), PLANS[plan][1]};
    if (next[0] && next[1]) {
        SDL_snprintf(says, sizeof says, "%s %d · %s %d", text_get("hits"), next[0], text_get("covers"), next[1]);
    } else {
        SDL_snprintf(says, sizeof says, "%s %d", text_get(next[0] ? "hits" : "covers"), next[0] ? next[0] : next[1]);
    }
    float wide = text_width(FONT_BOLD, 21, 0, says) + 40;
    draw_rect(640 - wide / 2, 38, wide, 40, 20, color_hex(next[0] >= 10 ? 0xD9583B : 0xF6EBD9));
    text_draw(FONT_BOLD, 21, 0, 640, 58, ALIGN_CENTER, next[0] >= 10 ? COLOR_WHITE : ui_style.letters, says);
}

/** @brief Every picture. */
static void frame(void) {
    float dt = SDL_min(input.dt, 1 / 30.f);
    if (stage == ON_GOLEM && (waits -= dt) <= 0) {
        golem_acts();
    }
    since_end += dt;
    particles_update(dt);
    screen_effects.shake = SDL_max(screen_effects.shake - dt * 40, 0);
    screen_effects.split = SDL_max(screen_effects.split - dt * 2.4f, 0);

    draw_sharp_rect(view_area.x, view_area.y, view_area.w, view_area.h, color_hex(0x2B7566));
    draw_ellipse(640, 420, 760, 330, color_hex(0x338775));
    draw_ellipse(640, 420, 520, 210, color_hex(0x3D9884));
    draw_golem();
    particles_draw();
    draw_health((Rect){880, 210, 250, 20}, text_get("golem"), foe_life, FOE_LIFE, foe_shield, &late_foe);
    draw_health((Rect){90, 210, 250, 20}, text_get("you"), life, LIFE, shield, &late_life);
    for (int i = 0; i < POINTS; i++) {
        draw_circle(106 + 42 * (float)i, 268, 15, i < points ? color_hex(0xFFD36B) : color_fade(COLOR_INK, .25f));
    }
    if (stage == ON_TURN || stage == ON_GOLEM) {
        draw_plan();
        draw_hand();
        ui_style.size = 21;
        ui_block(stage != ON_TURN);
        if (ui_press(B_END, (Rect){1066, 420, 164, 58}, text_get("end"), true)) {
            for (int i = 0; i < HAND; i++) {
                hand[i].here = hand[i].here && hand[i].played;
            }
            stage = ON_GOLEM;
            waits = .7f;
            sound_play(S_PRESS, .7f, 1);
        }
        ui_block(false);
    } else {
        draw_hand();
        const char *title = text_get(stage == ON_WON ? "won" : "lost");
        text_draw(FONT_BOLD, 84, 0, 640, 480, ALIGN_CENTER,
            color_fade(color_hex(0xFFF8EC), appear(since_end, .6f, .4f)), title);
        if (since_end > 1.1f && ui_press(B_AGAIN, (Rect){530, 560, 220, 66}, text_get("again"), true)) {
            sound_play(S_PRESS, .8f, 1);
            begin();
        }
    }
    game_quit = game_quit || input.back;
}

/** What the engine has to know about this game. */
static const Game CARDS = {
    .name = "Cards",
    .id = "dev.cindie.cards",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .audio = {.sounds = SOUNDS, .sound_count = SDL_arraysize(SOUNDS)},
    .start = start,
    .frame = frame,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    return engine_run(&CARDS, argc, argv);
}
