/**
 * @file space.c
 * @brief How a scene is drawn. What there is in it is noted down, and at the end it is drawn twice: once as the sun sees it, which says where its
 * light gets to, and once as the player does. The shaders are in the folder shaders.
 */
#include "space/space.h"
#include <stddef.h>
#ifdef SDL_PLATFORM_APPLE
#include "space_metal.h"
#else
#include "shade_pixels_vulkan.h"
#include "shade_vertex_vulkan.h"
#include "space_pixels_vulkan.h"
#include "space_vertex_vulkan.h"
#endif
#ifdef SDL_PLATFORM_WINDOWS
/** How the files of Direct3D 12 call a byte. */
typedef unsigned char BYTE;
#include "shade_pixels.h"
#include "shade_vertex.h"
#include "space_pixels.h"
#include "space_vertex.h"
#endif

/** The format of what comes out: that of the layers. */
#define SEEN_FORMAT SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM
/** The most scenes in a picture. */
#define MAX_SCENES 6
/** The longest side of a scene, in pixels: over it, it is not worth what it costs. */
#define LONGEST 3840.f
/** The side of the picture that the sun sees, in pixels. */
#define SHADE_SIDE 2048
/** What gives shadow can be this many times farther than where shadows are seen, towards the sun. */
#define SHADE_DEEP 3.f

/** @brief What is the same for all of a scene: that of shaders/scene.h, in the same order. */
typedef struct {
    float seen[4][4]; ///< each row, by a place, gives where it is seen
    float shade[3][4]; ///< the same, from the sun; the last one ends with how much a pixel of the shadows is
    float eye[4]; ///< where one looks from, and what is added to the depth of the shadows
    float sun[4]; ///< which way its light comes from, and how far from a surface its shadow is looked at
    float sunlight[4]; ///< its colour
    float sky[4]; ///< the light from above
    float ground[4]; ///< and from the ground
    float fog[4]; ///< its colour, and where it starts
    float rest[4]; ///< where the fog ends, and how many lamps
    float lamps[SPACE_LAMPS][4]; ///< where each one is, and how far it gets
    float lights[SPACE_LAMPS][4]; ///< its colour
} Scene;

/** @brief What is of each thing: that of shaders/thing.h, in the same order. */
typedef struct {
    float place[3][4]; ///< each row, by a corner, gives where it is
    float facing[3][4]; ///< the same, for which way it looks
    float tint[4]; ///< its colour
    float finish[4]; ///< shine, glow, and whether it has an image
} Thing;

/** @brief Something that has to be drawn. */
typedef struct {
    Thing thing; ///< what the shaders get
    Mesh mesh; ///< its shape
    SDL_GPUTexture *image; ///< what covers it, or NULL
    bool pixelated; ///< the pixels of that image are seen as squares
    bool no_shadow; ///< it does not give shadow
    bool through; ///< what is behind is seen: it is drawn at the end
    float far; ///< how far from the eye
    Vec3 middle; ///< the middle of what it fills
    float reach; ///< how far it gets from there
} Drawn;

/** @brief Where a scene is drawn. It is kept for the next picture. */
typedef struct {
    int width; ///< in pixels
    int height; ///< the same, downwards
    SDL_GPUTexture *seen; ///< what comes out
    SDL_GPUTexture *
        corners; ///< the same with four places looked at in each pixel, so that edges are soft; NULL if the card cannot
    SDL_GPUTexture *depth; ///< how far what is seen in each pixel is
} Canvas;

/** @brief How the view is turned: three directions, and how much is seen. */
typedef struct {
    Vec3 right; ///< of the picture
    Vec3 up; ///< of the picture
    Vec3 ahead; ///< where one looks
    float half_w; ///< half of what is seen at a distance of 1
    float half_h; ///< the same, from the middle up
    float near_; ///< see SpaceView
    float far_; ///< the same
} Eye;

/** @brief All that the module knows. */
static struct {
    SDL_GPUDevice *device; ///< the card for which all the rest is; NULL if it is not ready
    SDL_GPUGraphicsPipeline *solid; ///< what is not seen through
    SDL_GPUGraphicsPipeline *through; ///< what is
    SDL_GPUGraphicsPipeline *shade; ///< as the sun sees it
    SDL_GPUSampler *samplers[2]; ///< smoothly, and with its pixels seen
    SDL_GPUTexture *shadows; ///< how far the first thing that the sun finds is
    SDL_GPUTexture *white; ///< for what has no image
    SDL_GPUTextureFormat depth; ///< of all those that say how far
    SDL_GPUSampleCount many; ///< how many places are looked at in each pixel
    Canvas canvas[MAX_SCENES]; ///< one for each scene of a picture
    int used; ///< how many of them are of this picture
    SDL_GPUCommandBuffer *waiting[MAX_SCENES]; ///< what has to be drawn, until it is known that somebody will see it
    int waiting_count; ///< how many there are
    int picture; ///< which one it is
    bool failed; ///< it could not be made ready, and it has already been said
    bool open; ///< between space_begin() and space_end()
    Scene scene; ///< the one that is open
    Eye eye; ///< from where it is seen
    Vec3 from; ///< the same
    Vec3 looked; ///< the middle of the shadows
    float shadows_far; ///< how far there are shadows; 0 is none
    int lamps; ///< how many there are
    float width; ///< of the scene, in design units
    float height; ///< the same, downwards
    Drawn *things; ///< what there is in it
    int count; ///< how many
    int room; ///< for how many there is memory
} my; ///< the only one

// ---------- places and directions

/** @brief The two together. */
Vec3 vec3_add(Vec3 a, Vec3 b) {
    return (Vec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

/** @brief From b to a. */
Vec3 vec3_take(Vec3 a, Vec3 b) {
    return (Vec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

/** @brief Longer or shorter. */
Vec3 vec3_times(Vec3 a, float much) {
    return (Vec3){a.x * much, a.y * much, a.z * much};
}

/** @brief How much one goes along the other. */
float vec3_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

/** @brief What is square to both. */
Vec3 vec3_cross(Vec3 a, Vec3 b) {
    return (Vec3){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

/** @brief How long it is. */
float vec3_length(Vec3 a) {
    return SDL_sqrtf(vec3_dot(a, a));
}

/** @brief With a length of 1. */
Vec3 vec3_unit(Vec3 a) {
    float length = vec3_length(a);
    return length > 0 ? vec3_times(a, 1 / length) : (Vec3){0, 1, 0};
}

// ---------- between what is seen and where it is

/** @brief Two directions square to another one, and to each other. */
static void square_to(Vec3 ahead, Vec3 *right, Vec3 *up) {
    Vec3 side = vec3_cross(ahead, (Vec3){0, 1, 0});
    if (vec3_length(side) < .0001f) { // straight down: what is up in the picture is what was in front
        side = vec3_cross(ahead, (Vec3){0, 0, -1});
    }
    *right = vec3_unit(side);
    *up = vec3_cross(*right, ahead);
}

/** @brief How a view is turned. */
static Eye eye_of(const SpaceView *view, float width, float height) {
    Eye eye = {.ahead = vec3_unit(vec3_take(view->to, view->from))};
    square_to(eye.ahead, &eye.right, &eye.up);
    eye.half_h = SDL_tanf(SDL_clamp(view->wide > 0 ? view->wide : .8f, .01f, 3.f) / 2);
    eye.half_w = eye.half_h * width / SDL_max(height, 1.f);
    eye.near_ = view->near_ > 0 ? view->near_ : .1f;
    eye.far_ = SDL_max(view->far_ > 0 ? view->far_ : 200.f, eye.near_ * 2);
    return eye;
}

/** @brief Where a place is seen. */
bool space_seen(const SpaceView *view, float width, float height, Vec3 at, Vec2 *out) {
    Eye eye = eye_of(view, width, height);
    Vec3 way = vec3_take(at, view->from);
    float far = vec3_dot(way, eye.ahead);
    if (far < eye.near_) {
        return false;
    }
    *out = (Vec2){(vec3_dot(way, eye.right) / (far * eye.half_w) * .5f + .5f) * width,
        (.5f - vec3_dot(way, eye.up) / (far * eye.half_h) * .5f) * height};
    return true;
}

/** @brief Which way one looks through a point. */
Vec3 space_towards(const SpaceView *view, float width, float height, Vec2 point) {
    Eye eye = eye_of(view, width, height);
    Vec3 side = vec3_times(eye.right, (point.x / width * 2 - 1) * eye.half_w),
         up = vec3_times(eye.up, (1 - point.y / height * 2) * eye.half_h);
    return vec3_unit(vec3_add(eye.ahead, vec3_add(side, up)));
}

/** @brief Where a look gets to the ground. */
bool space_on_ground(Vec3 from, Vec3 towards, float height, Vec3 *out) {
    float far = SDL_fabsf(towards.y) > .00001f ? (height - from.y) / towards.y : -1;
    if (far < 0) {
        return false;
    }
    *out = vec3_add(from, vec3_times(towards, far));
    return true;
}

/** @brief Does a look go through a ball? */
bool space_hits_ball(Vec3 from, Vec3 towards, Vec3 middle, float radius, float *far_) {
    Vec3 way = vec3_take(middle, from);
    float along = vec3_dot(way, towards), aside = vec3_dot(way, way) - along * along;
    if (aside > radius * radius) {
        return false;
    }
    float half = SDL_sqrtf(radius * radius - aside), far = along - half < 0 ? along + half : along - half;
    if (far < 0) {
        return false;
    }
    if (far_) {
        *far_ = far;
    }
    return true;
}

// ---------- getting ready

/** @brief A program for the graphics card. */
static SDL_GPUShader *shader(
    const char *entry, int textures, const void *direct3d, size_t direct3d_size, const void *other, size_t other_size) {
    SDL_GPUShaderFormat has = SDL_GetGPUShaderFormats(my.device);
    bool is_direct3d = direct3d && (has & SDL_GPU_SHADERFORMAT_DXBC), metal = (has & SDL_GPU_SHADERFORMAT_MSL) != 0,
         pixels = textures >= 0;
    SDL_GPUShaderCreateInfo info = {.code = is_direct3d ? direct3d : other,
        .code_size = is_direct3d ? direct3d_size : other_size,
        .entrypoint = metal         ? entry
                      : is_direct3d ? (pixels ? "ps_main" : "vs_main")
                                    : "main",
        .format = metal         ? SDL_GPU_SHADERFORMAT_MSL
                  : is_direct3d ? SDL_GPU_SHADERFORMAT_DXBC
                                : SDL_GPU_SHADERFORMAT_SPIRV,
        .stage = pixels ? SDL_GPU_SHADERSTAGE_FRAGMENT : SDL_GPU_SHADERSTAGE_VERTEX,
        .num_samplers = pixels ? (Uint32)textures : 0,
        .num_uniform_buffers = 2};
    return SDL_CreateGPUShader(my.device, &info);
}
#ifdef SDL_PLATFORM_APPLE
/** One of the shaders: they are all in the same text. */
#define SHADER(name, entry, textures) shader(entry, textures, NULL, 0, space_metal, sizeof space_metal)
#elif defined SDL_PLATFORM_WINDOWS
/** One of the shaders, for Direct3D 12 and for Vulkan. */
#define SHADER(name, entry, textures) shader(entry, textures, name, sizeof name, name##_vulkan, sizeof name##_vulkan)
#else
/** One of the shaders, for Vulkan. */
#define SHADER(name, entry, textures) shader(entry, textures, NULL, 0, name##_vulkan, sizeof name##_vulkan)
#endif

/** @brief A way of drawing. */
static SDL_GPUGraphicsPipeline *pipeline(SDL_GPUShader *vertex, SDL_GPUShader *pixels, bool shade, bool through) {
    const SDL_GPUVertexAttribute PARTS[4] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(SpaceCorner, at)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(SpaceCorner, out)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(SpaceCorner, in_image)},
        {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(SpaceCorner, color)}};
    SDL_GPUVertexBufferDescription buffer = {0, sizeof(SpaceCorner), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
    SDL_GPUColorTargetDescription target = {.format = SEEN_FORMAT,
        .blend_state = {.enable_blend = through,
            .src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE,
            .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            .color_blend_op = SDL_GPU_BLENDOP_ADD,
            .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE,
            .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            .alpha_blend_op = SDL_GPU_BLENDOP_ADD}};
    return SDL_CreateGPUGraphicsPipeline(
        my.device, &(SDL_GPUGraphicsPipelineCreateInfo){.vertex_shader = vertex,
                       .fragment_shader = pixels,
                       .vertex_input_state = {&buffer, 1, PARTS, 4},
                       .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
                       .rasterizer_state = {.cull_mode = SDL_GPU_CULLMODE_BACK,
                           .front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE,
                           .enable_depth_clip = true},
                       .multisample_state = {.sample_count = shade ? SDL_GPU_SAMPLECOUNT_1 : my.many},
                       .depth_stencil_state = {.enable_depth_test = true,
                           .enable_depth_write = !through,
                           .compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL},
                       .target_info = {.color_target_descriptions = &target,
                           .num_color_targets = shade ? 0 : 1,
                           .has_depth_stencil_target = true,
                           .depth_stencil_format = my.depth}});
}

/** @brief A texture. */
static SDL_GPUTexture *texture(
    SDL_GPUTextureFormat format, SDL_GPUTextureUsageFlags usage, int width, int height, SDL_GPUSampleCount many) {
    return SDL_CreateGPUTexture(my.device, &(SDL_GPUTextureCreateInfo){.type = SDL_GPU_TEXTURETYPE_2D,
                                               .format = format,
                                               .usage = usage,
                                               .width = (Uint32)width,
                                               .height = (Uint32)height,
                                               .layer_count_or_depth = 1,
                                               .num_levels = 1,
                                               .sample_count = many});
}

/** @brief Draws the scenes of a picture or, if nobody is going to see it, lets them go: without a graphics card they take long. */
static void send(bool seen) {
    for (int i = 0; i < my.waiting_count; i++) {
        if (seen) {
            SDL_SubmitGPUCommandBuffer(my.waiting[i]);
        } else {
            SDL_CancelGPUCommandBuffer(my.waiting[i]);
        }
    }
    my.waiting_count = 0;
}

/** @brief All that is made only once. */
static bool get_ready(void) {
    if (my.device || my.failed) {
        return my.device && !my.failed;
    }
    my.device = gfx_device();
    if (!my.device) {
        return false; // the game has not been opened yet
    }
    gfx_before_sending(send);
    const SDL_GPUTextureUsageFlags READ = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    my.depth = SDL_GPUTextureSupportsFormat(my.device, SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTURETYPE_2D, READ)
                   ? SDL_GPU_TEXTUREFORMAT_D32_FLOAT
                   : SDL_GPU_TEXTUREFORMAT_D16_UNORM;
    my.many = SDL_GPUTextureSupportsSampleCount(my.device, SEEN_FORMAT, SDL_GPU_SAMPLECOUNT_4) &&
                      SDL_GPUTextureSupportsSampleCount(my.device, my.depth, SDL_GPU_SAMPLECOUNT_4)
                  ? SDL_GPU_SAMPLECOUNT_4
                  : SDL_GPU_SAMPLECOUNT_1;
    SDL_GPUShader *vertex = SHADER(space_vertex, "vs_main", -1), *pixels = SHADER(space_pixels, "ps_main", 2),
                  *sun_vertex = SHADER(shade_vertex, "shade_main", -1),
                  *sun_pixels = SHADER(shade_pixels, "shade_pixels_main", 1);
    if (vertex && pixels && sun_vertex && sun_pixels) {
        my.solid = pipeline(vertex, pixels, false, false);
        my.through = pipeline(vertex, pixels, false, true);
        my.shade = pipeline(sun_vertex, sun_pixels, true, false);
    }
    SDL_ReleaseGPUShader(my.device, vertex);
    SDL_ReleaseGPUShader(my.device, pixels);
    SDL_ReleaseGPUShader(my.device, sun_vertex);
    SDL_ReleaseGPUShader(my.device, sun_pixels);
    for (int i = 0; i < 2; i++) {
        SDL_GPUFilter filter = i ? SDL_GPU_FILTER_NEAREST : SDL_GPU_FILTER_LINEAR;
        my.samplers[i] = SDL_CreateGPUSampler(
            my.device, &(SDL_GPUSamplerCreateInfo){.min_filter = filter,
                           .mag_filter = filter,
                           .mipmap_mode = i ? SDL_GPU_SAMPLERMIPMAPMODE_NEAREST : SDL_GPU_SAMPLERMIPMAPMODE_LINEAR,
                           .max_lod = 1000}); // an image can be repeated along a wall
    }
    my.shadows = texture(my.depth, READ, SHADE_SIDE, SHADE_SIDE, SDL_GPU_SAMPLECOUNT_1);
    my.white = image_from_pixels((const Uint8[4]){255, 255, 255, 255}, 1, 1, false).texture;
    my.failed = !my.solid || !my.through || !my.shade || !my.samplers[0] || !my.samplers[1] || !my.shadows || !my.white;
    if (my.failed) {
        SDL_Log("There is no 3D: %s", SDL_GetError());
    }
    return !my.failed;
}

/** @brief A shape made of corners. */
Mesh mesh_from(const SpaceCorner *corners, int count) {
    Mesh made = {0};
    count -= count % 3;
    if (count <= 0 || !get_ready()) {
        return made;
    }
    Vec3 low = corners[0].at, high = low;
    for (int i = 1; i < count; i++) {
        Vec3 at = corners[i].at;
        low = (Vec3){SDL_min(low.x, at.x), SDL_min(low.y, at.y), SDL_min(low.z, at.z)};
        high = (Vec3){SDL_max(high.x, at.x), SDL_max(high.y, at.y), SDL_max(high.z, at.z)};
    }
    made.middle = vec3_times(vec3_add(low, high), .5f);
    for (int i = 0; i < count; i++) {
        made.reach = SDL_max(made.reach, vec3_length(vec3_take(corners[i].at, made.middle)));
    }
    Uint32 size = (Uint32)((size_t)count * sizeof *corners);
    SDL_GPUBuffer *buffer =
        SDL_CreateGPUBuffer(my.device, &(SDL_GPUBufferCreateInfo){.usage = SDL_GPU_BUFFERUSAGE_VERTEX, .size = size});
    SDL_GPUTransferBuffer *upload = SDL_CreateGPUTransferBuffer(
        my.device, &(SDL_GPUTransferBufferCreateInfo){.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = size});
    void *to = upload ? SDL_MapGPUTransferBuffer(my.device, upload, false) : NULL;
    SDL_GPUCommandBuffer *commands = buffer && to ? SDL_AcquireGPUCommandBuffer(my.device) : NULL;
    if (commands) {
        SDL_memcpy(to, corners, size);
        SDL_UnmapGPUTransferBuffer(my.device, upload);
        SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(commands);
        SDL_UploadToGPUBuffer(copy, &(SDL_GPUTransferBufferLocation){.transfer_buffer = upload},
            &(SDL_GPUBufferRegion){.buffer = buffer, .size = size}, false);
        SDL_EndGPUCopyPass(copy);
        SDL_SubmitGPUCommandBuffer(commands);
        made.corners = buffer;
        made.count = count;
    } else {
        SDL_Log("A shape could not be made: %s", SDL_GetError());
        SDL_ReleaseGPUBuffer(my.device, buffer);
    }
    if (upload) {
        SDL_ReleaseGPUTransferBuffer(my.device, upload);
    }
    return made;
}

/** @brief Gives the memory of a shape back. */
void mesh_free(Mesh *mesh) {
    if (mesh->corners) {
        SDL_ReleaseGPUBuffer(my.device, mesh->corners);
    }
    *mesh = (Mesh){0};
}

// ---------- a scene

/** @brief Writes a colour as light, where twice as much is twice as much. */
static void as_light(float out[4], Color color, Color usual, float much) {
    Color c = color.a ? color : usual;
    out[0] = (float)(c.r * c.r) / 65025.f * much;
    out[1] = (float)(c.g * c.g) / 65025.f * much;
    out[2] = (float)(c.b * c.b) / 65025.f * much;
}

/** @brief A row that says how far a place is in a direction: by `much`, and with `more` added. */
static void row(float out[4], Vec3 way, float much, float more) {
    out[0] = way.x * much;
    out[1] = way.y * much;
    out[2] = way.z * much;
    out[3] = more;
}

/** @brief How the sun sees the scene: all the same size, however far it is. */
static void aim_sun(Vec3 sun, float far) {
    Vec3 right, up;
    square_to(sun, &right, &up);
    float pixel = 2 * far / SHADE_SIDE, deep = far * SHADE_DEEP;
    // it only moves by whole pixels, or the edges of the shadows would boil when the view moves
    Vec3 at = my.looked;
    float x = SDL_floorf(vec3_dot(at, right) / pixel) * pixel, y = SDL_floorf(vec3_dot(at, up) / pixel) * pixel;
    row(my.scene.shade[0], right, 1 / far, -x / far);
    row(my.scene.shade[1], up, 1 / far, -y / far);
    row(my.scene.shade[2], sun, 1 / (deep + far), 1.f / SHADE_SIDE);
    my.scene.eye[3] = (deep - vec3_dot(at, sun)) / (deep + far);
    my.scene.sun[3] = pixel * 1.6f;
}

/** @brief From here on, a scene. */
void space_begin(const SpaceView *view, const SpaceLight *light, float width, float height) {
    static const SpaceLight DAY = {.shadows = 15};
    if (my.open) {
        SDL_Log("there is a space_begin() without its space_end()");
    }
    light = light ? light : &DAY;
    my.open = true;
    my.count = my.lamps = 0;
    my.width = width;
    my.height = height;
    my.from = view->from;
    my.looked = view->to;
    my.eye = eye_of(view, width, height);
    my.scene = (Scene){0};
    Eye *e = &my.eye;
    row(my.scene.seen[0], e->right, 1 / e->half_w, -vec3_dot(e->right, view->from) / e->half_w);
    row(my.scene.seen[1], e->up, 1 / e->half_h, -vec3_dot(e->up, view->from) / e->half_h);
    float deep = e->far_ / (e->far_ - e->near_);
    row(my.scene.seen[2], e->ahead, deep, -(vec3_dot(e->ahead, view->from) + e->near_) * deep);
    row(my.scene.seen[3], e->ahead, 1, -vec3_dot(e->ahead, view->from));
    row(my.scene.eye, view->from, 1, 0);
    Vec3 sun = vec3_unit(vec3_length(light->sun) > 0 ? light->sun : (Vec3){-1, -2, -1});
    row(my.scene.sun, sun, -1, 0);
    as_light(my.scene.sunlight, light->sun_color, color_hex(0xFFF2DC), 1.25f);
    as_light(my.scene.sky, light->sky, color_hex(0x9DB8E8), .8f);
    as_light(my.scene.ground, light->ground, color_hex(0x8C7A66), .8f);
    as_light(my.scene.fog, light->fog, COLOR_WHITE, 1);
    my.scene.fog[3] = light->fog_from;
    my.scene.rest[0] = light->fog_to > light->fog_from ? light->fog_to : 0;
    my.shadows_far = SDL_max(light->shadows, 0.f);
    if (my.shadows_far > 0) {
        aim_sun(sun, my.shadows_far);
    }
}

/** @brief A lamp. */
void space_lamp(Vec3 at, Color color, float reach) {
    if (my.open && my.lamps < SPACE_LAMPS && reach > 0) {
        row(my.scene.lamps[my.lamps], at, 1, reach);
        as_light(my.scene.lights[my.lamps++], color, COLOR_WHITE, 1);
    }
}

/** @brief Something in the scene. */
void space_draw(Mesh mesh, SpacePlace place, SpaceLook look) {
    if (!my.open || !mesh.corners) {
        return;
    }
    if (my.count == my.room) {
        int room = my.room ? my.room * 2 : 256;
        Drawn *more = SDL_realloc(my.things, (size_t)room * sizeof *more);
        if (!more) {
            return;
        }
        my.things = more;
        my.room = room;
    }
    float turn_s = SDL_sinf(place.turn), turn_c = SDL_cosf(place.turn), tilt_s = SDL_sinf(place.tilt),
          tilt_c = SDL_cosf(place.tilt), roll_s = SDL_sinf(place.roll), roll_c = SDL_cosf(place.roll);
    const Vec3 TURNED[3] = {
        {turn_c * roll_c + turn_s * tilt_s * roll_s, turn_s * tilt_s * roll_c - turn_c * roll_s, turn_s * tilt_c},
        {tilt_c * roll_s, tilt_c * roll_c, -tilt_s},
        {turn_c * tilt_s * roll_s - turn_s * roll_c, turn_s * roll_s + turn_c * tilt_s * roll_c, turn_c * tilt_c}};
    Vec3 size = {
        place.size.x > 0 ? place.size.x : 1, place.size.y > 0 ? place.size.y : 1, place.size.z > 0 ? place.size.z : 1};
    const float AT[3] = {place.at.x, place.at.y, place.at.z};
    Drawn *d = &my.things[my.count++];
    *d = (Drawn){
        .mesh = mesh, .image = look.image.texture, .pixelated = look.image.pixelated, .no_shadow = look.no_shadow};
    float middle[3];
    for (int i = 0; i < 3; i++) {
        Vec3 t = TURNED[i];
        row(d->thing.place[i], (Vec3){t.x * size.x, t.y * size.y, t.z * size.z}, 1, AT[i]);
        row(d->thing.facing[i], (Vec3){t.x / size.x, t.y / size.y, t.z / size.z}, 1, 0);
        const float *p = d->thing.place[i];
        middle[i] = p[0] * mesh.middle.x + p[1] * mesh.middle.y + p[2] * mesh.middle.z + p[3];
    }
    d->middle = (Vec3){middle[0], middle[1], middle[2]};
    d->reach = mesh.reach * SDL_max(size.x, SDL_max(size.y, size.z));
    d->far = vec3_dot(vec3_take(d->middle, my.from), my.eye.ahead);
    Color c = look.color.a ? look.color : COLOR_WHITE;
    d->through = c.a < 255;
    const float TINT[4] = {(float)c.r / 255.f, (float)c.g / 255.f, (float)c.b / 255.f, (float)c.a / 255.f};
    SDL_memcpy(d->thing.tint, TINT, sizeof TINT);
    d->thing.finish[0] = SDL_clamp(look.shine, 0.f, 1.f);
    d->thing.finish[1] = SDL_clamp(look.glow, 0.f, 1.f);
    d->thing.finish[2] = d->image ? 1 : 0;
}

/** @brief Is any of it seen? */
static bool in_view(const Drawn *d) {
    const Eye *e = &my.eye;
    Vec3 way = vec3_take(d->middle, my.from);
    float side = SDL_fabsf(vec3_dot(way, e->right)), up = SDL_fabsf(vec3_dot(way, e->up));
    return d->far > e->near_ - d->reach && d->far < e->far_ + d->reach &&
           side - d->far * e->half_w < d->reach * SDL_sqrtf(1 + e->half_w * e->half_w) &&
           up - d->far * e->half_h < d->reach * SDL_sqrtf(1 + e->half_h * e->half_h);
}

/** @brief Can its shadow be seen? */
static bool in_shade(const Drawn *d) {
    if (d->no_shadow || d->through) {
        return false;
    }
    for (int i = 0; i < 2; i++) {
        const float *r = my.scene.shade[i];
        float at = r[0] * d->middle.x + r[1] * d->middle.y + r[2] * d->middle.z + r[3];
        if (SDL_fabsf(at) > 1 + d->reach / my.shadows_far) {
            return false;
        }
    }
    return true;
}

/** @brief What is solid goes first, from near to far, so that what is hidden is not painted; then what is seen through, from far to near. */
static int SDLCALL in_order(const void *a, const void *b) {
    const Drawn *one = a, *two = b;
    if (one->through != two->through) {
        return one->through ? 1 : -1;
    }
    float first = one->through ? two->far : one->far, second = one->through ? one->far : two->far;
    return first < second ? -1 : first > second;
}

/** @brief Draws one thing. */
static void draw_one(SDL_GPUCommandBuffer *commands, SDL_GPURenderPass *pass, const Drawn *d, bool shade) {
    SDL_GPUTextureSamplerBinding read[2] = {
        {d->image ? d->image : my.white, my.samplers[d->pixelated]}, {my.shadows, my.samplers[1]}};
    SDL_BindGPUVertexBuffers(pass, 0, &(SDL_GPUBufferBinding){.buffer = d->mesh.corners}, 1);
    SDL_BindGPUFragmentSamplers(pass, 0, read, shade ? 1 : 2);
    SDL_PushGPUVertexUniformData(commands, 1, &d->thing, sizeof d->thing);
    SDL_PushGPUFragmentUniformData(commands, 1, &d->thing, sizeof d->thing);
    SDL_DrawGPUPrimitives(pass, (Uint32)d->mesh.count, 1, 0, 0);
}

/** @brief As the sun sees it. */
static void run_shade(SDL_GPUCommandBuffer *commands) {
    SDL_GPUDepthStencilTargetInfo depth = {.texture = my.shadows,
        .clear_depth = 1,
        .load_op = SDL_GPU_LOADOP_CLEAR,
        .store_op = SDL_GPU_STOREOP_STORE,
        .stencil_load_op = SDL_GPU_LOADOP_DONT_CARE,
        .stencil_store_op = SDL_GPU_STOREOP_DONT_CARE,
        .cycle = true};
    SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(commands, NULL, 0, &depth);
    SDL_BindGPUGraphicsPipeline(pass, my.shade);
    for (int i = 0; i < my.count; i++) {
        if (in_shade(&my.things[i])) {
            draw_one(commands, pass, &my.things[i], true);
        }
    }
    SDL_EndGPURenderPass(pass);
}

/** @brief As the player does. */
static void run_seen(SDL_GPUCommandBuffer *commands, const Canvas *on) {
    SDL_GPUColorTargetInfo color = {.texture = on->corners ? on->corners : on->seen,
        .load_op = SDL_GPU_LOADOP_CLEAR,
        .store_op = on->corners ? SDL_GPU_STOREOP_RESOLVE : SDL_GPU_STOREOP_STORE,
        .resolve_texture = on->corners ? on->seen : NULL,
        .cycle = true,
        .cycle_resolve_texture = on->corners != NULL};
    SDL_GPUDepthStencilTargetInfo depth = {.texture = on->depth,
        .clear_depth = 1,
        .load_op = SDL_GPU_LOADOP_CLEAR,
        .store_op = SDL_GPU_STOREOP_DONT_CARE,
        .stencil_load_op = SDL_GPU_LOADOP_DONT_CARE,
        .stencil_store_op = SDL_GPU_STOREOP_DONT_CARE,
        .cycle = true};
    SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(commands, &color, 1, &depth);
    SDL_GPUGraphicsPipeline *now = NULL;
    for (int i = 0; i < my.count; i++) {
        const Drawn *d = &my.things[i];
        if (in_view(d)) {
            SDL_GPUGraphicsPipeline *with = d->through ? my.through : my.solid;
            if (with != now) {
                SDL_BindGPUGraphicsPipeline(pass, with);
                now = with;
            }
            draw_one(commands, pass, d, false);
        }
    }
    SDL_EndGPURenderPass(pass);
}

/** @brief Where this scene is drawn, or NULL. */
static Canvas *canvas_for(int width, int height) {
    if (my.picture != gfx_pictures()) {
        my.picture = gfx_pictures();
        my.used = 0;
    }
    if (my.used == MAX_SCENES) {
        SDL_Log("too many scenes in a picture: %d at most", MAX_SCENES);
        return NULL;
    }
    Canvas *c = &my.canvas[my.used++];
    if (c->width != width || c->height != height || !c->seen || !c->depth ||
        (my.many != SDL_GPU_SAMPLECOUNT_1 && !c->corners)) {
        SDL_ReleaseGPUTexture(my.device, c->seen);
        SDL_ReleaseGPUTexture(my.device, c->corners);
        SDL_ReleaseGPUTexture(my.device, c->depth);
        bool soft = my.many != SDL_GPU_SAMPLECOUNT_1;
        *c = (Canvas){width, height,
            texture(SEEN_FORMAT, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER, width, height,
                SDL_GPU_SAMPLECOUNT_1),
            soft ? texture(SEEN_FORMAT, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, width, height, my.many) : NULL,
            texture(my.depth, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET, width, height, my.many)};
        if (!c->seen || !c->depth || (soft && !c->corners)) {
            SDL_Log("There is no room for a scene: %s", SDL_GetError());
            return NULL;
        }
    }
    return c;
}

/** @brief Gets all of it ready to be drawn, and gives its image. */
Image space_end(void) {
    if (!my.open) {
        SDL_Log("there is a space_end() without its space_begin()");
        return (Image){0};
    }
    my.open = false;
    Image out = {.width = my.width, .height = my.height, .right = 1, .bottom = 1};
    if (my.width <= 0 || my.height <= 0 || !get_ready()) {
        return out;
    }
    float detail = SDL_min(pixels_per_unit, LONGEST / SDL_max(my.width, my.height));
    int width = (int)SDL_ceilf(my.width * detail - .01f), height = (int)SDL_ceilf(my.height * detail - .01f);
    Canvas *on = canvas_for(SDL_max(width, 1), SDL_max(height, 1));
    SDL_GPUCommandBuffer *commands = on ? SDL_AcquireGPUCommandBuffer(my.device) : NULL;
    if (!commands) {
        return out;
    }
    my.scene.rest[1] = (float)my.lamps;
    SDL_qsort(my.things, (size_t)my.count, sizeof *my.things, in_order);
    SDL_PushGPUVertexUniformData(commands, 0, &my.scene, sizeof my.scene);
    SDL_PushGPUFragmentUniformData(commands, 0, &my.scene, sizeof my.scene);
    if (my.shadows_far > 0) {
        run_shade(commands);
    }
    run_seen(commands, on);
    my.waiting[my.waiting_count++] = commands;
    out.texture = on->seen;
    out.right = my.width * detail / (float)on->width;
    out.bottom = my.height * detail / (float)on->height;
    return out;
}
