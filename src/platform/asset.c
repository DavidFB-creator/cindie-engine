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

/** The most files that are watched. */
#define WATCHED 1024

/** @brief A file that has been read, and how it was then. */
typedef struct {
    char name[120]; ///< inside assets
    SDL_PathInfo read; ///< how it was when it was read
    SDL_PathInfo last; ///< how it was the last time that it was looked at: whoever saves it can take a while
} Watched;

static char live[1000]; ///< where the files are read from while the game is being made, or ""
static Watched watched[WATCHED]; ///< those that have been read from there
static int watched_count; ///< how many there are
static int looking_at; ///< which one is looked at now
static SDL_Mutex *watching; ///< the music is read in another thread

/** @brief Is it as it was? */
static bool same(const SDL_PathInfo *a, const SDL_PathInfo *b) {
    return a->modify_time == b->modify_time && a->size == b->size;
}

/** @brief From here on, files are read from there. */
void asset_live(const char *folder) {
    SDL_strlcpy(live, folder ? folder : "", sizeof live);
    watched_count = looking_at = 0;
    if (*live && !watching) {
        watching = SDL_CreateMutex();
    }
}

/** @brief Can the files change? */
bool asset_is_live(void) {
    return *live != 0;
}

/** @brief Reads one from the folder where the game is being made, and remembers how it was. NULL if it is not there. */
static void *read_live(const char *name, size_t *len) {
    char path[1200];
    SDL_PathInfo now;
    if (strstr(name, "..")) {
        return NULL;
    }
    SDL_snprintf(path, sizeof path, "%s/%s", live, name);
    void *data = SDL_GetPathInfo(path, &now) ? SDL_LoadFile(path, len) : NULL;
    if (data) {
        SDL_LockMutex(watching);
        int i = 0;
        while (i < watched_count && strcmp(watched[i].name, name)) {
            i++;
        }
        if (i < WATCHED) {
            SDL_strlcpy(watched[i].name, name, sizeof watched[i].name);
            watched[i].read = watched[i].last = now;
            watched_count = SDL_max(watched_count, i + 1);
        }
        SDL_UnlockMutex(watching);
    }
    return data;
}

/** @brief One that is not the same any more. It is only said when it has been still from one time to the next: before, it may be half written. */
const char *asset_changed(void) {
    static char name[120];
    char path[1200];
    bool found = false;
    SDL_LockMutex(watching);
    while (!found && looking_at < watched_count) {
        Watched *w = &watched[looking_at++];
        SDL_PathInfo now;
        SDL_snprintf(path, sizeof path, "%s/%s", live, w->name);
        if (!SDL_GetPathInfo(path, &now) || now.type != SDL_PATHTYPE_FILE) {
            continue; // it is being written, or it has gone: what there was goes on
        }
        found = !same(&now, &w->read) && same(&now, &w->last);
        w->last = now;
        if (found) {
            w->read = now;
            SDL_strlcpy(name, w->name, sizeof name);
        }
    }
    looking_at = found ? looking_at : 0;
    SDL_UnlockMutex(watching);
    return found ? name : NULL;
}

/** @brief A file from the folder of the game. */
static void *read_open_file(const char *name, size_t *len) {
    char path[1200];
#ifdef SDL_PLATFORM_ANDROID
    const char *base = ""; // they are inside the package, which is not a folder
#else
    const char *base = SDL_GetBasePath();
#endif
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
    void *fresh = *live ? read_live(name, len) : NULL;
    if (fresh) {
        return fresh;
    }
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
