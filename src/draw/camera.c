/**
 * @file camera.c
 * @brief What part of the world is seen.
 */
#include "draw/camera.h"

/** The middle of the screen. */
#define MIDDLE_X (design_size.x / 2)
/** The same, downwards. */
#define MIDDLE_Y (design_size.y / 2)

/** @brief How much bigger it is seen. */
static float zoom_of(const Camera *camera) {
    return camera->zoom > 0 ? camera->zoom : 1;
}

/** @brief Keeps one direction within the limits; if all of it fits in the screen, it goes in the middle. */
static float keep(float at, float from, float size, float before, float after) {
    float least = from + before, most = from + size - after;
    return least > most ? (least + most) / 2 : SDL_clamp(at, least, most);
}

/** @brief Looks at a place at once. */
void camera_jump(Camera *camera, float x, float y) {
    float zoom = zoom_of(camera);
    camera->x = x;
    camera->y = y;
    if (camera->limits.w > 0) {
        camera->x = keep(x, camera->limits.x, camera->limits.w, (MIDDLE_X - view_area.x) / zoom,
            (view_area.x + view_area.w - MIDDLE_X) / zoom);
        camera->y = keep(y, camera->limits.y, camera->limits.h, (MIDDLE_Y - view_area.y) / zoom,
            (view_area.y + view_area.h - MIDDLE_Y) / zoom);
    }
}

/** @brief Goes after something. It does not depend on how many pictures there are in a second. */
void camera_follow(Camera *camera, float x, float y, float quick, float dt) {
    float part = 1 - SDL_expf(-quick * dt);
    camera_jump(camera, camera->x + (x - camera->x) * part, camera->y + (y - camera->y) * part);
}

/** @brief From here on, what is drawn is in the world. */
void camera_begin(const Camera *camera) {
    float zoom = zoom_of(camera);
    transform_push();
    transform_move(MIDDLE_X, MIDDLE_Y);
    transform_scale(zoom, zoom);
    transform_move(-camera->x, -camera->y);
    // on a whole pixel: otherwise, each thing would go to its own, and they would tremble when the camera moves
    Vec2 corner = transform_point((Vec2){0, 0});
    float grown = transform_point((Vec2){1, 0}).x - corner.x;
    if (grown > 0) {
        transform_move((SDL_roundf(corner.x) - corner.x) / grown, (SDL_roundf(corner.y) - corner.y) / grown);
    }
}

/** @brief What is drawn is on the screen again. */
void camera_end(void) {
    transform_pop();
}

/** @brief From the screen to the world. */
Vec2 camera_from_screen(const Camera *camera, Vec2 point) {
    float zoom = zoom_of(camera);
    return (Vec2){camera->x + (point.x - MIDDLE_X) / zoom, camera->y + (point.y - MIDDLE_Y) / zoom};
}
