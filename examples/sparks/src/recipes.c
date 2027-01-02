/**
 * @file recipes.c
 * @brief Twenty effects. What hurts is drawn first and with hard edges; what only makes it nicer goes under, darker and softer.
 */
#include "recipes.h"
#include "audio/audio.h"
#include "base/random.h"
#include "base/settings.h"
#include "draw/particles.h"
#include "graphics/images.h"
#include "graphics/screen.h"
#include "stage.h"

/** Seconds between two flashes of the whole screen: three in one second are too many for some people. */
#define FLASH_APART .34f
/** Where a blow lands. */
#define BLOW_X (DUMMY_X - 24)
/** The same, downwards. */
#define BLOW_Y (FLOOR - 62)
/** Where things happen when there is nobody in them. */
#define MIDDLE 630.f

/** Just lit. */
#define HOT color_hex(0xFFF3B0)
/** A bit later. */
#define WARM color_hex(0xFFC93C)
/** Going out. */
#define EMBER color_hex(0xF07A28)
/** Nearly out. */
#define COAL color_hex(0xA83A24)
/** Water, and what is cold. */
#define WATER color_hex(0x8FD3F0)
/** What heals. */
#define GOOD color_hex(0x7BE08A)
/** What is not of this world. */
#define MAGIC color_hex(0xC9A6FF)
/** What poisons. */
#define BAD color_hex(0xB04BC9)

static Image soft; ///< a stain of light: smoke and fire
static Image dot; ///< a round bit, with its edge
static float now; ///< seconds since the effect began
static float before; ///< and in the picture before
static float always; ///< the same without ever going back, for what goes on all the time
static float owed; ///< part of a bit that what goes on all the time has still to throw

// ---------- what they are made of

/** A hit: away from who hits. */
static const ParticleKind SPARK = {.spread = 1.6f,
    .speed_low = 150,
    .speed_high = 450,
    .drag = .97f,
    .life_low = .12f,
    .life_high = .28f,
    .size_from = 11,
    .size_to = 2,
    .from = {255, 243, 176, 255},
    .to = {240, 122, 40, 255},
    .image = &dot,
    .above = true};
/** A big one: further, and for longer. */
static const ParticleKind BIG_SPARK = {.spread = 1.9f,
    .speed_low = 200,
    .speed_high = 800,
    .drag = .97f,
    .life_low = .2f,
    .life_high = .42f,
    .size_from = 16,
    .size_to = 2,
    .from = {255, 243, 176, 255},
    .to = {240, 122, 40, 255},
    .image = &dot,
    .above = true};
/** An explosion: to all sides, and it brakes hard. */
static const ParticleKind BLAST = {.spread = 2 * PI,
    .speed_low = 250,
    .speed_high = 900,
    .drag = .98f,
    .life_low = .25f,
    .life_high = .5f,
    .size_from = 15,
    .size_to = 2,
    .from = {255, 220, 120, 255},
    .to = {200, 70, 36, 255},
    .image = &dot,
    .above = true};
/** What an explosion leaves. */
static const ParticleKind SMOKE = {.angle = -PI / 2,
    .spread = 2 * PI,
    .speed_low = 60,
    .speed_high = 300,
    .gravity = -60,
    .drag = .95f,
    .life_low = .6f,
    .life_high = 1.1f,
    .size_from = 50,
    .size_to = 120,
    .from = {92, 96, 112, 220},
    .to = {84, 96, 122, 0},
    .image = &soft};
/** The smoke of a chimney. */
static const ParticleKind COLUMN = {.angle = -PI / 2,
    .spread = .5f,
    .speed_low = 30,
    .speed_high = 70,
    .gravity = -40,
    .life_low = 1.1f,
    .life_high = 1.8f,
    .size_from = 26,
    .size_to = 96,
    .from = {205, 212, 226, 190},
    .to = {150, 165, 190, 0},
    .image = &soft};
/** The floor, when somebody jumps or lands. */
static const ParticleKind DUST = {.angle = -PI / 2,
    .spread = 2.8f,
    .speed_low = 50,
    .speed_high = 190,
    .drag = .93f,
    .life_low = .28f,
    .life_high = .5f,
    .size_from = 17,
    .size_to = 4,
    .from = {170, 188, 212, 235},
    .to = {120, 140, 170, 60},
    .image = &dot};
/** Fire: it goes up quicker and quicker. */
static const ParticleKind FLAME = {.angle = -PI / 2,
    .spread = .7f,
    .speed_low = 30,
    .speed_high = 90,
    .gravity = -190,
    .life_low = .4f,
    .life_high = .75f,
    .size_from = 62,
    .size_to = 8,
    .from = {255, 140, 40, 120},
    .to = {190, 50, 30, 60},
    .image = &soft,
    .light = true};
/** Water, which falls again. */
static const ParticleKind DROP = {.angle = -PI / 2,
    .spread = 1.3f,
    .speed_low = 190,
    .speed_high = 470,
    .gravity = 1100,
    .life_low = .4f,
    .life_high = .75f,
    .size_from = 11,
    .size_to = 4,
    .from = {235, 250, 255, 255},
    .to = {111, 190, 226, 255},
    .image = &dot,
    .above = true};
/** Something good. */
static const ParticleKind GLINT = {.spread = 2 * PI,
    .speed_low = 120,
    .speed_high = 340,
    .drag = .95f,
    .life_low = .25f,
    .life_high = .45f,
    .size_from = 11,
    .size_to = 0,
    .from = {255, 246, 200, 255},
    .to = {255, 201, 60, 255},
    .image = &dot,
    .above = true};
/** What the dummy was made of. */
static const ParticleKind STRAW = {.angle = -1.1f,
    .spread = 2.6f,
    .speed_low = 140,
    .speed_high = 520,
    .gravity = 900,
    .drag = .7f,
    .life_low = .45f,
    .life_high = .9f,
    .size_from = 19,
    .size_to = 5,
    .from = {224, 186, 110, 255},
    .to = {140, 107, 69, 255},
    .image = &dot,
    .above = true};
/** Bits of magic. */
static const ParticleKind MOTE = {.angle = -PI / 2,
    .spread = .6f,
    .speed_low = 60,
    .speed_high = 260,
    .drag = .9f,
    .life_low = .2f,
    .life_high = .45f,
    .size_from = 10,
    .size_to = 1,
    .from = {240, 228, 255, 255},
    .to = {160, 120, 240, 255},
    .image = &dot,
    .above = true};

/** @brief An image of a circle: of light, that fades away from its middle, or a whole one. */
static Image make_round(bool fades) {
    enum { SIDE = 64 };

    static Uint8 pixels[SIDE * SIDE * 4];
    for (int i = 0; i < SIDE * SIDE; i++) {
        float x = ((float)(i % SIDE) - 31.5f) / 31, y = ((float)(i / SIDE) - 31.5f) / 31,
              far = SDL_sqrtf(x * x + y * y),
              much = fades ? SDL_max(1 - far * far, 0) : SDL_clamp((1 - far) * 12, 0, 1);
        pixels[i * 4] = pixels[i * 4 + 1] = pixels[i * 4 + 2] = 255;
        pixels[i * 4 + 3] = (Uint8)(255 * (fades ? much * much : much));
    }
    return image_from_pixels(pixels, SIDE, SIDE, false);
}

void recipes_start(void) {
    soft = make_round(true);
    dot = make_round(false);
}

void recipes_begin(void) {
    now = 0;
    before = -1;
    owed = 0;
}

float recipes_time(void) {
    return now;
}

// ---------- tools

/** @brief Is this the picture where that moment goes by? */
static bool passes(float when) {
    return before < when && now >= when;
}

/** @brief How far something has got that begins at a moment and lasts a while, from 0 to 1. */
static float part(float from, float length) {
    return SDL_clamp((now - from) / length, 0, 1);
}

/** @brief Is it happening now? */
static bool during(float from, float length) {
    return now >= from && now < from + length;
}

/** @brief Some of something that goes on all the time, as many as there have to be in a second. */
static void pour(const ParticleKind *kind, float x, float y, float wide, float a_second, float dt) {
    for (owed += a_second * dt * (settings.calm ? .4f : 1); owed >= 1; owed--) {
        particles_throw(kind, x + random_between(-wide, wide), y, 1);
    }
}

/** @brief A ring that opens quickly, and gets thinner until it is not there. */
static void ring(float x, float y, float from, float to, float thick, float begins, float length, Color color) {
    if (during(begins, length)) {
        float t = ease(EASE_OUT, part(begins, length));
        draw_ring(x, y, from + (to - from) * t, SDL_max(thick * (1 - t), 1), color);
    }
}

/** @brief A star with that many points, for an instant: a blow, or the mouth of a cannon. */
static void star(float x, float y, float radius, int points, float turn, Color color) {
    for (int i = 0; i < points; i++) {
        float a = turn + 2 * PI * (float)i / (float)points, wide = .42f;
        const Vec2 POINT[] = {{x + SDL_cosf(a) * radius, y + SDL_sinf(a) * radius},
            {x + SDL_cosf(a + wide) * radius * .36f, y + SDL_sinf(a + wide) * radius * .36f}, {x, y},
            {x + SDL_cosf(a - wide) * radius * .36f, y + SDL_sinf(a - wide) * radius * .36f}};
        draw_polygon(POINT, 4, color);
    }
}

/** @brief The dummy is hit. It goes white for an instant, and never twice in a third of a second. */
static void hit_dummy(float hard) {
    dummy_lean.speed += hard;
    sound_play(S_HIT, .6f, hard > 6 ? .75f : 1.1f);
}

/** @brief White for an instant after a moment. */
static void white_after(float when) {
    stage.dummy_white = during(when, .07f) && !settings.calm ? .9f : 0;
}

/** @brief The screen trembles from a moment on, less and less. */
static void tremble(float when, float much) {
    screen_effects.shake = during(when, .4f) ? much * (1 - part(when, .4f)) * (1 - part(when, .4f)) : 0;
}

// ---------- blows

/** @brief A hit: what it throws, and what it does to the yard. */
static void light_step(float dt) {
    (void)dt;
    stage.hero.x =
        NEAR + 26 * ease(EASE_OUT, part(.05f, .05f)) * (1 - part(.2f, .15f)) - 6 * part(0, .05f) * (now < .05f);
    if (passes(.06f)) {
        particles_throw(&SPARK, BLOW_X, BLOW_Y, 8);
        hit_dummy(4);
    }
    white_after(.06f);
}

/** @brief A hit: what is over everybody. */
static void light_over(void) {
    if (during(.06f, .06f)) {
        star(BLOW_X, BLOW_Y, 34, 4, .5f, HOT);
    }
}

/** @brief A big hit: what it throws, and what it does to the yard. */
static void heavy_step(float dt) {
    (void)dt;
    stage.hero.x =
        NEAR - 14 * part(0, .12f) * (now < .14f) + 44 * ease(EASE_OUT, part(.14f, .05f)) * (1 - part(.4f, .25f));
    if (passes(.16f)) {
        particles_throw(&BIG_SPARK, BLOW_X, BLOW_Y, 20);
        particles_throw(&DUST, DUMMY_X + 20, FLOOR, 6);
        hit_dummy(9);
    }
    white_after(.16f);
    tremble(.16f, 9);
    stage.push.x = settings.calm ? 0.f : 14 * (1 - part(.16f, .14f)) * (now > .16f);
}

/** @brief A big hit: what is over everybody. */
static void heavy_over(void) {
    ring(BLOW_X, BLOW_Y, 12, 92, 16, .16f, .16f, HOT);
    if (during(.16f, .07f)) {
        star(BLOW_X, BLOW_Y, 78, 5, .3f, COLOR_WHITE);
    }
}

/** When the shot of the third one arrives. */
#define ARRIVES .42f
/** Where it comes out. */
#define MOUTH_X (HERO_X + 42)

/** @brief A shot: what it throws, and what it does to the yard. */
static void shot_step(float dt) {
    (void)dt;
    stage.hero.x = -8 * (1 - part(.06f, .15f)) * (now > .06f);
    if (passes(.06f)) {
        sound_play(S_SHOOT, .5f, 1);
    }
    if (passes(ARRIVES)) {
        particles_throw(&SPARK, BLOW_X, BLOW_Y + 14, 8);
        hit_dummy(3);
    }
    white_after(ARRIVES);
}

/** @brief A shot: what is over everybody. */
static void shot_over(void) {
    if (during(.06f, .05f)) {
        star(MOUTH_X + 8, BLOW_Y + 14, 30, 4, 0, HOT);
    }
    if (now > .06f && now < ARRIVES) { // dark outside and light inside: it is seen over anything
        float x = MOUTH_X + (BLOW_X - MOUTH_X) * part(.06f, ARRIVES - .06f);
        draw_line(x - 34, BLOW_Y + 14, x, BLOW_Y + 14, 7, color_fade(WATER, .45f));
        draw_circle(x, BLOW_Y + 14, 12, color_hex(0x1E3A66));
        draw_circle(x, BLOW_Y + 14, 8, color_hex(0xE8FAFF));
    }
}

/** When the bomb goes off. */
#define BANG .7f

/** @brief An explosion: what it throws, and what it does to the yard. */
static void explosion_step(float dt) {
    (void)dt;
    if (passes(BANG)) {
        particles_throw(&BLAST, MIDDLE + 90, FLOOR - 24, settings.calm ? 8 : 24);
        sound_play(S_BOOM, .7f, 1);
        dummy_lean.speed += 5;
    }
    if (passes(BANG + .04f)) {
        particles_throw(&SMOKE, MIDDLE + 90, FLOOR - 34, settings.calm ? 4 : 11);
    }
    tremble(BANG, 12);
}

/** @brief An explosion: what is under everybody. */
static void explosion_under(void) {
    if (now >= BANG) { // what is left on the floor says where it was
        draw_ellipse(MIDDLE + 90, FLOOR + 10, 74, 9, color_fade(color_hex(0x1D2438), .8f * (1 - part(1.5f, .5f))));
    }
}

/** @brief An explosion: what is over everybody. */
static void explosion_over(void) {
    float x = MIDDLE + 90, y = FLOOR - 24;
    if (now < BANG) { // how far it will reach is said before, and it is what hurts
        draw_ring(x, y, 104, 3, color_fade(EMBER, .35f + .6f * part(0, BANG)));
        draw_circle(x, y, 20 + 3 * SDL_sinf(now * now * 60), color_hex(0x232A45));
        draw_circle(x + 15, y - 21, 5, now * 8 - (float)(int)(now * 8) < .5f || settings.calm ? WARM : EMBER);
    }
    if (during(BANG, .07f)) {
        draw_circle(x, y, 84, settings.calm ? WARM : color_hex(0xFFFBE0));
    }
    ring(x, y, 50, 124, 26, BANG, .2f, WARM);
}

/** @brief Somebody who falls: what it throws, and what it does to the yard. */
static void fall_step(float dt) {
    (void)dt;
    if (passes(.35f)) {
        particles_throw(&STRAW, DUMMY_X, FLOOR - 50, 22);
        particles_throw(&DUST, DUMMY_X, FLOOR, 8);
        sound_play(S_HIT, .7f, .7f);
        sound_play(S_LAND, .6f, .8f);
    }
    if (passes(.05f)) {
        hit_dummy(4);
    }
    stage.hero.x = NEAR + 26 * ease(EASE_OUT, part(.0f, .05f)) * (1 - part(.3f, .2f));
    stage.dummy_white = during(.28f, .07f) && !settings.calm ? 1 : 0;
    stage.dummy_seen = now < .35f ? 1 : part(1.55f, .2f);
}

/** @brief Somebody who falls: what is over everybody. */
static void fall_over(void) {
    ring(DUMMY_X, FLOOR - 50, 20, 70, 12, .35f, .14f, HOT);
}

/** @brief Being hurt: what it throws, and what it does to the yard. */
static void hurt_step(float dt) {
    (void)dt;
    float back = ease(EASE_OUT, part(.4f, .18f)) * (1 - part(.9f, .3f));
    stage.hero.x = -44 * back;
    stage.hero.y = -22 * SDL_sinf(PI * part(.4f, .2f));
    stage.dark = .35f * (now >= .4f) * (1 - part(.5f, .4f));
    if (passes(.4f)) {
        sound_play(S_HURT, .8f, 1);
    }
    screen_effects.split = now >= .4f && !settings.calm ? .8f * (1 - part(.4f, .25f)) : 0;
    tremble(.4f, 14);
    bool blinks = now > .65f && now < 1.5f && SDL_fmodf(now, .36f) < .12f; // safe for a while, and it is seen
    stage.hero_seen = blinks ? .45f : 1;
}

/** @brief Being hurt: what is over everybody. */
static void hurt_over(void) {
    if (now < .4f) {
        float x = DUMMY_X - 90 + (HERO_X + 34 - DUMMY_X + 90) * part(0, .4f), y = FLOOR - 50;
        draw_circle(x, y, 15, color_hex(0x5B1038));
        draw_circle(x, y, 11, color_hex(0xFF5C8A));
        draw_circle(x, y, 5, color_hex(0xFFE3EC));
    }
    if (during(.4f, .08f)) {
        star(HERO_X + 24, FLOOR - 50, 46, 6, .2f, color_hex(0xFFE3EC));
    }
}

// ---------- moving

/** @brief A jump: what it throws, and what it does to the yard. */
static void dust_step(float dt) {
    (void)dt;
    float up = part(.15f, .5f);
    stage.hero.y = -130 * (1 - (2 * up - 1) * (2 * up - 1));
    if (passes(.15f)) {
        particles_throw(&DUST, HERO_X, FLOOR, 4);
        sound_play(S_JUMP, .5f, 1);
    }
    if (passes(.65f)) { // it falls harder than it goes up, and it opens to both sides
        particles_throw(&DUST, HERO_X - 18, FLOOR, 5);
        particles_throw(&DUST, HERO_X + 18, FLOOR, 5);
        sound_play(S_LAND, .6f, 1);
    }
}

/** How far the hero dashes. */
#define DASH 300.f

/** @brief A dash: what it throws, and what it does to the yard. */
static void dash_step(float dt) {
    (void)dt;
    stage.hero.x = DASH * part(.15f, .16f) * (1 - ease(EASE_BOTH, part(1, .35f)));
    if (passes(.15f)) {
        particles_throw(&DUST, HERO_X - 16, FLOOR - 4, 6);
        sound_play(S_JUMP, .5f, 1.5f);
    }
}

/** @brief A dash: what is under everybody. */
static void dash_under(void) {
    for (int i = 0; i < 4; i++) { // where it has been, in one colour and paler and paler
        float when = .15f + .04f * (float)i, old = part(when, .28f);
        if (now >= when && old < 1) {
            stage_hero(HERO_X + DASH * (float)i / 4, FLOOR, .75f * (1 - old), color_hex(0x9BE8E0));
        }
    }
}

/** @brief Going from one place to another: what it throws, and what it does to the yard. */
static void teleport_step(float dt) {
    (void)dt;
    bool away = now >= .6f && now < 1.5f;
    stage.hero.x = away ? 230 : 0;
    float closes = part(.45f, .15f), opens = part(.6f, .2f);
    stage.hero_wide = now < .6f ? 1 - closes : SDL_max(ease(EASE_BACK, opens), .02f);
    stage.hero_seen = 1;
    if (now >= 1.5f) {
        stage.hero_wide = SDL_max(part(1.5f, .2f), .02f);
    }
    if (passes(.45f)) {
        particles_throw(&MOTE, HERO_X, FLOOR - 20, 10);
        sound_play(S_POWER, .5f, .8f);
    }
    if (passes(.6f)) {
        particles_throw(&MOTE, HERO_X + 230, FLOOR - 20, 12);
        sound_play(S_POWER, .5f, 1.3f);
    }
}

/** @brief Going from one place to another: what is over everybody. */
static void teleport_over(void) {
    float x = HERO_X + 230;
    if (now < .6f) { // where one comes out is seen before
        float t = part(0, .6f);
        draw_ring(x, FLOOR - 2, 8 + 26 * t, 3, color_fade(MAGIC, .3f + .6f * t));
    }
    for (int i = 0; i < 2; i++) {
        float from = i ? .58f : .45f, t = part(from, .18f);
        if (during(from, .18f)) {
            float wide = i ? 60 * (1 - t) : 14 + 46 * (1 - t);
            draw_rect((i ? x : HERO_X) - wide / 2, FLOOR - 170, wide, 170, SDL_min(wide / 2, 12),
                color_fade(MAGIC, .85f * (1 - t * .6f)));
        }
    }
}

// ---------- what is good, and what is bad

/** @brief Something picked up: what it throws, and what it does to the yard. */
static void coin_step(float dt) {
    (void)dt;
    stage.hero.y = -70 * SDL_sinf(PI * part(.15f, .5f));
    if (passes(.38f)) {
        particles_throw(&GLINT, HERO_X, FLOOR - 190, 12);
        sound_play(S_COIN, .6f, 1);
    }
}

/** @brief Something picked up: what is over everybody. */
static void coin_over(void) {
    float y = FLOOR - 190;
    if (now < .38f) {
        float wide = .45f + .55f * SDL_fabsf(SDL_cosf(always * 4));
        draw_ellipse(HERO_X, y + 2, 17 * wide, 18, color_hex(0xA86A1C));
        draw_ellipse(HERO_X, y, 16 * wide, 17, WARM);
        draw_ellipse(HERO_X, y, 9 * wide, 10, color_hex(0xFFE08A));
    }
    ring(HERO_X, y, 14, 46, 9, .38f, .2f, HOT);
    if (now > .38f && now < 1) { // what it has given, going up, where it was picked up
        float t = part(.38f, .6f);
        text_draw(FONT_BOLD, 34, 0, HERO_X, y - 34 * ease(EASE_OUT, t), ALIGN_CENTER,
            color_fade(COLOR_WHITE, SDL_min((1 - t) * 3, 1)), "+1");
    }
}

/** @brief Healing: what it throws, and what it does to the yard. */
static void heal_step(float dt) {
    (void)dt;
    if (passes(.1f)) {
        sound_play(S_POWER, .5f, 1);
    }
}

/** @brief Healing: what is over everybody. */
static void heal_over(void) {
    for (int i = 0; i < 8; i++) { // crosses: they are not taken for a blow, also without colours
        float from = .1f + .06f * (float)i, t = part(from, .8f), side = (float)((i * 5) % 8) - 3.5f;
        if (!during(from, .8f)) {
            continue;
        }
        float x = HERO_X + side * 13, y = FLOOR - 24 - 92 * ease(EASE_OUT, t),
              arm = 9 * SDL_sinf(PI * SDL_min(t + .2f, 1));
        Color color = color_fade(color_mix(GOOD, COLOR_WHITE, t), SDL_min((1 - t) * 3, 1));
        draw_rect(x - arm, y - arm / 3, 2 * arm, arm * .67f, 1, color);
        draw_rect(x - arm / 3, y - arm, arm * .67f, 2 * arm, 1, color);
    }
    ring(HERO_X, FLOOR - 46, 62, 20, 7, .0f, .2f, GOOD);
}

/** @brief A pool of poison: what it throws, and what it does to the yard. */
static void poison_step(float dt) {
    (void)dt;
    if (passes(.1f)) {
        sound_play(S_POWER, .35f, .5f);
    }
}

/** @brief A pool of poison: what is over everybody. */
static void poison_over(void) {
    float x = MIDDLE, wide = 120;
    draw_ellipse(x, FLOOR + 12, wide + 5, 19, color_hex(0xE7A3F5)); // its edge is where it begins to hurt
    draw_ellipse(x, FLOOR + 12, wide, 15, BAD);
    draw_ellipse(x - 16, FLOOR + 9, wide * .66f, 7, color_hex(0xC766DD));
    for (int i = 0; i < 7; i++) {
        float turn = SDL_fmodf(always * .8f + (float)i * .37f, 1), side = SDL_sinf((float)i * 2.4f) * wide * .8f,
              big = 4 + 9 * turn;
        if (turn < .86f) {
            draw_circle(x + side, FLOOR + 6 - 46 * turn, big, color_mix(BAD, color_hex(0x9BD65A), turn));
            draw_circle(x + side - big * .3f, FLOOR + 6 - 46 * turn - big * .3f, big * .28f, color_hex(0xF4E3FA));
        } else { // and it bursts
            draw_ring(x + side, FLOOR + 6 - 46 * .86f, 13 + 40 * (turn - .86f), 2, color_hex(0x9BD65A));
        }
    }
}

// ---------- magic

/** @brief Magic that is got ready: what it throws, and what it does to the yard. */
static void charge_step(float dt) {
    (void)dt;
    if (passes(.05f)) {
        sound_play(S_POWER, .4f, .7f);
    }
    if (passes(.9f)) {
        particles_throw(&MOTE, HERO_X + 46, FLOOR - 80, 10);
        sound_play(S_SHOOT, .6f, .7f);
    }
    if (passes(1.25f)) {
        particles_throw(&BIG_SPARK, BLOW_X, BLOW_Y, 14);
        hit_dummy(7);
    }
    white_after(1.25f);
}

/** @brief Magic that is got ready: what is over everybody. */
static void charge_over(void) {
    float x = HERO_X + 46, y = FLOOR - 80;
    for (int i = 0; i < 16 && now < .9f; i++) { // towards the inside: something is about to come out
        float from = .05f * (float)i, t = part(from, .32f), a = (float)i * 2.4f, far = 86 * (1 - t * t);
        if (during(from, .32f)) {
            draw_circle(x + SDL_cosf(a) * far, y + SDL_sinf(a) * far, 2.5f + 3 * t, color_mix(MAGIC, COLOR_WHITE, t));
        }
    }
    if (now < .9f) {
        float big = 20 * part(0, .9f);
        draw_circle(x, y, big + 4, color_fade(MAGIC, .7f));
        draw_circle(x, y, big * .7f, COLOR_WHITE);
    } else if (now < 1.25f) {
        float t = part(.9f, .35f), at = x + (BLOW_X - x) * t, high = y + (BLOW_Y - y) * t;
        for (int i = 4; i > 0; i--) {
            draw_circle(at - (float)i * 20, high, 20 - 4 * (float)i, color_fade(MAGIC, .6f - .12f * (float)i));
        }
        draw_circle(at, high, 24, color_hex(0x6A3FD0));
        draw_circle(at, high, 15, COLOR_WHITE);
    }
    ring(BLOW_X, BLOW_Y, 20, 100, 18, 1.25f, .18f, MAGIC);
}

/** When the beam comes out. */
#define BEAM .6f

/** @brief A beam: what it throws, and what it does to the yard. */
static void laser_step(float dt) {
    if (passes(.0f)) {
        sound_play(S_POWER, .3f, 1.6f);
    }
    if (passes(BEAM)) {
        sound_play(S_SHOOT, .7f, .5f);
        dummy_lean.speed += 5;
    }
    if (during(BEAM, .6f)) {
        pour(&SPARK, BLOW_X + 6, BLOW_Y, 2, 60, dt);
    }
    tremble(BEAM, 6);
}

/** @brief A beam: what is over everybody. */
static void laser_over(void) {
    float from = HERO_X + 40, to = BLOW_X + 8, y = BLOW_Y;
    if (now < BEAM) { // a thin line where it is going to be
        draw_line(from, y, to, y, 2, color_fade(color_hex(0xFF9FB8), .5f + .5f * part(0, BEAM)));
        return;
    }
    float opens = ease(EASE_OUT, part(BEAM, .05f)) * (1 - part(1.2f, .1f)), wide = 26 * opens;
    if (wide > .5f) {
        wide += settings.calm ? 0 : 2 * SDL_sinf(now * 70);
        draw_line(from, y, to, y, wide * 1.7f, color_fade(color_hex(0xFF4D7D), .45f));
        draw_line(from, y, to, y, wide, color_hex(0xFF7FA3));
        draw_line(from, y, to, y, wide * .55f, COLOR_WHITE);
        draw_circle(to, y, wide * 1.1f, COLOR_WHITE);
    }
}

// ---------- what goes on all the time

/** @brief Smoke that goes on: what it throws, and what it does to the yard. */
static void smoke_step(float dt) {
    pour(&COLUMN, MIDDLE, FLOOR - 62, 6, 11, dt);
}

/** @brief Smoke that goes on: what is over everybody. */
static void smoke_over(void) {
    draw_rect(MIDDLE - 20, FLOOR - 58, 40, 60, 5, color_hex(0x7A5648));
    draw_rect(MIDDLE - 26, FLOOR - 66, 52, 13, 4, color_hex(0x94695A));
}

/** @brief A fire: what it throws, and what it does to the yard. */
static void fire_step(float dt) {
    pour(&FLAME, MIDDLE, FLOOR - 22, 17, 34, dt);
}

/** @brief A fire: what is under everybody. */
static void fire_under(void) {
    image_draw_as(soft, (Rect){MIDDLE - 190, FLOOR - 200, 380, 300},
        (ImageStyle){.light = true,
            .tint = {150, 70, 20, 255},
            .opacity = settings.calm ? .5f : .5f + .06f * SDL_sinf(now * 9)});
    draw_line(MIDDLE - 32, FLOOR - 2, MIDDLE + 30, FLOOR - 14, 13, color_hex(0x5E4334));
    draw_line(MIDDLE + 32, FLOOR - 2, MIDDLE - 30, FLOOR - 14, 13, color_hex(0x6E4F3C));
    draw_ellipse(MIDDLE, FLOOR - 16, 30, 11, EMBER); // its base does not move: it is where it burns
    draw_ellipse(MIDDLE, FLOOR - 15, 18, 7, WARM);
}

/** @brief Something that falls in the water: what it throws, and what it does to the yard. */
static void splash_step(float dt) {
    (void)dt;
    if (passes(.45f)) {
        particles_throw(&DROP, MIDDLE, FLOOR + 6, 15);
        sound_play(S_LAND, .6f, 1.6f);
    }
}

/** @brief Something that falls in the water: what is over everybody. */
static void splash_over(void) {
    draw_ellipse(MIDDLE, FLOOR + 14, 130, 17, color_hex(0x4B8DB8));
    draw_ellipse(MIDDLE, FLOOR + 12, 122, 13, color_hex(0x62A9D2));
    if (now < .45f) {
        draw_circle(MIDDLE, FLOOR - 230 + 236 * part(0, .45f) * part(0, .45f), 12, color_hex(0x8894AE));
    }
    for (int i = 0; i < 2; i++) { // flat, because it is seen from the side
        float from = .45f + .12f * (float)i, t = ease(EASE_OUT, part(from, .55f));
        if (during(from, .55f)) {
            Vec2 wave[25];
            int n = curve_arc(wave, MIDDLE, FLOOR + 12, 12 + 96 * t, 2 + 9 * t, 0, 2 * PI, 24);
            draw_stroke(wave, n, 3 * (1 - t) + .6f, color_fade(COLOR_WHITE, 1 - t));
        }
    }
}

/** @brief A number between 0 and 1 that is always the same one for each thing. */
static float fixed(int i, int which) {
    float s = SDL_sinf((float)(i * 127 + which * 311) * 12.9898f) * 43758.547f;
    return s - SDL_floorf(s);
}

/** @brief What falls from the sky: lines or flakes that go round and round. They cost little, and are never too many. */
static void sky_falls(int count, float fall, float wind, bool flakes) {
    Rect v = view_area;
    float time = always;
    for (int i = 0; i < count; i++) {
        float deep = .5f + .5f * fixed(i, 0), high = FLOOR - v.y + 30,
              y = SDL_fmodf(fixed(i, 1) * high + time * fall * deep, high),
              x = SDL_fmodf(fixed(i, 2) * v.w + time * wind * deep + v.w * 4, v.w);
        if (flakes) {
            x += 14 * SDL_sinf(time * 1.3f + (float)i);
            draw_circle(v.x + x, v.y + y - 10, 1.5f + 3 * deep, color_fade(COLOR_WHITE, .3f + .55f * deep));
        } else {
            float length = 26 * deep, slope = wind / fall;
            draw_line(v.x + x, v.y + y - 30, v.x + x + length * slope, v.y + y - 30 + length, 2,
                color_fade(color_hex(0xCFE4F5), .5f * deep));
        }
    }
}

/** @brief Rain: what it throws, and what it does to the yard. */
static void rain_step(float dt) {
    (void)dt;
    stage.dark = .25f;
}

/** @brief Rain: what is under everybody. */
static void rain_under(void) {
    sky_falls(settings.calm ? 50 : 150, 1100, 190, false);
    for (int i = 0; i < 26; i++) { // and it hits the floor
        float turn = SDL_fmodf(always * 2.2f + fixed(i, 5), 1), x = view_area.x + fixed(i, 6) * view_area.w,
              y = FLOOR + 10 + 36 * fixed(i, 7);
        if (turn < .4f) {
            Color color = color_fade(color_hex(0xCFE4F5), .8f - 2 * turn);
            draw_line(x, y, x - 4 - 12 * turn, y - 4 - 14 * turn, 1.6f, color);
            draw_line(x, y, x + 4 + 12 * turn, y - 4 - 14 * turn, 1.6f, color);
        }
    }
}

/** @brief Snow: what is under everybody. */
static void snow_under(void) {
    sky_falls(settings.calm ? 40 : 110, 95, -30, true);
}

/** @brief Snow: what it throws, and what it does to the yard. */
static void snow_step(float dt) {
    (void)dt;
    stage.dark = .1f;
}

/** Where the rock falls, and how far it hurts. */
#define ROCK_X MIDDLE
/** The same, across. */
#define ROCK_WIDE 92.f
/** When it lands. */
#define LANDS .85f

/** @brief Danger on the floor: what it throws, and what it does to the yard. */
static void area_step(float dt) {
    (void)dt;
    if (passes(LANDS)) {
        particles_throw(&DUST, ROCK_X - 40, FLOOR, 8);
        particles_throw(&DUST, ROCK_X + 40, FLOOR, 8);
        particles_throw(&SMOKE, ROCK_X, FLOOR - 10, settings.calm ? 2 : 5);
        sound_play(S_BOOM, .6f, 1.3f);
    }
    tremble(LANDS, 10);
}

/** @brief Danger on the floor: what is under everybody. */
static void area_under(void) {
    if (now < LANDS) { // what fills up says when, and its edge, where
        float t = part(0, LANDS);
        draw_ellipse(ROCK_X, FLOOR + 10, ROCK_WIDE, 15, color_fade(color_hex(0xFF6B4A), .3f));
        draw_ellipse(ROCK_X, FLOOR + 10, ROCK_WIDE * t, 15 * t, color_fade(color_hex(0xFF6B4A), .8f));
        Vec2 edge[33];
        draw_stroke(edge, curve_arc(edge, ROCK_X, FLOOR + 10, ROCK_WIDE, 15, 0, 2 * PI, 32), 3, color_hex(0xFFD0B8));
    }
}

/** @brief Danger on the floor: what is over everybody. */
static void area_over(void) {
    float t = part(LANDS - .22f, .22f), sinks = part(1.5f, .3f), y = FLOOR - 620 + 590 * t * t;
    if (t > 0 && sinks < 1) {
        const Vec2 ROCK[] = {{ROCK_X - 58, y + 30}, {ROCK_X - 70, y - 20}, {ROCK_X - 22, y - 62}, {ROCK_X + 40, y - 52},
            {ROCK_X + 72, y - 4}, {ROCK_X + 52, y + 30}};
        draw_round_polygon(ROCK, 6, 14, color_fade(color_hex(0x8A94AC), 1 - sinks));
        const Vec2 LIGHT[] = {
            {ROCK_X - 52, y - 20}, {ROCK_X - 18, y - 50}, {ROCK_X + 26, y - 42}, {ROCK_X - 14, y - 12}};
        draw_round_polygon(LIGHT, 4, 6, color_fade(color_hex(0xA9B3C9), 1 - sinks));
    }
}

const Recipe RECIPES[RECIPE_COUNT] = {
    {"light", .06f, .13f, .4f, light_step, NULL, light_over},
    {"heavy", .16f, .32f, .7f, heavy_step, NULL, heavy_over},
    {"shot", ARRIVES, ARRIVES + .1f, .75f, shot_step, NULL, shot_over},
    {"explosion", BANG, BANG + .2f, 1.9f, explosion_step, explosion_under, explosion_over},
    {"fall", .35f, .5f, 1.3f, fall_step, NULL, fall_over},
    {"hurt", .4f, .65f, 1.5f, hurt_step, NULL, hurt_over},
    {"area", LANDS, LANDS + .15f, 1.8f, area_step, area_under, area_over},
    {"dust", .15f, .65f, 1.1f, dust_step, NULL, NULL},
    {"dash", .15f, .31f, .6f, dash_step, dash_under, NULL},
    {"teleport", .45f, .8f, 1.1f, teleport_step, NULL, teleport_over},
    {"coin", .38f, .5f, 1, coin_step, NULL, coin_over},
    {"heal", .1f, .5f, 1.35f, heal_step, NULL, heal_over},
    {"poison", 0, 0, 3, poison_step, NULL, poison_over},
    {"charge", 1.25f, 1.45f, 1.8f, charge_step, NULL, charge_over},
    {"laser", BEAM, 1.2f, 1.4f, laser_step, NULL, laser_over},
    {"smoke", 0, 0, 3, smoke_step, NULL, smoke_over},
    {"fire", 0, 0, 3, fire_step, fire_under, NULL},
    {"splash", .45f, .65f, 1.2f, splash_step, NULL, splash_over},
    {"rain", 0, 0, 3, rain_step, rain_under, NULL},
    {"snow", 0, 0, 3, snow_step, snow_under, NULL},
};

void recipes_step(int which, float dt) {
    before = now;
    now += dt;
    always += dt;
    RECIPES[which].step(dt);
}
