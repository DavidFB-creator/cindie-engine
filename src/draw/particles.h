/**
 * @file particles.h
 * @brief Particles: many small things that fly for a moment, such as dust, sparks, smoke or blood.
 */
#pragma once
#include "graphics/images.h"

/** The most at once; when there are more, the oldest ones go. */
#define MAX_PARTICLES 4000

/** @brief What some particles are like. They have to last: usually, static const. Between low and high, each one is different. */
typedef struct {
    float angle; ///< where they go, in radians: 0 is to the right, and -PI / 2, up
    float spread; ///< how much they open, in radians: 2 * PI is everywhere
    float speed_low; ///< how fast they start, in units a second
    float speed_high; ///< the most
    float gravity; ///< how much they fall, in units a second, every second; negative goes up, such as smoke
    float drag; ///< how much of their speed they lose in a second, from 0 to 1
    float life_low; ///< how long they last, in seconds
    float life_high; ///< the most
    float size_from; ///< how big they start, in design units
    float size_to; ///< how big they end
    Color from; ///< their colour at the start; with an image, it is multiplied by this
    Color to; ///< their colour at the end; with a at 0, they fade away
    const Image *image; ///< what each one is or, if it is NULL, a square
    bool light; ///< they give light instead of covering; only with an image
    bool above; ///< they go over whoever is drawn, and not under: they are drawn by particles_draw_above()
} ParticleKind;

void particles_throw(const ParticleKind *kind, float x, float y, int count); ///< throws that many from a place
void particles_update(float dt); ///< moves them: once per picture
void particles_draw(
    void); ///< draws them, where they were thrown: if it was in a world, inside of its camera. Before whoever has to be seen
void particles_draw_above(void); ///< the ones that are `above`, such as the sparks of a blow: after everybody
void particles_clear(void); ///< takes all of them away, such as in another level
int particles_count(void); ///< how many there are now
