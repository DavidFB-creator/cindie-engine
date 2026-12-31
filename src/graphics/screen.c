/**
 * @file screen.c
 * @brief The effects of the whole screen. The game is drawn on a texture, and from there it goes to the window through a shader.
 *
 * Bloom and blur need copies of the screen that are smaller and smaller: each one is out of focus twice as far as the one before.
 * Coming back from the smallest one to the biggest, adding them, leaves a light that is soft both near and far.
 */
#include "graphics/screen.h"
#include "graphics/inside.h"

/** How many smaller copies of the screen there are. */
#define COPIES 5
/** Format of those copies: it can keep more light than what is seen. */
#define LIGHT_FORMAT SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT

/** @brief What the shader does. */
enum { DO_FINISH, DO_SMALLER, DO_BIGGER };

/** @brief What shaders/screen gets: it has to be the same there, and in groups of four. */
typedef struct {
    float task; ///< one of DO_
    float width; ///< of what is read, in pixels
    float height; ///< the same
    float time; ///< seconds
    float curve; ///< see ScreenEffects, as the rest
    float lines; ///< how much
    float split; ///< how much
    float bloom; ///< how much
    float corners; ///< how much
    float grain; ///< how much
    float blur; ///< how much
    float from; ///< what is less bright than this gives no light
    float shake[2]; ///< how far the picture is from its place, from 0 to 1
    float unused[2]; ///< to complete the group
} ScreenLook;

ScreenEffects screen_effects;
static SDL_GPUTexture *whole; ///< the screen, before the effects
static SDL_GPUTexture *copies[COPIES]; ///< each one, half the size of the one before
static int whole_w; ///< width of the screen, in pixels
static int whole_h; ///< its height

/** @brief Is there any effect now? */
bool screen_wanted(void) {
    const ScreenEffects *e = &screen_effects;
    return e->curve > 0 || e->lines > 0 || e->split > 0 || e->bloom > 0 || e->corners > 0 || e->blur > 0 ||
           (!inside.calm && (e->grain > 0 || e->shake > 0));
}

/** @brief Frees a texture, if there is one. */
static void release(SDL_GPUTexture **texture) {
    if (*texture) {
        SDL_ReleaseGPUTexture(inside.device, *texture);
        *texture = NULL;
    }
}

/** @brief The width or the height of one of the copies. */
static int copy_side(int side, int which) {
    return SDL_max(side >> (which + 1), 1);
}

/** @brief The texture on which the screen is drawn. It is only made when it is needed, or when the window changes. */
SDL_GPUTexture *screen_texture(int width, int height) {
    if (whole && whole_w == width && whole_h == height) {
        return whole;
    }
    release(&whole);
    whole_w = width;
    whole_h = height;
    whole = texture_to_draw_on(OWN_FORMAT, width, height);
    for (int i = 0; i < COPIES; i++) {
        release(&copies[i]);
        copies[i] = texture_to_draw_on(LIGHT_FORMAT, copy_side(width, i), copy_side(height, i));
        if (!copies[i]) {
            release(&whole);
        }
    }
    return whole;
}

/** @brief One step: reads one texture, or two, and draws another one. */
static void step(SDL_GPUCommandBuffer *commands, SDL_GPUTexture *from, SDL_GPUTexture *other, SDL_GPUTexture *to,
    int on, bool add, const ScreenLook *look) {
    SDL_GPUColorTargetInfo target = {.texture = to,
        .load_op = add ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_DONT_CARE,
        .store_op = SDL_GPU_STOREOP_STORE};
    SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(commands, &target, 1, NULL);
    if (!pass) {
        return;
    }
    SDL_BindGPUGraphicsPipeline(pass, pipeline_screen(on, add));
    SDL_BindGPUFragmentSamplers(
        pass, 0, (SDL_GPUTextureSamplerBinding[2]){{from, sampler_for(false)}, {other, sampler_for(false)}}, 2);
    SDL_PushGPUVertexUniformData(commands, 0, (float[4]){1, 1}, 4 * sizeof(float));
    SDL_PushGPUFragmentUniformData(commands, 0, look, sizeof *look);
    batches_cover(pass);
    SDL_EndGPURenderPass(pass);
}

/** @brief Puts the effects. */
void screen_run(SDL_GPUCommandBuffer *commands, SDL_GPUTexture *target, bool own) {
    const ScreenEffects *e = &screen_effects;
    float moves = inside.calm ? 0.f : 1.f;
    ScreenLook look = {.time = inside.time,
        .curve = e->curve,
        .lines = e->lines,
        .split = e->split,
        .bloom = e->bloom,
        .corners = e->corners,
        .grain = e->grain * moves,
        .blur = SDL_clamp(e->blur, 0, 1),
        .from = e->blur > 0         ? 0
                : e->bloom_from > 0 ? e->bloom_from
                                    : .6f};
    if (e->shake > 0 && moves > 0) { // two waves that never meet: it looks like chance, but it does not jump
        float far = e->shake * pixels_per_unit;
        look.shake[0] = far * SDL_sinf(inside.time * 71) * SDL_cosf(inside.time * 23) / (float)whole_w;
        look.shake[1] = far * SDL_sinf(inside.time * 59 + 2) * SDL_cosf(inside.time * 31) / (float)whole_h;
    }
    if (e->bloom > 0 || e->blur > 0) {
        SDL_GPUTexture *from = whole;
        int from_w = whole_w, from_h = whole_h;
        look.task = DO_SMALLER;
        for (int i = 0; i < COPIES; i++) {
            look.width = (float)from_w;
            look.height = (float)from_h;
            step(commands, from, from, copies[i], ON_LIGHT, false, &look);
            look.from = 0; // only the first time
            from = copies[i];
            from_w = copy_side(whole_w, i);
            from_h = copy_side(whole_h, i);
        }
        look.task = DO_BIGGER;
        for (int i = COPIES - 1; i > 0; i--) {
            look.width = (float)copy_side(whole_w, i);
            look.height = (float)copy_side(whole_h, i);
            step(commands, copies[i], copies[i], copies[i - 1], ON_LIGHT, e->blur <= 0, &look);
        }
    }
    look.task = DO_FINISH;
    look.width = (float)whole_w;
    look.height = (float)whole_h;
    step(commands, whole, copies[0], target, own ? ON_OWN : ON_WINDOW, false, &look);
}

/** @brief Where the shader takes each point of the window from: here for the mouse, and in shaders/screen for the picture. */
Vec2 gfx_from_window(float x, float y) {
    float across = x / (float)SDL_max(inside.target_w, 1), down = y / (float)SDL_max(inside.target_h, 1);
    if (screen_effects.curve > 0) {
        float cx = across * 2 - 1, cy = down * 2 - 1, k = screen_effects.curve;
        across = (cx + cx * cy * cy * .035f * k) * .5f + .5f;
        down = (cy + cy * cx * cx * .055f * k) * .5f + .5f;
    }
    return (Vec2){across * view_area.w + view_area.x, down * view_area.h + view_area.y};
}
