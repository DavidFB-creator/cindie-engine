/**
 * @file camera.h
 * @brief A camera: what part of a world that is bigger than the screen is seen.
 */
#pragma once
#include "graphics/gfx.h"

/** @brief A camera. With all at 0 it is ready to be used. */
typedef struct {
    float x; ///< what is in the middle of the screen, in units of the world
    float y; ///< the same, downwards
    float zoom; ///< 2 is seen twice as big; if it is not said, 1
    Rect limits; ///< it shows nothing out of here, such as the size of the map; without a width, there are no limits
} Camera;

void camera_jump(Camera *camera, float x, float y); ///< looks at a place at once, within its limits
/**
 * @brief Goes after something, softly: once per picture.
 *
 * It stays behind by the speed of what it follows divided by `quick`: at 330 a second and with 5, 66 units. To look ahead for real, give it that as well:
 * `hero.x + ahead + speed_x / quick`.
 * @param camera which one
 * @param x where it has to look
 * @param y the same, downwards
 * @param quick how fast it gets there: 3 is lazy, and 10, nervous
 * @param dt seconds
 */
void camera_follow(Camera *camera, float x, float y, float quick, float dt);
void camera_begin(const Camera *camera); ///< from here to camera_end(), what is drawn is in the world
void camera_end(void); ///< what is drawn is on the screen again
Vec2 camera_from_screen(
    const Camera *camera, Vec2 point); ///< where something of the screen is in the world, such as input.mouse
