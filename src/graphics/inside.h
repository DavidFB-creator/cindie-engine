/**
 * @file inside.h
 * @brief What the files of this folder share. Nothing outside of it can use this.
 *
 * What is drawn is noted down as triangles, in batches: a batch ends when something changes that the graphics card has to know, such
 * as the texture. Batches belong to a pass: the screen is one, and each layer is another one that is drawn before.
 */
#pragma once
#include "graphics/gfx.h"
#include "graphics/images.h"
#include <SDL3/SDL.h>

/** Width of the texture that has all the letters, in pixels. */
#define ATLAS_W 2048
/** Its height: at 4K, a screen full of big letters needs most of it. */
#define ATLAS_H 4096
/** Where that texture is white: there are the shapes, which have no texture of their own. */
#define WHITE_U (2.f / ATLAS_W)
/** The same, downwards. */
#define WHITE_V (2.f / ATLAS_H)
/** Format of the layers, and of a picture that is saved. */
#define OWN_FORMAT SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM
/** Format of what is for adding lights: it has many more steps, and can keep more light than what is seen. */
#define LIGHT_FORMAT SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT

/** @brief A vertex, just as the graphics card gets it. */
typedef struct {
    float x; ///< where it is, in pixels
    float y; ///< the same, downwards
    float far; ///< how far from the eye: 1 is on the screen, and 2, twice as far
    float u; ///< where it is in the texture, from 0 to 1
    float v; ///< the same, downwards
    float across; ///< where it is in the image, from 0 to 1, whatever part of the texture that is
    float down; ///< the same, downwards
    Color color; ///< its colour
} Vertex;

/** @brief A transform: x' = a·x + c·y + e, y' = b·x + d·y + f. */
typedef struct {
    float a; ///< how much x moves to the right
    float b; ///< how much x moves down
    float c; ///< how much y moves to the right
    float d; ///< how much y moves down
    float e; ///< where the origin is
    float f; ///< the same, downwards
} Transform;

/** @brief How an image looks, just as shaders/draw gets it: it has to be the same there, and in groups of four. */
typedef struct {
    float part[4]; ///< the part of the texture that it is: left, top, right and bottom, from 0 to 1
    float color[4]; ///< colour of the effect
    float effect; ///< which one: see Effect
    float amount; ///< how much
    float time; ///< seconds
    float seed; ///< so that two of them are not the same
    float size[2]; ///< its width and its height, in design units
    float tilt[2]; ///< how it is tilted
    float is_image; ///< 0 for shapes and letters, 1 for images
    float around; ///< how far GLOW and OUTLINE go, in design units
    float pixels[2]; ///< how many its texture has, if they are seen as squares; if not, 0
} Look;

/** @brief How what is drawn joins what was there: it covers it, gives it light, or darkens it as a glass with its colour. */
typedef enum { JOIN_COVER, JOIN_ADD, JOIN_MULTIPLY, JOIN_COUNT, JOIN_REPLACE } Join;

/** @brief All that has to be the same in a batch. */
typedef struct {
    SDL_GPUTexture *texture; ///< what it is painted with
    bool
        direct; ///< it is pixel art: its pixels are read without mixing them, and shaders/draw.h does it where it is needed
    Join join; ///< how it joins what was there
    SDL_Rect clip; ///< what can be seen of it, in pixels
    Look look; ///< its effect
} Pen;

/** @brief What the files of this folder know about each other. */
typedef struct {
    SDL_GPUDevice *device; ///< the graphics card
    SDL_GPUTexture *letters; ///< the texture of the letters
    Pen pen; ///< what is being drawn with now; after changing it, pen_changed()
    int target_w; ///< width of what is being drawn on: the screen or a layer, in pixels
    int target_h; ///< its height
    float time; ///< seconds since the game was opened
    bool calm; ///< nothing moves on its own
    bool keeps; ///< a layer of this picture is kept, so it has to be drawn though nobody sees the picture
} Inside;

extern Inside inside; ///< the only one

// ---------- transforms.c

const Transform *transform_now(void); ///< the one in use
void transform_restart(Transform first); ///< forgets all of them, and starts with this one
void transform_push_new(
    Transform next); ///< goes on with another one that has nothing to do; it needs its transform_pop()
float transform_size(void); ///< how much the one in use enlarges, on average

// ---------- batches.c

bool batches_init(int triangles); ///< gets room for this many
void batches_begin(int width, int height); ///< an empty picture of this many pixels
void pen_changed(void); ///< what comes next goes in another batch
void add_corner(const Vertex *corner); ///< adds a vertex: each three are a triangle
void pass_begin(SDL_GPUTexture *texture, int width, int height,
    bool light); ///< what comes next is drawn on this; light if it is of LIGHT_FORMAT
void pass_end(void); ///< and from here on, on what it was before
void batches_send(SDL_GPUCopyPass *copy); ///< sends all the vertices to the graphics card
void batches_run_layers(SDL_GPUCommandBuffer *commands); ///< draws all the layers, each one before whoever uses it
/** Draws the screen, over a colour, on a texture that is of the window (or, if own is true, of OWN_FORMAT). */
void batches_run_screen(SDL_GPUCommandBuffer *commands, SDL_GPUTexture *target, bool own, Color back);
int batches_vertices(void); ///< how many vertices there are
/** Draws a rectangle that covers everything, with a pipeline and a texture or two of somebody else. */
void batches_cover(SDL_GPURenderPass *pass);

// ---------- gfx.c

/** What a pipeline draws on: the window, OWN_FORMAT, or numbers that can go over 1. */
enum { ON_WINDOW, ON_OWN, ON_LIGHT, ON_COUNT };

/** To draw on one of those, with the effects of the engine or with those of the game. */
SDL_GPUGraphicsPipeline *pipeline_for(int on, Join join, bool own_effect);
SDL_GPUGraphicsPipeline *pipeline_screen(int on, bool add); ///< the same for the effects of the screen
SDL_GPUSampler *sampler_for(bool direct); ///< how a texture is read: see Pen
/** Creates a texture that can be drawn on and then read, without anything in it. */
SDL_GPUTexture *texture_to_draw_on(SDL_GPUTextureFormat format, int width, int height);

// ---------- letters.c

bool letters_init(const char *const file[2]); ///< gets the typefaces ready
void letters_begin(void); ///< before each picture
void letters_send(SDL_GPUCopyPass *copy); ///< sends the letters that are new

// ---------- images.c

bool layers_open(void); ///< is a layer being drawn, and not the screen?
void layers_begin(void); ///< before each picture: all the layers of the one before are free

// ---------- screen.c

bool screen_wanted(void); ///< is there any effect of the screen now?
/** The texture on which the screen is drawn when it has effects, or NULL if there is no memory. */
SDL_GPUTexture *screen_texture(int width, int height);
/** Puts the effects to that texture, and leaves it on the target. */
void screen_run(SDL_GPUCommandBuffer *commands, SDL_GPUTexture *target, bool own);
