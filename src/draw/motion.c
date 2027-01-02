/**
 * @file motion.c
 * @brief How things move.
 */
#include "draw/motion.h"
#include "base/settings.h"
#include "graphics/images.h"

/** How much further than its place it goes with EASE_BACK. */
#define TOO_FAR 1.7f
/** Seconds between two things that come in one after the other. */
#define BETWEEN_S .05f
/** The most that the last one waits, in seconds. */
#define LAST_S .3f

/** @brief Where it is at a moment. */
float ease(Ease how, float t) {
    t = SDL_clamp(t, 0.f, 1.f);
    float left = 1 - t;
    switch (how) {
        case EASE_OUT:
            return 1 - left * left * left;
        case EASE_IN:
            return t * t * t;
        case EASE_BOTH:
            return t * t * (3 - 2 * t);
        case EASE_BACK:
            return 1 - (TOO_FAR + 1) * left * left * left + TOO_FAR * left * left;
        case EASE_BOUNCE: {
            static const float STARTS[4] = {0, .36f, .73f, .91f}, HIGH[4] = {1, .25f, .0625f, .0156f};
            int hop = t < STARTS[1] ? 0 : t < STARTS[2] ? 1 : t < STARTS[3] ? 2 : 3;
            float end = hop == 3 ? 1 : STARTS[hop + 1], middle = hop ? (STARTS[hop] + end) / 2 : 0,
                  half = hop ? (end - STARTS[hop]) / 2 : end;
            float far = (t - middle) / half;
            return 1 - HIGH[hop] * (1 - far * far);
        }
        case EASE_SPRING:
            return t >= 1 ? 1 : 1 - SDL_powf(2, -10 * t) * SDL_cosf(t * 20);
        default:
            return t;
    }
}

/** @brief The same with a clock. */
float motion(Ease how, float time, float delay, float length) {
    return length > 0 ? ease(how, (time - delay) / length) : time >= delay;
}

/** @brief The delay of one of several things. */
float motion_turn(int which, int count) {
    return (float)which * SDL_min(BETWEEN_S, LAST_S / (float)SDL_max(count - 1, 1));
}

/** @brief Takes a spring towards its goal, in small steps so that it never goes mad if a picture takes long. */
void spring_move(Spring *spring, float goal, float strength, float damping, float dt) {
    int steps = SDL_clamp((int)SDL_ceilf(dt / .004f), 1, 12);
    dt /= (float)steps;
    while (steps--) {
        spring->speed += (-strength * (spring->value - goal) - damping * spring->speed) * dt;
        spring->value += spring->speed * dt;
    }
}

/** @brief Goes after a number without bouncing. */
float follow(float now, float goal, float quick, float dt) {
    return goal + (now - goal) * SDL_expf(-quick * dt);
}

/** @brief For a button that comes in. */
float appear(float time, float delay, float length) {
    return motion(EASE_BACK, time, delay, length);
}

/** @brief The same for something wide: when it bounces it does not step on what is next to it. */
float appear_wide(float shown, float width) {
    return SDL_min(shown, 1 + 12 / width);
}

/** @brief Something that is coming in. */
typedef struct {
    bool moves; ///< it has a layer: it is not there yet
    bool nothing; ///< it is not seen at all
    Come how; ///< the way of coming in
    Rect area; ///< where it is
    float shown; ///< how far it has come
} Coming;

/** Room around, so that a shadow or a line that goes out a bit is not cut. */
#define ROOM 24.f

static Coming comings[8]; ///< one can go inside another
static int coming; ///< how many there are open

/** @brief What is drawn from here comes in all together. */
void come_begin(Come how, Rect area, float shown) {
    if (coming >= (int)SDL_arraysize(comings)) { // too many: this one is only drawn
        coming++;
        return;
    }
    Coming *c = &comings[coming++];
    *c = (Coming){.moves = SDL_fabsf(shown - 1) > .001f,
        .nothing = shown <= .001f,
        .how = settings.calm ? COME_FADE : how,
        .area = area,
        .shown = shown};
    if (c->moves) {
        layer_begin(area.w + 2 * ROOM, area.h + 2 * ROOM);
        transform_move(ROOM - area.x, ROOM - area.y);
    }
}

/** @brief It is drawn, wherever it is now. */
void come_end(void) {
    if (coming <= 0 || --coming >= (int)SDL_arraysize(comings)) {
        coming = SDL_max(coming, 0);
        return;
    }
    const Coming *c = &comings[coming];
    if (!c->moves) {
        return;
    }
    Image image = layer_end();
    if (c->nothing) {
        return;
    }
    static const Vec2 FROM[COME_TURN + 1] = {
        [COME_UP] = {0, 60}, [COME_DOWN] = {0, -60}, [COME_LEFT] = {-90, 0}, [COME_RIGHT] = {90, 0}};
    float left = 1 - c->shown, big = c->how == COME_GROW ? .6f + .4f * c->shown : 1;
    Rect all = {c->area.x - ROOM, c->area.y - ROOM, c->area.w + 2 * ROOM, c->area.h + 2 * ROOM};
    transform_push();
    transform_move(all.x + all.w / 2 + FROM[c->how].x * left, all.y + all.h / 2 + FROM[c->how].y * left);
    transform_scale(big, big);
    image_draw_as(image, (Rect){-all.w / 2, -all.h / 2, all.w, all.h},
        (ImageStyle){
            .opacity = SDL_clamp(c->shown * 1.4f, .001f, 1), .tilt_x = c->how == COME_TURN ? left * PI / 2 : 0});
    transform_pop();
}

/** @brief A number that runs until it gets to another one: the further, the faster. */
int count_to(float *shown, int goal, float dt) {
    float next = follow(*shown, (float)goal, 9, dt);
    bool there = SDL_fabsf((float)goal - next) < .6f ||
                 (dt > 0 && next == *shown); // of a very big number, a float cannot tell the last steps
    *shown = settings.calm || there ? (float)goal : next;
    if (there || settings.calm) {
        return goal;
    }
    return (int)SDL_roundf(*shown);
}
