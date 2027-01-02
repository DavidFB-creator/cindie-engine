/**
 * @file sprite.c
 * @brief Drawings that move.
 */
#include "draw/sprite.h"

/** @brief Starts an animation. */
void sprite_restart(Sprite *sprite, const Animation *animation) {
    sprite->now = animation;
    sprite->time = 0;
}

/** @brief Starts an animation, unless it is already the one. */
void sprite_play(Sprite *sprite, const Animation *animation) {
    if (sprite->now != animation) {
        sprite_restart(sprite, animation);
    }
}

/** @brief How long all of its drawings take, in seconds. */
static float length_of(const Animation *animation) {
    if (animation->lasts) {
        float all = 0;
        for (int i = 0; i < animation->count; i++) {
            all += animation->lasts[i];
        }
        return all;
    }
    return animation->per_second > 0 ? (float)animation->count / animation->per_second : 0;
}

/** @brief Time goes by. */
bool sprite_update(Sprite *sprite, float dt) {
    if (!sprite->now) {
        return false;
    }
    float length = length_of(sprite->now), before = sprite->time;
    sprite->time += dt;
    if (sprite->now->once) {
        return sprite->time >= length &&
               (before < length || (length <= 0 && before <= 0)); // also one that lasts nothing ends once
    }
    if (length > 0) { // it goes round, so that it is as exact after an hour as at the start
        sprite->time = SDL_fmodf(sprite->time, length);
    }
    return false;
}

/** @brief Which drawing it is now. */
int sprite_drawing(const Sprite *sprite) {
    if (!sprite->now || sprite->now->count < 1) {
        return 0;
    }
    if (sprite->now->lasts) {
        int drawing = 0;
        for (float left = sprite->time; drawing < sprite->now->count - 1 && left >= sprite->now->lasts[drawing];
            drawing++) {
            left -= sprite->now->lasts[drawing];
        }
        return drawing;
    }
    return SDL_clamp((int)(sprite->time * sprite->now->per_second), 0, sprite->now->count - 1);
}

/** @brief Draws it, standing at a place. */
void sprite_draw(const Sprite *sprite, float x, float y, float grow, bool flip, ImageStyle style) {
    if (!sprite->now) {
        return;
    }
    float w = sprite->width * grow, h = sprite->height * grow;
    Rect part = {(float)(sprite->now->first + sprite_drawing(sprite)) * sprite->width,
        (float)sprite->now->row * sprite->height, sprite->width, sprite->height};
    if (flip) {
        transform_push();
        transform_mirror(x);
    }
    image_draw_part(sprite->sheet, part, (Rect){x - w / 2, y - h, w, h}, style);
    if (flip) {
        transform_pop();
    }
}
