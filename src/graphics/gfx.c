/**
 * @file gfx.c
 * @brief The graphics card, and each picture from beginning to end. What is drawn is in the other files of this folder.
 */
#include "graphics/gfx.h"
#include "graphics/borrowed.h"
#include "graphics/inside.h"
#include "graphics/writing.h"
#include <stddef.h>
// the shaders: for Vulkan always and, on Windows, also for Direct3D 12, already compiled. On a Mac, for Metal, which compiles them itself
#ifdef SDL_PLATFORM_APPLE
#include "draw_metal.h"
#include "screen_metal.h"
/** The formats in which the shaders are. */
#define SHADER_FORMATS SDL_GPU_SHADERFORMAT_MSL
/** One of the shaders: each file has all those of its kind. */
#define SHADER(name) SHADER_##name
/** Where each thing is drawn. */
#define SHADER_draw_vertex ((Code){draw_metal, sizeof draw_metal})
/** What colour each pixel has. */
#define SHADER_draw_pixels SHADER_draw_vertex
/** The effects of the whole screen. */
#define SHADER_screen_pixels ((Code){screen_metal, sizeof screen_metal})
#else
#include "draw_pixels_vulkan.h"
#include "draw_vertex_vulkan.h"
#include "screen_pixels_vulkan.h"
#endif
#ifdef SDL_PLATFORM_WINDOWS
/** How the files of Direct3D 12 call a byte. */
typedef unsigned char BYTE;
#include "draw_pixels.h"
#include "draw_vertex.h"
#include "screen_pixels.h"
/** The formats in which the shaders are. */
#define SHADER_FORMATS (SDL_GPU_SHADERFORMAT_DXBC | SDL_GPU_SHADERFORMAT_SPIRV)
/** One of the shaders, for the graphics in use. */
#define SHADER(name) (direct3d ? (Code){name, sizeof name} : (Code){name##_vulkan, sizeof name##_vulkan})
#elif !defined SDL_PLATFORM_APPLE
/** The formats in which the shaders are. */
#define SHADER_FORMATS SDL_GPU_SHADERFORMAT_SPIRV
/** One of the shaders, for the graphics in use. */
#define SHADER(name) ((Code){name##_vulkan, sizeof name##_vulkan})
#endif
#define STB_IMAGE_WRITE_IMPLEMENTATION
/** Names of files are in UTF-8: without it, a folder such as José is not found on Windows. */
#define STBIW_WINDOWS_UTF8
#include "stb_image_write.h"

Rect view_area;
Rect safe_area;
Vec2 design_size = {1280, 720};
static bool can_be_tall; ///< see GfxSetup.tall
static int unsafe[4]; ///< see gfx_safe()
float pixels_per_unit = 1;
static SDL_Window *window; ///< where it is shown
static SDL_GPUGraphicsPipeline *draw_pipelines[ON_COUNT][JOIN_COUNT]; ///< to draw
static SDL_GPUGraphicsPipeline
    *own_pipelines[ON_COUNT][JOIN_COUNT]; ///< the same with the effects of the game, if it has any
static SDL_GPUGraphicsPipeline *screen_pipelines[ON_COUNT][2]; ///< for the effects of the screen; the second ones add
static SDL_GPUSampler *samplers[2]; ///< how textures are read: smoothly, and directly
static bool direct3d; ///< it is Direct3D 12, and not Vulkan
static int pictures; ///< see gfx_pictures()
static void (*before_sending)(bool seen); ///< see gfx_before_sending()
static int lost; ///< pictures in a row that the graphics card has not taken

/** @brief A shader, already compiled. */
typedef struct {
    const void *bytes; ///< what it is
    size_t size; ///< how many bytes
} Code;

/**
 * @brief Creates a program for the graphics card.
 * @param code the shader
 * @param textures how many it reads, or -1 if it is the one for vertices
 * @return the program
 */
static SDL_GPUShader *shader(Code code, int textures) {
    bool for_pixels = textures >= 0;
    SDL_GPUShaderCreateInfo info = {.code = code.bytes,
        .code_size = code.size,
        .entrypoint =
            SHADER_FORMATS == SDL_GPU_SHADERFORMAT_SPIRV || (!direct3d && SHADER_FORMATS != SDL_GPU_SHADERFORMAT_MSL)
                ? "main"
            : for_pixels ? "ps_main"
                         : "vs_main",
        .format = direct3d                                     ? SDL_GPU_SHADERFORMAT_DXBC
                  : SHADER_FORMATS == SDL_GPU_SHADERFORMAT_MSL ? SDL_GPU_SHADERFORMAT_MSL
                                                               : SDL_GPU_SHADERFORMAT_SPIRV,
        .stage = for_pixels ? SDL_GPU_SHADERSTAGE_FRAGMENT : SDL_GPU_SHADERSTAGE_VERTEX,
        .num_samplers = for_pixels ? (Uint32)textures : 0,
        .num_uniform_buffers = 1};
    return SDL_CreateGPUShader(inside.device, &info);
}

/** @brief Prepares a way of drawing: with which programs, on which format and how the colours join. */
static SDL_GPUGraphicsPipeline *make_pipeline(
    SDL_GPUShader *vertex, SDL_GPUShader *pixels, SDL_GPUTextureFormat format, Join join) {
    const SDL_GPUVertexAttribute PARTS[4] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, x)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Vertex, u)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Vertex, across)},
        {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(Vertex, color)}};
    SDL_GPUVertexBufferDescription buffer = {0, sizeof(Vertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
    SDL_GPUBlendFactor rest = join == JOIN_ADD ? SDL_GPU_BLENDFACTOR_ONE : SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    SDL_GPUColorTargetDescription target = {.format = format,
        .blend_state = {.enable_blend = join != JOIN_REPLACE,
            .src_color_blendfactor = join == JOIN_MULTIPLY ? SDL_GPU_BLENDFACTOR_DST_COLOR : SDL_GPU_BLENDFACTOR_ONE,
            .dst_color_blendfactor = rest,
            .color_blend_op = SDL_GPU_BLENDOP_ADD,
            // light and shadow do not cover: in a layer, what is behind is still seen through them
            .src_alpha_blendfactor =
                join == JOIN_ADD || join == JOIN_MULTIPLY ? SDL_GPU_BLENDFACTOR_ZERO : SDL_GPU_BLENDFACTOR_ONE,
            .dst_alpha_blendfactor = join == JOIN_MULTIPLY ? SDL_GPU_BLENDFACTOR_ONE : rest,
            .alpha_blend_op = SDL_GPU_BLENDOP_ADD}};
    return SDL_CreateGPUGraphicsPipeline(
        inside.device, &(SDL_GPUGraphicsPipelineCreateInfo){.vertex_shader = vertex,
                           .fragment_shader = pixels,
                           .vertex_input_state = {&buffer, 1, PARTS, 4},
                           .rasterizer_state = {.enable_depth_clip = true},
                           .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
                           .target_info = {.color_target_descriptions = &target, .num_color_targets = 1}});
}

/** @brief And with the effects of the game. Without them it can be played the same: what has one is drawn as it is. */
static void make_own_pipelines(SDL_GPUShader *vertex, const GfxEffects *own, const SDL_GPUTextureFormat *formats) {
    Code code = SHADER_FORMATS == SDL_GPU_SHADERFORMAT_MSL ? (Code){own->metal, own->metal_size}
                : direct3d                                 ? (Code){own->direct3d, own->direct3d_size}
                                                           : (Code){own->vulkan, own->vulkan_size};
    SDL_GPUShader *pixels = code.bytes ? shader(code, 1) : NULL;
    if (!pixels) {
        SDL_Log("The effects of the game are not there: %s",
            code.bytes ? SDL_GetError() : "they were not compiled for this card");
        return;
    }
    for (int on = 0; on < ON_COUNT; on++) {
        for (Join join = 0; join < JOIN_COUNT; join++) {
            own_pipelines[on][join] = make_pipeline(vertex, pixels, formats[on], join);
        }
    }
    SDL_ReleaseGPUShader(inside.device, pixels);
}

/** @brief Prepares all the ways of drawing. */
static bool make_pipelines(const GfxEffects *own) {
    const SDL_GPUTextureFormat FORMATS[ON_COUNT] = {
        SDL_GetGPUSwapchainTextureFormat(inside.device, window), OWN_FORMAT, LIGHT_FORMAT};
    SDL_GPUShader *vertex = shader(SHADER(draw_vertex), -1), *draw = shader(SHADER(draw_pixels), 1),
                  *screen = shader(SHADER(screen_pixels), 2);
    bool ok = vertex && draw && screen;
    for (int on = 0; ok && on < ON_COUNT; on++) {
        for (int add = 0; ok && add < 2; add++) {
            screen_pipelines[on][add] = make_pipeline(vertex, screen, FORMATS[on], add ? JOIN_ADD : JOIN_REPLACE);
            ok = screen_pipelines[on][add];
        }
        for (Join join = 0; ok && join < JOIN_COUNT; join++) {
            draw_pipelines[on][join] = make_pipeline(vertex, draw, FORMATS[on], join);
            ok = draw_pipelines[on][join];
        }
    }
    if (ok && own) {
        make_own_pipelines(vertex, own, FORMATS);
    }
    SDL_ReleaseGPUShader(inside.device, vertex);
    SDL_ReleaseGPUShader(inside.device, draw);
    SDL_ReleaseGPUShader(inside.device, screen);
    return ok;
}

/** @brief The way of drawing on the window or on OWN_FORMAT. */
SDL_GPUGraphicsPipeline *pipeline_for(int on, Join join, bool own_effect) {
    return own_effect && own_pipelines[on][join] ? own_pipelines[on][join] : draw_pipelines[on][join];
}

/** @brief The way of putting the effects of the screen. */
SDL_GPUGraphicsPipeline *pipeline_screen(int on, bool add) {
    return screen_pipelines[on][add];
}

/** @brief How a texture is read. */
SDL_GPUSampler *sampler_for(bool direct) {
    return samplers[direct];
}

/** @brief Creates a texture that can be drawn on. */
SDL_GPUTexture *texture_to_draw_on(SDL_GPUTextureFormat format, int width, int height) {
    return SDL_CreateGPUTexture(
        inside.device, &(SDL_GPUTextureCreateInfo){.type = SDL_GPU_TEXTURETYPE_2D,
                           .format = format,
                           .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
                           .width = (Uint32)width,
                           .height = (Uint32)height,
                           .layer_count_or_depth = 1,
                           .num_levels = 1});
}

/** @brief Turns vertical sync on or off. */
bool gfx_set_vsync(bool on) {
    SDL_GPUPresentMode m = SDL_GPU_PRESENTMODE_VSYNC;
    if (!on) {
        m = SDL_WindowSupportsGPUPresentMode(inside.device, window, SDL_GPU_PRESENTMODE_IMMEDIATE)
                ? SDL_GPU_PRESENTMODE_IMMEDIATE
            : SDL_WindowSupportsGPUPresentMode(inside.device, window, SDL_GPU_PRESENTMODE_MAILBOX)
                ? SDL_GPU_PRESENTMODE_MAILBOX
                : m;
    }
    return SDL_SetGPUSwapchainParameters(inside.device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, m);
}

/**
 * @brief Opens the graphics card, asking for as little as possible: old ones are also good enough for this.
 *
 * On Windows, SDL tries Direct3D 12 first, and then Vulkan. With SDL_GPU_DRIVER=vulkan, only the second one.
 * @return NULL if there is no way; SDL_GetError() says why
 */
static SDL_GPUDevice *open_card(void) {
    SDL_PropertiesID ask = SDL_CreateProperties();
    SDL_SetBooleanProperty(ask, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN, false);
    SDL_SetBooleanProperty(ask, SDL_PROP_GPU_DEVICE_CREATE_VERBOSE_BOOLEAN, false);
    SDL_SetBooleanProperty(
        ask, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_SPIRV_BOOLEAN, SHADER_FORMATS & SDL_GPU_SHADERFORMAT_SPIRV);
    SDL_SetBooleanProperty(
        ask, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_MSL_BOOLEAN, SHADER_FORMATS & SDL_GPU_SHADERFORMAT_MSL);
    SDL_SetBooleanProperty(
        ask, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_DXBC_BOOLEAN, SHADER_FORMATS & SDL_GPU_SHADERFORMAT_DXBC);
    // Intel cards of 2013 and 2014
    SDL_SetBooleanProperty(ask, SDL_PROP_GPU_DEVICE_CREATE_D3D12_ALLOW_FEWER_RESOURCE_SLOTS_BOOLEAN, true);
    // what is not used does not have to be there
    SDL_SetBooleanProperty(ask, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_CLIP_DISTANCE_BOOLEAN, false);
    SDL_SetBooleanProperty(ask, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_DEPTH_CLAMPING_BOOLEAN, false);
    SDL_SetBooleanProperty(ask, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_INDIRECT_DRAW_FIRST_INSTANCE_BOOLEAN, false);
    SDL_SetBooleanProperty(ask, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_ANISOTROPY_BOOLEAN, false);
    SDL_GPUDevice *card = SDL_CreateGPUDeviceWithProperties(ask);
    SDL_DestroyProperties(ask);
    return card;
}

/** @brief Gets the graphics card and everything else ready. */
bool gfx_init(SDL_Window *main, const GfxSetup *setup) {
    can_be_tall = setup->tall;
    window = main;
    inside.device = open_card();
    if (!inside.device || !SDL_ClaimWindowForGPUDevice(inside.device, main)) {
        return false;
    }
    direct3d = (SDL_GetGPUShaderFormats(inside.device) & SDL_GPU_SHADERFORMAT_DXBC) != 0;
    SDL_SetGPUAllowedFramesInFlight(inside.device, 1); // nothing waits in a queue: what is drawn is the latest
    for (int direct = 0; direct < 2; direct++) {
        SDL_GPUFilter filter = direct ? SDL_GPU_FILTER_NEAREST : SDL_GPU_FILTER_LINEAR;
        samplers[direct] = SDL_CreateGPUSampler(inside.device,
            &(SDL_GPUSamplerCreateInfo){.min_filter = filter,
                .mag_filter = filter,
                .mipmap_mode = direct ? SDL_GPU_SAMPLERMIPMAPMODE_NEAREST : SDL_GPU_SAMPLERMIPMAPMODE_LINEAR,
                .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
                .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
                .max_lod = 1000});
    }
    return samplers[0] && samplers[1] && make_pipelines(setup->effects) &&
           batches_init(setup->triangles > 0 ? setup->triangles : DEFAULT_TRIANGLES) && letters_init(setup->font);
}

/** @brief In a test, no letter comes later. */
void gfx_wait_letters(bool on) {
    borrowed_wait(on);
}

/** @brief The language of the game. */
void gfx_language(const char *code) {
    borrowed_language(code);
    writing_language(code);
}

/** @brief The graphics card, for SDL. */
SDL_GPUDevice *gfx_device(void) {
    return inside.device;
}

/** @brief How many pictures have been started. */
int gfx_pictures(void) {
    return pictures;
}

/** @brief How many vertices the last picture had. */
int gfx_vertices(void) {
    return batches_vertices();
}

/** @brief What a module has to send goes before what is drawn with it. */
void gfx_before_sending(void (*send)(bool seen)) {
    before_sending = send;
}

/** @brief Tells it to the module, if there is one. */
static void tell_module(bool seen) {
    if (before_sending) {
        before_sending(seen);
    }
}

/** How many pictures of gfx_frame_unseen() the graphics card can have at once, as with a window. */
#define FLYING 2

static SDL_GPUFence *flying[FLYING]; ///< those that it has now
static SDL_GPUTexture *unseen; ///< where they are drawn
static int unseen_w; ///< how wide it is, in pixels
static int unseen_h; ///< and how high

/** @brief Waits for a picture that was sent by gfx_frame_unseen(). */
static void wait_for(int which) {
    if (flying[which]) {
        SDL_WaitForGPUFences(inside.device, true, &flying[which], 1);
        SDL_ReleaseGPUFence(inside.device, flying[which]);
        flying[which] = NULL;
    }
}

/** @brief Gives everything back: closing the graphics card frees all that it had. */
void gfx_quit(void) {
    borrowed_quit();
    if (inside.device) {
        tell_module(false);
        SDL_WaitForGPUIdle(inside.device);
        for (int i = 0; i < FLYING; i++) {
            wait_for(i);
        }
        if (unseen) {
            SDL_ReleaseGPUTexture(inside.device, unseen);
            unseen = NULL;
        }
        SDL_ReleaseWindowFromGPUDevice(inside.device, window);
        SDL_DestroyGPUDevice(inside.device);
        inside.device = NULL;
    }
}

/** @brief Waits until another picture can be drawn: whatever the player does meanwhile is in the next one. */
void gfx_wait(void) {
    if (!SDL_WaitForGPUSwapchain(inside.device, window)) {
        lost++;
    }
}

/** @brief Has the graphics card stopped answering, for example because its driver has been updated? */
bool gfx_lost(void) {
    return lost > 90;
}

/** Pictures in a row that are not sent, after which what they have asked for is given back. */
#define UNSENT_MOST 60

static int unsent; ///< how many there have been

/**
 * @brief Is the graphics card still there? It is asked for something very small before each picture: if it has gone, SDL
 * does not notice until it is in the middle of drawing, and then the whole program closes.
 * @return false if nothing can be drawn now
 */
static bool answers(void) {
    // the memory of a picture is given back when something is sent or waited for, and one that nobody sees is not sent:
    // with the window minimized, in Direct3D, it would grow for ever
    if (inside.device && ++unsent >= UNSENT_MOST) {
        unsent = 0;
        SDL_WaitForGPUIdle(inside.device);
    }
    SDL_GPUBuffer *b = inside.device ? SDL_CreateGPUBuffer(inside.device,
                                           &(SDL_GPUBufferCreateInfo){.usage = SDL_GPU_BUFFERUSAGE_VERTEX, .size = 64})
                                     : NULL;
    if (inside.device && !b) {
        lost += 40; // three times, so that it is not for a moment without memory
        return false;
    }
    if (b) {
        SDL_ReleaseGPUBuffer(inside.device, b);
    }
    return true;
}

/** @brief What time it is, and whether things can move on their own. */
void gfx_moment(float time, bool calm) {
    inside.time = time;
    inside.calm = calm;
}

/** @brief How much of the window cannot be used. */
void gfx_safe(int left, int top, int right, int bottom) {
    unsafe[0] = left;
    unsafe[1] = top;
    unsafe[2] = right;
    unsafe[3] = bottom;
}

/** @brief Draws only the layers of a picture that was not shown. */
static void draw_kept(void) {
    inside.keeps = false;
    tell_module(true);
    SDL_GPUCommandBuffer *commands = SDL_AcquireGPUCommandBuffer(inside.device);
    if (!commands) {
        return;
    }
    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(commands);
    batches_send(copy);
    letters_send(copy);
    SDL_EndGPUCopyPass(copy);
    batches_run_layers(commands);
    SDL_SubmitGPUCommandBuffer(commands);
}

/** @brief Starts a picture, and works out the scale so that the space of the game fits. */
bool gfx_frame_begin(int width, int height) {
    if (width < 8 || height < 8 || !answers()) {
        return false;
    }
    if (inside
            .keeps) { // the last picture was not shown, such as with the window minimized, but something of it is still wanted
        draw_kept();
    }
    tell_module(false); // what is left is of a picture that nobody has seen
    design_size = can_be_tall && height > width ? (Vec2){720, 1280} : (Vec2){1280, 720};
    pixels_per_unit = SDL_min((float)width / design_size.x, (float)height / design_size.y);
    view_area.w = (float)width / pixels_per_unit;
    view_area.h = (float)height / pixels_per_unit;
    view_area.x = (design_size.x - view_area.w) * .5f;
    view_area.y = (design_size.y - view_area.h) * .5f;
    float left = (float)unsafe[0] / pixels_per_unit, top = (float)unsafe[1] / pixels_per_unit;
    safe_area = (Rect){view_area.x + left, view_area.y + top, view_area.w - left - (float)unsafe[2] / pixels_per_unit,
        view_area.h - top - (float)unsafe[3] / pixels_per_unit};
    pictures++;
    letters_begin();
    layers_begin();
    batches_begin(width, height);
    transform_restart((Transform){
        pixels_per_unit, 0, 0, pixels_per_unit, -view_area.x * pixels_per_unit, -view_area.y * pixels_per_unit});
    return true;
}

/** @brief Writes a picture: as a PNG or, if its name ends in .rgba, only its size and its pixels, for whoever wants to count with them. */
static bool write_picture(const char *path, Uint32 width, Uint32 height, const void *pixels) {
    size_t n = SDL_strlen(path);
    if (n < 5 || SDL_strcmp(path + n - 5, ".rgba") != 0) {
        return stbi_write_png(path, (int)width, (int)height, 4, pixels, (int)width * 4);
    }
    SDL_IOStream *file = SDL_IOFromFile(path, "wb");
    size_t size = (size_t)width * height * 4;
    bool ok =
        file && SDL_WriteU32LE(file, width) && SDL_WriteU32LE(file, height) && SDL_WriteIO(file, pixels, size) == size;
    return SDL_CloseIO(file) && ok;
}

/** @brief Sends some orders to the graphics card, and waits until they are done. False if they are not. */
static bool is_drawn(SDL_GPUCommandBuffer *commands) {
    SDL_GPUFence *fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    bool ok = fence && SDL_WaitForGPUFences(inside.device, true, &fence, 1);
    if (fence) {
        SDL_ReleaseGPUFence(inside.device, fence);
    }
    return ok;
}

/** @brief Saves a texture. It waits for the graphics card, so it is only for tests. False if it is not there. */
static bool save_png(SDL_GPUCommandBuffer *commands, SDL_GPUTexture *texture, const char *png) {
    Uint32 width = (Uint32)inside.target_w, height = (Uint32)inside.target_h;
    SDL_GPUTransferBuffer *download = SDL_CreateGPUTransferBuffer(inside.device,
        &(SDL_GPUTransferBufferCreateInfo){.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, .size = width * height * 4});
    if (!download) {
        SDL_Log("%s cannot be saved: %s", png, SDL_GetError());
        SDL_SubmitGPUCommandBuffer(commands);
        return false;
    }
    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(commands);
    SDL_DownloadFromGPUTexture(copy, &(SDL_GPUTextureRegion){.texture = texture, .w = width, .h = height, .d = 1},
        &(SDL_GPUTextureTransferInfo){download, 0, width, height});
    SDL_EndGPUCopyPass(copy);
    const void *pixels = is_drawn(commands) ? SDL_MapGPUTransferBuffer(inside.device, download, false) : NULL;
    bool ok = pixels && write_picture(png, width, height, pixels);
    if (!ok) {
        SDL_Log("%s cannot be written", png);
    }
    if (pixels) {
        SDL_UnmapGPUTransferBuffer(inside.device, download);
    }
    SDL_ReleaseGPUTransferBuffer(inside.device, download);
    return ok;
}

/** @brief Draws on a texture all that there is in this picture. own: it is not the window. */
static void draw_all(SDL_GPUCommandBuffer *commands, SDL_GPUTexture *target, bool own, Color back) {
    unsent = 0;
    tell_module(true);
    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(commands);
    batches_send(copy);
    letters_send(copy);
    SDL_EndGPUCopyPass(copy);
    batches_run_layers(commands);
    inside.keeps = false;
    SDL_GPUTexture *before = screen_wanted() ? screen_texture(inside.target_w, inside.target_h) : NULL;
    if (before) {
        batches_run_screen(commands, before, true, back);
        screen_run(commands, target, own);
    } else {
        batches_run_screen(commands, target, own, back);
    }
}

/** @brief Sends the picture to the graphics card. */
bool gfx_frame_end(Color back, const char *png) {
    SDL_GPUCommandBuffer *commands = SDL_AcquireGPUCommandBuffer(inside.device);
    if (!commands) {
        lost++;
        return false;
    }
    SDL_GPUTexture *target = NULL;
    if (png) {
        target = texture_to_draw_on(OWN_FORMAT, inside.target_w, inside.target_h);
    } else if (!SDL_WaitAndAcquireGPUSwapchainTexture(commands, window, &target, NULL, NULL)) {
        SDL_CancelGPUCommandBuffer(commands);
        lost++;
        return false;
    }
    if (!target) { // the window cannot be seen now
        SDL_SubmitGPUCommandBuffer(commands);
        return !png;
    }
    draw_all(commands, target, png != NULL, back);
    if (png) {
        bool saved = save_png(commands, target, png);
        SDL_ReleaseGPUTexture(inside.device, target);
        return saved;
    }
    lost = SDL_SubmitGPUCommandBuffer(commands) ? 0 : lost + 1;
    return !lost;
}

/** @brief Draws the picture where nobody sees it, and goes on. */
bool gfx_frame_unseen(Color back) {
    static int turn;
    turn = (turn + 1) % FLYING;
    wait_for(turn);
    if (!unseen || unseen_w != inside.target_w || unseen_h != inside.target_h) {
        if (unseen) {
            SDL_ReleaseGPUTexture(inside.device, unseen);
        }
        unseen = texture_to_draw_on(OWN_FORMAT, inside.target_w, inside.target_h);
        unseen_w = inside.target_w;
        unseen_h = inside.target_h;
    }
    SDL_GPUCommandBuffer *commands = unseen ? SDL_AcquireGPUCommandBuffer(inside.device) : NULL;
    if (!commands) {
        lost++;
        return false;
    }
    draw_all(commands, unseen, true, back);
    flying[turn] = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    lost = flying[turn] ? 0 : lost + 1;
    return !lost;
}

/** @brief Draws the picture where nobody sees it, and waits until it is finished. */
float gfx_frame_measure(Color back) {
    SDL_GPUTexture *target = texture_to_draw_on(OWN_FORMAT, inside.target_w, inside.target_h);
    SDL_GPUCommandBuffer *commands = target ? SDL_AcquireGPUCommandBuffer(inside.device) : NULL;
    Uint64 start = SDL_GetTicksNS();
    bool ok = commands;
    if (commands) {
        draw_all(commands, target, true, back);
        ok = is_drawn(commands);
    }
    float ms = (float)(SDL_GetTicksNS() - start) / 1e6f;
    if (target) {
        SDL_ReleaseGPUTexture(inside.device, target);
    }
    return ok ? ms : -1;
}
