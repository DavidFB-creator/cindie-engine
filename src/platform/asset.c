/**
 * @file asset.c
 * @brief Reads the files of the game, which all come in one: see pack.h. Those that have to be left open, such as
 *   what is under a licence
 * that asks for it, go apart, in assets/open.
 */
#include "platform/asset.h"
#include "platform/pack.h"
#include <SDL3/SDL.h>
#include <string.h>

static SDL_InitState pack_opened; ///< several threads may ask for the first one at once
static uint8_t *pack; ///< everything, still closed, or NULL if it is missing or somebody has changed it
static size_t pack_size; ///< how many bytes

/** @brief A file from the folder of the game. */
static void *read_open_file(const char *name, size_t *len) {
    char path[1200];
    const char *base = SDL_GetBasePath();
    SDL_snprintf(path, sizeof path, "%sassets/%s", base ? base : "", name);
    return SDL_LoadFile(path, len);
}

/** @brief Are the files of the game there, and as they came? */
bool asset_ready(void) {
    if (SDL_ShouldInit(&pack_opened)) {
        pack = read_open_file("data.pak", &pack_size);
        if (!pack_good(pack, pack_size)) {
            SDL_free(pack);
            pack = NULL;
        }
        SDL_SetInitialized(&pack_opened, true);
    }
    return pack != NULL;
}

/** @brief Reads one of the files of the game. */
void *asset_load(const char *name, size_t *len) {
    if (!strncmp(name, "open/", 5)) {
        return read_open_file(name, len);
    }
    size_t n = 0;
    const uint8_t *in = asset_ready() ? pack_find(pack, pack_size, name, &n) : NULL;
    uint8_t *out = in ? SDL_malloc(n + 1) : NULL;
    if (!out) {
        return NULL;
    }
    memcpy(out, in, n);
    pack_mix(pack_name(name), out, n);
    out[n] = 0;
    if (len) {
        *len = n;
    }
    return out;
}
