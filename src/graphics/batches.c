/**
 * @file batches.c
 * @brief All that is drawn in a picture, noted down as triangles until it is sent to the graphics card in one go.
 */
#include "graphics/inside.h"
#include <string.h>

/** The most passes in a picture: the screen and its layers. */
#define MAX_PASSES 129
/** How many layers can be open at once, one inside another. */
#define MAX_OPEN 9

/** @brief Triangles in a row that are drawn in the same way. */
typedef struct {
    Pen pen; ///< how
    int first; ///< its first vertex
    int count; ///< how many
    int next; ///< the next batch of the same pass, or -1
} Batch;

/** @brief Something to draw on: the screen or a layer. */
typedef struct {
    SDL_GPUTexture *texture; ///< of the layer; NULL for the screen, or if there was no room for it
    int width; ///< in pixels
    int height; ///< in pixels
    bool light; ///< it is of LIGHT_FORMAT
    int first_batch; ///< or -1
    int last_batch; ///< or -1
} Pass;

Inside inside;
static SDL_GPUBuffer *vertex_buffer; ///< the vertices, in the memory of the graphics card
static SDL_GPUTransferBuffer *vertex_upload; ///< the way there
static Vertex *vertices; ///< all that has been drawn in this picture
static int vertex_count; ///< how many there are
static int max_vertices; ///< how many fit, without the six of batches_cover()
static Batch *batches; ///< in the order in which they started
static int batch_count; ///< how many there are
static int batch_room; ///< how many fit before asking for more memory
static bool new_batch; ///< the pen has changed: the next vertex starts another one
static Pass passes[MAX_PASSES]; ///< the first one is the screen
static int pass_count; ///< how many there are
static int finished[MAX_PASSES]; ///< the layers, in the order in which they were finished
static int finished_count; ///< how many there are
static int open_passes[MAX_OPEN]; ///< the ones that are being drawn now, one inside another
static int depth; ///< which of them is the one in use

/** @brief Gets room for the vertices, here and in the graphics card. */
bool batches_init(int triangles) {
    max_vertices = 3 * triangles;
    Uint32 bytes = (Uint32)((size_t)(max_vertices + 6) * sizeof(Vertex));
    vertex_buffer = SDL_CreateGPUBuffer(
        inside.device, &(SDL_GPUBufferCreateInfo){.usage = SDL_GPU_BUFFERUSAGE_VERTEX, .size = bytes});
    vertex_upload = SDL_CreateGPUTransferBuffer(
        inside.device, &(SDL_GPUTransferBufferCreateInfo){.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = bytes});
    vertices = SDL_malloc(bytes);
    batch_room = 256;
    batches = SDL_malloc((size_t)batch_room * sizeof(Batch));
    return vertex_buffer && vertex_upload && vertices && batches;
}

/** @brief Everything starts again. */
void batches_begin(int width, int height) {
    vertex_count = batch_count = finished_count = depth = 0;
    pass_count = 1;
    open_passes[0] = 0;
    passes[0] = (Pass){NULL, width, height, false, -1, -1};
    inside.target_w = width;
    inside.target_h = height;
    inside.pen = (Pen){.texture = inside.letters, .clip = {0, 0, width, height}};
    new_batch = true;
}

/** @brief What comes next goes in another batch. */
void pen_changed(void) {
    new_batch = true;
}

/** @brief Starts a batch with the pen as it is now. False if there is no memory. */
static bool start_batch(void) {
    if (batch_count == batch_room) {
        Batch *more = SDL_realloc(batches, 2 * (size_t)batch_room * sizeof(Batch));
        if (!more) {
            return false;
        }
        batches = more;
        batch_room *= 2;
    }
    Pass *pass = &passes[open_passes[depth]];
    if (pass->last_batch >= 0 && batches[pass->last_batch].first + batches[pass->last_batch].count == vertex_count &&
        !memcmp(&batches[pass->last_batch].pen, &inside.pen, sizeof(Pen))) {
        new_batch = false; // it changed and then came back: it is still the same one
        return true;
    }
    batches[batch_count] = (Batch){.first = vertex_count, .next = -1};
    memcpy(&batches[batch_count].pen, &inside.pen, sizeof(Pen));
    if (pass->last_batch >= 0) {
        batches[pass->last_batch].next = batch_count;
    } else {
        pass->first_batch = batch_count;
    }
    pass->last_batch = batch_count++;
    new_batch = false;
    return true;
}

/** @brief Adds a vertex to the batch in use. */
void add_corner(const Vertex *corner) {
    if (vertex_count >= max_vertices || (new_batch && !start_batch())) {
        return;
    }
    vertices[vertex_count++] = *corner;
    batches[passes[open_passes[depth]].last_batch].count++;
}

/** @brief What comes next is drawn on a layer. Without a texture, it is drawn nowhere. */
void pass_begin(SDL_GPUTexture *texture, int width, int height, bool light) {
    SDL_assert(depth + 1 < MAX_OPEN);
    if (pass_count == MAX_PASSES) {
        SDL_Log("too many layers in a picture: %d at most", MAX_PASSES - 1);
        pass_count--; // the last one is lost, but the rest goes on
    }
    passes[pass_count] = (Pass){texture, width, height, light, -1, -1};
    open_passes[++depth] = pass_count++;
    inside.target_w = width;
    inside.target_h = height;
    inside.pen = (Pen){.texture = inside.letters, .clip = {0, 0, width, height}};
    new_batch = true;
}

/** @brief Goes back to what was being drawn before the last pass_begin(). Whoever calls it puts the pen back. */
void pass_end(void) {
    SDL_assert(depth > 0);
    if (finished_count < MAX_PASSES) {
        finished[finished_count++] = open_passes[depth];
    }
    Pass *before = &passes[open_passes[--depth]];
    inside.target_w = before->width;
    inside.target_h = before->height;
    new_batch = true;
}

/** @brief Sends the vertices, and after them the two triangles of batches_cover(). */
void batches_send(SDL_GPUCopyPass *copy) {
    if (vertex_count >= max_vertices) {
        SDL_Log("there is more to draw than what fits: raise GfxSetup.triangles"); // whatever came last is missing
    }
    static const float CORNER[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    for (int i = 0; i < 6; i++) {
        float x = CORNER[i][0], y = CORNER[i][1];
        vertices[vertex_count + i] = (Vertex){x, y, 1, x, y, x, y, COLOR_WHITE};
    }
    Uint32 bytes = (Uint32)((size_t)(vertex_count + 6) * sizeof(Vertex));
    void *to = SDL_MapGPUTransferBuffer(inside.device, vertex_upload, true);
    if (to) {
        memcpy(to, vertices, bytes);
        SDL_UnmapGPUTransferBuffer(inside.device, vertex_upload);
        SDL_UploadToGPUBuffer(copy, &(SDL_GPUTransferBufferLocation){vertex_upload, 0},
            &(SDL_GPUBufferRegion){vertex_buffer, 0, bytes}, true);
    }
}

/** @brief Draws the batches of a pass, one after the other. */
static void run(
    SDL_GPUCommandBuffer *commands, const Pass *what, SDL_GPUTexture *target, int on_what, SDL_FColor back) {
    SDL_GPUColorTargetInfo on = {
        .texture = target, .clear_color = back, .load_op = SDL_GPU_LOADOP_CLEAR, .store_op = SDL_GPU_STOREOP_STORE};
    SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(commands, &on, 1, NULL);
    if (!pass) {
        return;
    }
    SDL_PushGPUVertexUniformData(commands, 0, (float[4]){(float)what->width, (float)what->height}, 4 * sizeof(float));
    SDL_BindGPUVertexBuffers(pass, 0, &(SDL_GPUBufferBinding){vertex_buffer, 0}, 1);
    const Pen *before = NULL;
    for (int i = what->first_batch; i >= 0; i = batches[i].next) {
        const Pen *pen = &batches[i].pen;
        if (pen->clip.w <= 0 || pen->clip.h <= 0 || !batches[i].count) {
            continue;
        }
        bool own = pen->look.effect >= EFFECT_OWN;
        if (!before || before->join != pen->join || own != (before->look.effect >= EFFECT_OWN)) {
            SDL_BindGPUGraphicsPipeline(pass, pipeline_for(on_what, pen->join, own));
        }
        if (!before || before->texture != pen->texture || before->pixelated != pen->pixelated) {
            SDL_BindGPUFragmentSamplers(
                pass, 0, &(SDL_GPUTextureSamplerBinding){pen->texture, sampler_for(pen->pixelated)}, 1);
        }
        if (!before || memcmp(&before->look, &pen->look, sizeof(Look)) != 0) {
            SDL_PushGPUFragmentUniformData(commands, 0, &pen->look, sizeof(Look));
        }
        SDL_SetGPUScissor(pass, &pen->clip);
        SDL_DrawGPUPrimitives(pass, (Uint32)batches[i].count, 1, (Uint32)batches[i].first, 0);
        before = pen;
    }
    SDL_EndGPURenderPass(pass);
}

/** @brief Draws the layers. One that is inside another was finished before, so it is ready when it is needed. */
void batches_run_layers(SDL_GPUCommandBuffer *commands) {
    for (int i = 0; i < finished_count; i++) {
        const Pass *layer = &passes[finished[i]];
        if (layer->texture) {
            run(commands, layer, layer->texture, layer->light ? ON_LIGHT : ON_OWN, (SDL_FColor){0, 0, 0, 0});
        }
    }
}

/** @brief Draws the screen. */
void batches_run_screen(SDL_GPUCommandBuffer *commands, SDL_GPUTexture *target, bool own, Color back) {
    run(commands, &passes[0], target, own ? ON_OWN : ON_WINDOW,
        (SDL_FColor){(float)back.r / 255, (float)back.g / 255, (float)back.b / 255, 1});
}

/** @brief How many vertices there are. */
int batches_vertices(void) {
    return vertex_count;
}

/** @brief Draws two triangles that cover everything: they are after all the others. */
void batches_cover(SDL_GPURenderPass *pass) {
    SDL_BindGPUVertexBuffers(pass, 0, &(SDL_GPUBufferBinding){vertex_buffer, 0}, 1);
    SDL_DrawGPUPrimitives(pass, 6, 1, (Uint32)vertex_count, 0);
}
