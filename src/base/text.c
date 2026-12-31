/**
 * @file text.c
 * @brief What is said on the screen, in the language of the game. It is all in assets/lang.
 */
#include "base/text.h"
#include "platform/asset.h"
#include <SDL3/SDL.h>
#include <string.h>

/** @brief A text: what it is called and what it says. */
typedef struct {
    char key[24]; ///< such as "play"
    char says[160]; ///< such as "Jugar"
} Text;

static Text texts[2000]; ///< the ones of the language in use
static int text_count; ///< how many there are

/** @brief Loads the texts of a language over those already loaded: whatever it does not have stays as it was. */
void language_load(const char *code) {
    char path[40];
    SDL_snprintf(path, sizeof path, "lang/%s.txt", code);
    char *file = asset_load(path, NULL), *line = file, *rest;
    if (!file) {
        return;
    }
    for (line = SDL_strtok_r(file, "\r\n", &rest); line && text_count < (int)SDL_arraysize(texts);
        line = SDL_strtok_r(NULL, "\r\n", &rest)) {
        char *equals = SDL_strstr(line, " = ");
        if (*line == '#' || !equals) {
            continue;
        }
        *equals = 0;
        int i = 0;
        while (i < text_count && strcmp(texts[i].key, line)) {
            i++;
        }
        text_count = SDL_max(text_count, i + 1);
        SDL_strlcpy(texts[i].key, line, sizeof texts[i].key);
        SDL_strlcpy(texts[i].says, equals + 3, sizeof texts[i].says);
    }
    SDL_free(file);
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
