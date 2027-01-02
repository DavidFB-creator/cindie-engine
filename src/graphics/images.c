/**
 * @file images.c
 * @brief Images, and layers, which are images drawn by the game itself.
 */
#include "graphics/images.h"
#include "graphics/inside.h"
#include "platform/asset.h"
#include <string.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "stb_image.h"

/** The most textures for layers that are kept. */
#define MAX_LAYERS 128
/** Pictures without using a texture of a layer after which it is freed. */
#define LAYER_IDLE 180
/** The textures of the layers go from this many pixels to this many, so that one can be used again for something similar. */
#define LAYER_STEP 64
/** The longest side of a layer, in pixels. */
#define LAYER_MOST 8192
/** How far the eye is from a tilted image, in times its longest side. */
#define EYE_FAR 2.4f

/** @brief The texture of a layer, which is used again and again. */
typedef struct {
    SDL_GPUTexture *texture; ///< or NULL if this place is free
    int width; ///< in pixels
    int height; ///< in pixels
    bool taken; ///< it is already of a layer of this picture
    int idle; ///< pictures in a row without being used
    bool light; ///< it is for adding lights: see layer_begin_light()
} LayerTexture;

/** @brief A layer that is being drawn. */
typedef struct {
    Image image; ///< what it will be
    Pen pen; ///< the pen of whoever opened it
} OpenLayer;

static LayerTexture kept[MAX_LAYERS]; ///< the textures of the layers
static OpenLayer open_layers[8]; ///< one inside another
static int open_count; ///< how many there are
static int beyond; ///< how many are open that did not fit: they do nothing, and neither do their layer_end()

/** The most images that can change while the game is open. */
#define MAX_LOADED 512

/** @brief An image that came from a file, to be able to read it again. Only while the game is being made. */
typedef struct {
    char name[120]; ///< the file
    SDL_GPUTexture *given; ///< the texture that the game has, which goes on being its name
    Image now; ///< what is drawn in its place
} Loaded;

static Loaded loaded[MAX_LOADED]; ///< all of them
static SDL_GPUTexture **leaving; ///< the textures that go when this picture has been sent
static int leaving_count; ///< how many
static int loaded_count; ///< how many there are

/** @brief The one that has to be drawn: the same one, if its file has not changed. */
static Image latest(Image image) {
    for (int i = 0; i < loaded_count; i++) {
        if (loaded[i].given == image.texture) {
            return loaded[i].now;
        }
    }
    return image;
}

/** @brief A texture is not wanted any more. In this picture there may be things already drawn with it, which are sent at its end: it goes after. */
static void let_go(SDL_GPUTexture *texture) {
    SDL_GPUTexture **more = SDL_realloc(leaving, (size_t)(leaving_count + 1) * sizeof *more);
    if (more) { // without memory it stays there until the game closes, which is better than taking it away now
        leaving = more;
        leaving[leaving_count++] = texture;
    }
}

/** @brief All the textures are free again, and those that nobody uses go. */
void layers_begin(void) {
    if (open_count) {
        SDL_Log("there is a layer_begin() without its layer_end()");
    }
    open_count = beyond = 0;
    while (leaving_count) {
        SDL_ReleaseGPUTexture(inside.device, leaving[--leaving_count]);
    }
    for (int i = 0; i < MAX_LAYERS; i++) {
        LayerTexture *layer = &kept[i];
        layer->idle = layer->taken ? 0 : layer->idle + 1;
        layer->taken = false;
        if (layer->texture && layer->idle > LAYER_IDLE) {
            SDL_ReleaseGPUTexture(inside.device, layer->texture);
            layer->texture = NULL;
        }
    }
}

/** @brief Is a layer being drawn? */
bool layers_open(void) {
    return open_count > 0;
}

/** @brief A texture for a layer of at least this many pixels: one that is kept or, if there is none, a new one. */
static LayerTexture *layer_texture(int width, int height, bool light) {
    width = (width + LAYER_STEP - 1) / LAYER_STEP * LAYER_STEP;
    height = (height + LAYER_STEP - 1) / LAYER_STEP * LAYER_STEP;
    LayerTexture *free_ = NULL;
    for (int i = 0; i < MAX_LAYERS; i++) {
        LayerTexture *layer = &kept[i];
        if (layer->texture && !layer->taken && layer->width == width && layer->height == height &&
            layer->light == light) {
            layer->taken = true;
            return layer;
        }
        free_ = !free_ && !layer->texture ? layer : free_;
    }
    if (!free_) {
        SDL_Log("too many layers: %d at most", MAX_LAYERS);
        return NULL;
    }
    *free_ = (LayerTexture){
        texture_to_draw_on(light ? LIGHT_FORMAT : OWN_FORMAT, width, height), width, height, true, 0, light};
    return free_->texture ? free_ : NULL;
}

/** @brief What is drawn from here on goes to an image. */
static void begin(float width, float height, bool light) {
    if (open_count == (int)SDL_arraysize(open_layers)) {
        SDL_Log("there are too many layers one inside another: one of them has no layer_end()");
        beyond++;
        return;
    }
    float detail = transform_size(), longest = SDL_max(width, height) * detail;
    detail = SDL_max(longest > LAYER_MOST ? detail * LAYER_MOST / longest : detail, .01f);
    int w = SDL_max((int)SDL_ceilf(width * detail - .01f), 1), h = SDL_max((int)SDL_ceilf(height * detail - .01f), 1);
    LayerTexture *layer = layer_texture(w, h, light);
    OpenLayer *open = &open_layers[open_count++];
    open->pen = inside.pen;
    open->image = (Image){.width = width, .height = height};
    if (layer) {
        open->image.texture = layer->texture;
        open->image.right = width * detail / (float)layer->width;
        open->image.bottom = height * detail / (float)layer->height;
        w = layer->width;
        h = layer->height;
    }
    pass_begin(open->image.texture, w, h, light);
    transform_push_new((Transform){detail, 0, 0, detail, 0, 0});
}

/** @brief To an image as always. */
void layer_begin(float width, float height) {
    begin(width, height, false);
}

/** @brief To one that is for adding lights. */
void layer_begin_light(float width, float height) {
    begin(width, height, true);
}

/** @brief The layer is finished. */
Image layer_end(void) {
    if (beyond || !open_count) { // one that did not fit, or that nobody began
        beyond -= beyond > 0;
        return (Image){0};
    }
    transform_pop();
    pass_end();
    OpenLayer *open = &open_layers[--open_count];
    inside.pen = open->pen;
    pen_changed();
    return open->image;
}

/** @brief It is not one of those that are used again any more: its place is free for another texture. */
Image layer_keep(Image layer) {
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (layer.texture && kept[i].texture == layer.texture) {
            kept[i] = (LayerTexture){0};
            inside.keeps = true;
        }
    }
    return layer;
}

/** @brief How many times an image can be halved: those smaller copies are what makes it look good when it is far. */
static Uint32 halvings(int width, int height) {
    Uint32 n = 1;
    for (int side = SDL_max(width, height); side > 1; side /= 2) {
        n++;
    }
    return n;
}

/** @brief Makes an image out of numbers. */
Image image_from_pixels(const Uint8 *rgba, int width, int height, bool pixelated) {
    Image made = {.width = (float)width, .height = (float)height, .right = 1, .bottom = 1, .pixelated = pixelated};
    Uint32 levels = pixelated ? 1 : halvings(width, height), bytes = (Uint32)((size_t)width * (size_t)height * 4);
    SDL_GPUTexture *texture = SDL_CreateGPUTexture(
        inside.device, &(SDL_GPUTextureCreateInfo){.type = SDL_GPU_TEXTURETYPE_2D,
                           .format = OWN_FORMAT,
                           .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
                           .width = (Uint32)width,
                           .height = (Uint32)height,
                           .layer_count_or_depth = 1,
                           .num_levels = levels});
    SDL_GPUTransferBuffer *upload = SDL_CreateGPUTransferBuffer(
        inside.device, &(SDL_GPUTransferBufferCreateInfo){.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = bytes});
    Uint8 *to = upload ? SDL_MapGPUTransferBuffer(inside.device, upload, false) : NULL;
    SDL_GPUCommandBuffer *commands = texture && to ? SDL_AcquireGPUCommandBuffer(inside.device) : NULL;
    if (commands) {
        for (size_t i = 0; i < bytes; i += 4) { // colours already multiplied by how much they cover: no dark edges
            for (int k = 0; k < 3; k++) {
                to[i + k] = (Uint8)((rgba[i + k] * rgba[i + 3] + 127) / 255);
            }
            to[i + 3] = rgba[i + 3];
        }
        SDL_UnmapGPUTransferBuffer(inside.device, upload);
        SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(commands);
        SDL_UploadToGPUTexture(copy, &(SDL_GPUTextureTransferInfo){.transfer_buffer = upload},
            &(SDL_GPUTextureRegion){.texture = texture, .w = (Uint32)width, .h = (Uint32)height, .d = 1}, false);
        SDL_EndGPUCopyPass(copy);
        if (levels > 1) {
            SDL_GenerateMipmapsForGPUTexture(commands, texture);
        }
        SDL_SubmitGPUCommandBuffer(commands);
        made.texture = texture;
    } else if (texture) {
        SDL_ReleaseGPUTexture(inside.device, texture);
    }
    if (upload) {
        SDL_ReleaseGPUTransferBuffer(inside.device, upload);
    }
    return made;
}

/** @brief Reads an image from its file. */
static Image read_image(const char *name, bool pixelated) {
    size_t size = 0;
    Uint8 *file = asset_load(name, &size);
    int width = 0, height = 0, channels;
    Uint8 *pixels = file ? stbi_load_from_memory(file, (int)size, &width, &height, &channels, 4) : NULL;
    Image made = {.width = 1, .height = 1};
    if (pixels) {
        made = image_from_pixels(pixels, width, height, pixelated);
    }
    if (!made.texture) {
        SDL_Log("No image %s: %s", name, !file ? "it is not there" : !pixels ? stbi_failure_reason() : SDL_GetError());
    }
    stbi_image_free(pixels);
    SDL_free(file);
    return made;
}

/** @brief Reads an image, and remembers it if its file can change. */
Image image_load(const char *name, bool pixelated) {
    Image made = read_image(name, pixelated);
    if (asset_is_live() && !made.texture) { // it can come later, while the game is made: until then it is seen
        const Color pink = COLOR_PINK;
        made = image_from_pixels((const Uint8[]){pink.r, pink.g, pink.b, 255}, 1, 1, pixelated);
    }
    if (asset_is_live() && made.texture && loaded_count < MAX_LOADED) {
        Loaded *l = &loaded[loaded_count++];
        SDL_strlcpy(l->name, name, sizeof l->name);
        l->given = made.texture;
        l->now = made;
    }
    return made;
}

/** @brief Puts an image as the icon of a window. */
void image_icon(SDL_Window *window, const char *name) {
    size_t size = 0;
    Uint8 *file = asset_load(name, &size);
    int width = 0, height = 0, channels;
    Uint8 *pixels = file ? stbi_load_from_memory(file, (int)size, &width, &height, &channels, 4) : NULL;
    SDL_Surface *small =
        pixels ? SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGBA32, pixels, width * 4) : NULL;
    int times = small ? SDL_max(64 / SDL_max(width, height), 1) : 1;
    SDL_Surface *big = small ? SDL_ScaleSurface(small, width * times, height * times, SDL_SCALEMODE_NEAREST) : NULL;
    if (!big || !SDL_SetWindowIcon(window, big)) {
        SDL_Log("No icon %s", name);
    }
    SDL_DestroySurface(big);
    SDL_DestroySurface(small);
    stbi_image_free(pixels);
    SDL_free(file);
}

/** @brief Its file has changed. If the new one cannot be read, the one that there was goes on. */
void image_reload(const char *name) {
    for (int i = 0; i < loaded_count; i++) {
        Loaded *l = &loaded[i];
        if (SDL_strcmp(l->name, name) != 0) {
            continue;
        }
        Image made = read_image(name, l->now.pixelated);
        if (made.texture) {
            if (l->now.texture != l->given) {
                let_go(l->now.texture);
            }
            l->now = made;
        }
    }
}

/** @brief Gives its memory back. The graphics card waits until it has finished with it. */
void image_free(Image *image) {
    for (int i = 0; image->texture && i < loaded_count; i++) {
        if (loaded[i].given == image->texture) {
            if (loaded[i].now.texture != image->texture) {
                let_go(loaded[i].now.texture);
            }
            loaded[i] = loaded[--loaded_count];
            break;
        }
    }
    if (image->texture) {
        let_go(image->texture);
    }
    *image = (Image){0};
}

/** @brief A style with everything that was not said, said. */
static ImageStyle complete(ImageStyle style) {
    const Color none = {0};
    style.tint = !memcmp(&style.tint, &none, sizeof none) ? COLOR_WHITE : style.tint;
    style.color = !memcmp(&style.color, &none, sizeof none) ? COLOR_WHITE : style.color;
    style.opacity = style.opacity == 0 ? 1 : style.opacity;
    if (style.amount == 0 && style.effect != EFFECT_SHINE && style.effect != EFFECT_DISSOLVE) {
        style.amount = 1;
    }
    if (style.size == 0) {
        style.size = style.effect == EFFECT_GLOW ? 12 : 4;
    }
    return style;
}

/** @brief A corner of a tilted image, with how far it is from the eye. */
static Vertex tilted(Vec2 from_middle, Vec2 middle, const ImageStyle *style, float eye) {
    float back = from_middle.x * SDL_sinf(style->tilt_x) + from_middle.y * SDL_sinf(style->tilt_y),
          far = SDL_max(1 + back / eye, .1f);
    Vec2 flat = {middle.x + from_middle.x * SDL_cosf(style->tilt_x) / far,
        middle.y + from_middle.y * SDL_cosf(style->tilt_y) / far};
    Vec2 at = transform_point(flat);
    return (Vertex){.x = at.x, .y = at.y, .far = far};
}

/** @brief What comes next is painted with an image. Whoever calls it puts the pen back. */
static void pen_of(Image image, const float part[4], Rect area, const ImageStyle *style) {
    inside.pen.texture = image.texture;
    inside.pen.direct = image.pixelated;
    inside.pen.join = style->light ? JOIN_ADD : style->multiply ? JOIN_MULTIPLY : JOIN_COVER;
    Look *look = &inside.pen.look;
    memset(look, 0, sizeof *look);
    look->is_image = 1;
    if (style->effect != EFFECT_NONE) { // without one, all of this stays the same, and many images go in one batch
        *look = (Look){.part = {part[0], part[1], part[2], part[3]},
            .color = {(float)style->color.r / 255, (float)style->color.g / 255, (float)style->color.b / 255,
                (float)style->color.a / 255},
            .effect = (float)style->effect,
            .amount = style->amount,
            .time = inside.calm ? 0 : inside.time,
            .seed = style->seed,
            .size = {SDL_fabsf(area.w), SDL_fabsf(area.h)},
            .tilt = {style->tilt_x, style->tilt_y},
            .is_image = 1,
            .around = style->size};
    }
    if (image.pixelated) {
        look->pixels[0] = image.width / image.right;
        look->pixels[1] = image.height / image.bottom;
    }
    pen_changed();
}

/** @brief Draws a part of an image, with everything that can be done to it. */
void image_draw_part(Image image, Rect part, Rect area, ImageStyle style) {
    image = latest(image);
    if (!image.texture) {
        draw_rect(area.x, area.y, area.w, area.h, 0, COLOR_PINK);
        return;
    }
    if (area.w == 0 || area.h == 0 || style.opacity < 0) {
        return;
    }
    style = complete(style);
    float grown = transform_size(), left = part.x / image.width * image.right,
          top = part.y / image.height * image.bottom, right = (part.x + part.w) / image.width * image.right,
          bottom = (part.y + part.h) / image.height * image.bottom;
    // a layer that is seen as it was drawn goes exactly on the pixels: it is as sharp as without the layer
    const Transform *now = transform_now();
    if (now->b == 0 && now->c == 0 && style.tilt_x == 0 && style.tilt_y == 0 && now->a > 0 && now->d > 0) {
        Vec2 corner = transform_point((Vec2){area.x, area.y});
        area.x += (SDL_roundf(corner.x) - corner.x) / now->a;
        area.y += (SDL_roundf(corner.y) - corner.y) / now->d;
    }
    // the edge fades in one pixel, and some effects go further than the image
    bool around = style.effect == EFFECT_GLOW || style.effect == EFFECT_OUTLINE || style.effect == EFFECT_WAVE;
    float margin = (around ? SDL_max(style.size, SDL_fabsf(area.h) * .06f) : 0) + 1 / SDL_max(grown, .01f),
          out_x = margin / SDL_fabsf(area.w), out_y = margin / SDL_fabsf(area.h);
    Pen before = inside.pen;
    pen_of(image, (float[4]){left, top, right, bottom}, area, &style);
    Vec2 middle = {area.x + area.w / 2, area.y + area.h / 2};
    float eye = SDL_max(SDL_fabsf(area.w), SDL_fabsf(area.h)) * EYE_FAR;
    static const int ORDER[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    for (int i = 0; i < 6; i++) {
        float across = ORDER[i][0] ? 1 + out_x : -out_x, down = ORDER[i][1] ? 1 + out_y : -out_y;
        Vertex corner = tilted((Vec2){(across - .5f) * area.w, (down - .5f) * area.h}, middle, &style, eye);
        corner.u = left + (right - left) * across;
        corner.v = top + (bottom - top) * down;
        corner.across = across;
        corner.down = down;
        corner.color = color_fade(style.tint, style.opacity);
        add_corner(&corner);
    }
    inside.pen = before;
    pen_changed();
}

/** @brief Draws the part of an image that is seen from a place. */
void image_draw_seen(
    Image image, Rect area, Vec2 from, const Vec2 *edge, const float *much, int count, ImageStyle style) {
    image = latest(image);
    if (!image.texture || area.w == 0 || area.h == 0 || style.opacity < 0) {
        return;
    }
    style = complete(style);
    Pen before = inside.pen;
    pen_of(image, (float[4]){0, 0, image.right, image.bottom}, area, &style);
    for (int i = 0; i + 1 < count; i++) {
        float one = much ? much[i] : 1, other = much ? much[i + 1] : 1;
        // in the middle all the triangles meet, and each one goes on with what it has at its edge
        const float seen[3] = {(one + other) / 2, one, other};
        const Vec2 corners[3] = {from, edge[i], edge[i + 1]};
        for (int k = 0; k < 3; k++) {
            Vec2 at = transform_point(corners[k]);
            float across = (corners[k].x - area.x) / area.w, down = (corners[k].y - area.y) / area.h;
            add_corner(&(Vertex){at.x, at.y, 1, across * image.right, down * image.bottom, across, down,
                color_fade(style.tint, style.opacity * seen[k])});
        }
    }
    inside.pen = before;
    pen_changed();
}

/** @brief Draws an image with a style. */
void image_draw_as(Image image, Rect area, ImageStyle style) {
    image = latest(image);
    image_draw_part(image, (Rect){0, 0, image.width, image.height}, area, style);
}

/** @brief Draws an image as it is. */
void image_draw(Image image, Rect area) {
    image_draw_as(image, area, (ImageStyle){0});
}
