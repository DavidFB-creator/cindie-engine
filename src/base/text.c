/**
 * @file text.c
 * @brief What is said on the screen, in the language of the game. It is all in assets/lang.
 */
#include "base/text.h"
#include "platform/asset.h"
#include <SDL3/SDL.h>
#include <string.h>

/** @brief A text: what it is called and what it says. Both are inside one of the files. */
typedef struct {
    const char *key; ///< such as "play"
    const char *says; ///< such as "Jugar"
} Text;

/** How many files are kept: that of the language, English for what it does not have, and those of the language before. */
#define FILES 4

static Text texts[2000]; ///< the ones of the language in use
static int text_count; ///< how many there are
static char *files[FILES]; ///< what has been read; when another one comes in, the oldest one goes
static size_t file_long[FILES]; ///< how long each one is
static int next_file; ///< where the next one goes

/** @brief Releases the oldest file, and forgets the texts that are only there. */
static void make_room(void) {
    const char *old = files[next_file];
    int kept = 0;
    for (int i = 0; old && i < text_count; i++) {
        if (texts[i].says < old || texts[i].says > old + file_long[next_file]) {
            texts[kept++] = texts[i];
        }
    }
    text_count = old ? kept : text_count;
    SDL_free(files[next_file]);
    files[next_file] = NULL;
}

/** @brief Turns each \\n that is written into the end of a line. */
static void end_lines(char *text) {
    char *to = text;
    for (const char *from = text; *from; from++) {
        bool ends = from[0] == '\\' && from[1] == 'n';
        *to++ = ends ? '\n' : *from;
        from += ends;
    }
    *to = 0;
}

/** @brief None of them is known any more. Their files stay for a while, because somebody could be using one in this picture. */
void language_forget(void) {
    text_count = 0;
}

/** @brief Loads the texts of a language over those already loaded: whatever it does not have stays as it was. */
void language_load(const char *code) {
    char path[40];
    size_t size = 0;
    SDL_snprintf(path, sizeof path, "lang/%s.txt", code);
    char *file = asset_load(path, &size), *rest;
    if (!file) {
        return;
    }
    make_room();
    files[next_file] = file;
    file_long[next_file] = size;
    next_file = (next_file + 1) % FILES;
    for (char *line = SDL_strtok_r(file, "\r\n", &rest); line; line = SDL_strtok_r(NULL, "\r\n", &rest)) {
        char *equals = SDL_strstr(line, " = ");
        if (*line == '#' || !equals) {
            continue;
        }
        *equals = 0;
        end_lines(equals + 3);
        int i = 0;
        while (i < text_count && strcmp(texts[i].key, line)) {
            i++;
        }
        if (i < (int)SDL_arraysize(texts)) {
            text_count = SDL_max(text_count, i + 1);
            texts[i] = (Text){line, equals + 3};
        }
    }
}

/** @brief Finds a text. */
const char *text_get(const char *key) {
    for (int i = 0; i < text_count; i++) {
        if (!strcmp(texts[i].key, key)) {
            return texts[i].says;
        }
    }
    return key;
}
