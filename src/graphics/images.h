/**
 * @file images.h
 * @brief Images, layers and what can be done to them.
 *
 * An image comes from a file, or from whatever is drawn between layer_begin() and layer_end(). Either of them can be tinted, tilted
 * as if it were an object, and have an effect: with a layer, so can a button, a text or a whole scene.
 */
#pragma once
#include "graphics/gfx.h"

/** @brief An image that is already in the graphics card. It is copied without any cost, like a number. */
typedef struct {
    SDL_GPUTexture *texture; ///< NULL if it could not be read: then a pink rectangle is drawn, so that it is noticed
    float width; ///< its own width: pixels of the file, or design units of a layer
    float height; ///< its own height, the same
    float right; ///< how much of the texture it fills, from 0 to 1
    float bottom; ///< the same, downwards
    bool pixelated; ///< its pixels are seen as squares
} Image;

/** @brief What can be done to an image. How much, the amount, is almost always from 0, nothing, to 1, all of it. */
typedef enum {
    EFFECT_NONE, ///< as it is
    EFFECT_SHINE, ///< a band of light that crosses it; the amount is where it is: 0 before going in, 1 when it has gone out
    EFFECT_HOLO, ///< the colours of the rainbow, that move when it is tilted
    EFFECT_FOIL, ///< shiny metal, that takes its light from the tilt; its color is that of the metal
    EFFECT_DISSOLVE, ///< it burns away, with its edge of that color; with 1, nothing is left
    EFFECT_GLOW, ///< soft light of that color around it, following its shape
    EFFECT_OUTLINE, ///< a line of that color around it, following its shape
    EFFECT_FLASH, ///< it is covered with that color, such as when it is hit
    EFFECT_GRAY, ///< without colours
    EFFECT_WAVE, ///< it moves like a flag
    EFFECT_COUNT, ///< how many there are
    EFFECT_OWN = 100 ///< the first one of the file of effects of the game: EFFECT_OWN + 1 is the second one
} Effect;

/** @brief How an image is drawn. Whatever is not said stays as usual, so it is enough with (ImageStyle){.effect = EFFECT_HOLO}. */
typedef struct {
    Color tint; ///< its colours are multiplied by this one: black leaves its shadow. If it is not said, white
    float opacity; ///< from 0 to 1. If it is not said, 1; to draw nothing, do not call it
    float tilt_x; ///< turned to the sides like a door, in radians: with a positive one, its right side goes away
    float tilt_y; ///< turned up and down: with a positive one, its bottom goes away
    bool light; ///< it gives light instead of covering: for sparks, rays and fire
    bool
        multiply; ///< it darkens what is behind, as a glass of its colours: white changes nothing, and black leaves nothing
    Effect effect; ///< what is done to it
    float amount; ///< how much. If it is not said, all of it, except for SHINE and DISSOLVE, which start at 0
    Color color; ///< colour of the effect. If it is not said, white
    float size; ///< for GLOW and OUTLINE, how far they go, in design units. If it is not said, 12 and 4
    float seed; ///< any number, so that two of them do not move at the same time
} ImageStyle;

/**
 * @brief Reads an image. It takes a while: in start(), and not in every picture.
 * @param name its folder and name inside assets, such as "art/tree.png"; PNG or JPEG
 * @param pixelated true for pixel art; otherwise it is smoothed when it is made bigger or smaller
 * @return the image; if it cannot be read, one without a texture, and why in the log
 */
Image image_load(const char *name, bool pixelated);

/**
 * @brief Makes an image out of numbers.
 * @param rgba red, green, blue and how much it covers of each pixel, by rows
 * @param width in pixels
 * @param height in pixels
 * @param pixelated see image_load()
 * @return the image, or one without a texture
 */
Image image_from_pixels(const Uint8 *rgba, int width, int height, bool pixelated);
/** Puts an image of assets as the icon of a window; it is made bigger without smoothing, so a small one is enough. */
void image_icon(SDL_Window *window, const char *name);
void image_free(Image
        *image); ///< gives its memory back; those of layer_end() are not freed, unless they are kept with layer_keep()

void image_reload(const char
        *name); ///< only for src/run: its file has changed, and wherever it is drawn it is the new one from here on

void image_draw(Image image, Rect area); ///< draws it, stretched to an area
void image_draw_as(Image image, Rect area, ImageStyle style); ///< the same, with an effect, a tint or a tilt
/** Draws a part of it, such as one of the drawings of a sheet; the part is in its own units. */
void image_draw_part(Image image, Rect part, Rect area, ImageStyle style);

/**
 * @brief Draws only the part of an image that is seen from a place, such as a light behind walls: see sight_from() in rules/sight.h.
 * @param image which one
 * @param area where all of it would go
 * @param from the place
 * @param edge how far is seen from there, one after the other around it; the first one again at the end, if it goes all the way round
 * @param much how much of it is seen towards each of them, from 0 to 1; NULL for all
 * @param count how many
 * @param style as in image_draw_as(), but without tilting it
 */
void image_draw_seen(
    Image image, Rect area, Vec2 from, const Vec2 *edge, const float *much, int count, ImageStyle style);
/**
 * @brief What is drawn from here to layer_end() goes to an image, and not to the screen. One can go inside another.
 *
 * Inside, 0, 0 is the top left corner of the layer. It has as much detail as it needs to be seen at the size of the transform in use.
 * @param width in design units
 * @param height in design units
 */
void layer_begin(float width, float height);
/** The same, to add lights in it: it keeps many more steps from dark to light than what is seen, so that adding a lot of weak ones is smooth. */
void layer_begin_light(float width, float height);
Image layer_end(void); ///< the image, which is only good for this picture: in the next one it is drawn again
/**
 * @brief Keeps what layer_end() gave for the pictures that come, so that what does not change is only drawn once: a map, a house, a card.
 *
 * It is as sharp as the screen was then: draw it again if pixels_per_unit changes, such as when the window gets bigger.
 * @param layer what layer_end() has just given, in this same picture
 * @return the same image, which is now yours: image_free() when you do not want it any more
 */
Image layer_keep(Image layer);
