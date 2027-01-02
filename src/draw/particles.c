/**
 * @file particles.c
 * @brief Particles.
 */
#include "draw/particles.h"
#include "base/random.h"

/** @brief One of them. */
typedef struct {
    const ParticleKind *kind; ///< what it is like
    float x; ///< where it is: its middle
    float y; ///< the same, downwards
    float speed_x; ///< how fast it goes, in units a second
    float speed_y; ///< the same, downwards
    float age; ///< seconds since it was thrown
    float life; ///< how many it lasts; when its age gets there, this place is free
} Particle;

static Particle particles[MAX_PARTICLES]; ///< all of them
static int next_particle; ///< where the next one goes; it goes round and round
static int used; ///< the places from here on have never been used: they are not looked at

/** @brief Throws some. */
void particles_throw(const ParticleKind *kind, float x, float y, int count) {
    for (int i = 0; i < count; i++) {
        float angle = kind->angle + random_between(-.5f, .5f) * kind->spread,
              fast = random_between(kind->speed_low, kind->speed_high);
        particles[next_particle] = (Particle){.kind = kind,
            .x = x,
            .y = y,
            .speed_x = SDL_cosf(angle) * fast,
            .speed_y = SDL_sinf(angle) * fast,
            .life = random_between(kind->life_low, kind->life_high)};
        next_particle = (next_particle + 1) % MAX_PARTICLES;
        used = SDL_max(used, next_particle ? next_particle : MAX_PARTICLES);
    }
}

/** @brief Is it still flying? */
static bool alive(const Particle *p) {
    return p->age < p->life;
}

/** @brief Moves them. */
void particles_update(float dt) {
    for (int i = 0; i < used; i++) {
        Particle *p = &particles[i];
        if (!alive(p)) {
            continue;
        }
        float keeps = p->kind->drag > 0 ? SDL_powf(1 - SDL_min(p->kind->drag, .999f), dt) : 1;
        p->age += dt;
        p->speed_x *= keeps;
        p->speed_y = p->speed_y * keeps + p->kind->gravity * dt;
        p->x += p->speed_x * dt;
        p->y += p->speed_y * dt;
    }
}

/** @brief Draws those that go under everybody, or those that go over. */
static void draw_those(bool above) {
    for (int i = 0; i < used; i++) {
        const Particle *p = &particles[i];
        if (!alive(p) || p->kind->above != above) {
            continue;
        }
        float t = p->age / p->life, size = p->kind->size_from + (p->kind->size_to - p->kind->size_from) * t;
        Color color = color_mix(p->kind->from, p->kind->to, t);
        if (size <= 0 || !color.a) {
            continue;
        }
        Rect area = {p->x - size / 2, p->y - size / 2, size, size};
        if (p->kind->image) {
            Color tint = color;
            tint.a = 255;
            image_draw_as(*p->kind->image, area,
                (ImageStyle){.tint = tint, .opacity = (float)color.a / 255, .light = p->kind->light});
        } else {
            draw_sharp_rect(area.x, area.y, area.w, area.h, color);
        }
    }
}

/** @brief Draws the ones that do not get in the way of anybody. */
void particles_draw(void) {
    draw_those(false);
}

/** @brief And the ones that go over everybody. */
void particles_draw_above(void) {
    draw_those(true);
}

/** @brief Takes all of them away. */
void particles_clear(void) {
    SDL_zeroa(particles);
    next_particle = used = 0;
}

/** @brief How many there are now. */
int particles_count(void) {
    int count = 0;
    for (int i = 0; i < used; i++) {
        count += alive(&particles[i]);
    }
    return count;
}
