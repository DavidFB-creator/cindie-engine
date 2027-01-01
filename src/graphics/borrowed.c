/**
 * @file borrowed.c
 * @brief Letters that the typefaces of the game do not have, from those of the computer of whoever plays.
 *
 * They are big files, and are only looked for if a letter is missing, in a thread: meanwhile, there is a question mark in its place.
 */
#include "graphics/borrowed.h"
#include "platform/system_fonts.h"
#include <SDL3/SDL.h>

static stbtt_fontinfo opened[BORROWED_MOST]; ///< those that are ready
static size_t sizes[BORROWED_MOST]; ///< how long their files are
static SDL_AtomicInt ready; ///< how many; only the thread makes it grow, when one is whole
static SDL_AtomicInt over; ///< there are no more to be tried
static SDL_Thread *looking; ///< the one that opens them
static SDL_Semaphore *wanted; ///< one more is wanted, each time that it goes up
static SDL_AtomicInt closing; ///< the thread has to end
static bool asked; ///< one has been asked for, and has not come yet
static int seen; ///< how many there were when it was asked for
static bool waits; ///< see borrowed_wait()
static char language[12]; ///< that of the game

/** @brief Opens one. False if it is not a typeface that can be used. */
static bool open_one(const char *path) {
    int n = SDL_GetAtomicInt(&ready);
    size_t size;
    Uint8 *data = SDL_LoadFile(path, &size);
    int at = data ? stbtt_GetFontOffsetForIndex(data, 0) : -1;
    if (at < 0 || !stbtt_InitFont(&opened[n], data, at)) {
        SDL_free(data);
        return false;
    }
    sizes[n] = size;
    SDL_SetAtomicInt(&ready, n + 1); // its file stays in memory while the game is open
    return true;
}

/** @brief Opens another one each time that it is asked for. */
static int SDLCALL look(void *unused) {
    (void)unused;
    int count = 0;
    char **files = system_fonts(language, &count);
    for (int i = 0; i < count && SDL_GetAtomicInt(&ready) < BORROWED_MOST; i++) {
        SDL_WaitSemaphore(wanted);
        if (SDL_GetAtomicInt(&closing)) {
            break;
        }
        if (!open_one(files[i])) {
            SDL_SignalSemaphore(wanted); // that one was not good: the next one
        }
    }
    SDL_free(files);
    SDL_SetAtomicInt(&over, 1);
    return 0;
}

/** @brief Another one is wanted. */
static void ask(void) {
    if (!wanted) {
        wanted = SDL_CreateSemaphore(0);
        looking = SDL_CreateThread(look, "typefaces", NULL);
        if (!looking) {
            SDL_SetAtomicInt(&over, 1);
        }
    }
    asked = true;
    seen = SDL_GetAtomicInt(&ready);
    SDL_SignalSemaphore(wanted);
}

/** @brief Which one has a letter. */
int borrowed_which(Uint32 letter, bool *later) {
    *later = false;
    while (true) {
        int n = SDL_GetAtomicInt(&ready);
        for (int i = 0; i < n; i++) {
            if (stbtt_FindGlyphIndex(&opened[i], (int)letter)) {
                return i;
            }
        }
        if (SDL_GetAtomicInt(&over) && n == SDL_GetAtomicInt(&ready)) {
            return -1;
        }
        if (!asked || n > seen) {
            ask();
        }
        if (!waits) {
            *later = true;
            return -1;
        }
        SDL_Delay(1);
    }
}

/** @brief One of them. */
const stbtt_fontinfo *borrowed_at(int which) {
    return &opened[which];
}

/** @brief How long its file is. */
size_t borrowed_size(int which) {
    return sizes[which];
}

/** @brief In a test, all has to be seen the same each time. */
void borrowed_wait(bool on) {
    waits = on;
}

/** @brief The language of the game. */
void borrowed_language(const char *code) {
    if (!wanted) { // if they are already being looked for, they stay as they are until the game is opened again
        SDL_strlcpy(language, code, sizeof language);
    }
}

/** @brief The thread ends. */
void borrowed_quit(void) {
    if (wanted) {
        SDL_SetAtomicInt(&closing, 1);
        SDL_SignalSemaphore(wanted);
        SDL_WaitThread(looking, NULL);
        SDL_DestroySemaphore(wanted);
        wanted = NULL;
        looking = NULL;
    }
}
