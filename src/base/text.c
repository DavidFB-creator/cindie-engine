/**
 * @file text.c
 * @brief What is said on the screen, in the language of the game. It is all in assets/lang.
 */
#include "base/text.h"
#include "base/settings.h"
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

/** @brief Is there at least one text in a file? */
static bool has_texts(const char *file) {
    for (const char *line = file; line && *line;) {
        const char *end = line + strcspn(line, "\r\n"), *equals = SDL_strstr(line, " = ");
        if (*line != '#' && equals && equals < end) {
            return true;
        }
        line = end + strspn(end, "\r\n");
    }
    return false;
}

/** @brief A copy of a text with its size. */
static char *copy_of(const char *text, size_t size) {
    char *copy = SDL_malloc(size + 1);
    if (copy) {
        memcpy(copy, text, size);
        copy[size] = 0;
    }
    return copy;
}

/**
 * @brief Reads the file of a language. While a game is being made its files change, and one can be empty for a moment, or badly saved: then it is the
 * last one that was good.
 */
static char *read_language(const char *path, size_t *size) {
    static struct {
        char path[40]; ///< its file
        char *text; ///< the last good one
        size_t size; ///< how long it is
    } good[LANG_COUNT];

    char *file = asset_load(path, size);
    if (!asset_is_live()) {
        return file;
    }
    int i = 0;
    while (i < LANG_COUNT - 1 && good[i].text && strcmp(good[i].path, path) != 0) {
        i++;
    }
    bool known = good[i].text && !strcmp(good[i].path, path);
    if (has_texts(file)) {
        char *copy = copy_of(file, *size);
        if (copy) {
            SDL_free(good[i].text);
            good[i].text = copy;
            good[i].size = *size;
            SDL_strlcpy(good[i].path, path, sizeof good[i].path);
        }
    } else if (known) {
        SDL_Log("%s has no texts: the ones that there were stay", path);
        SDL_free(file);
        file = copy_of(good[i].text, good[i].size);
        *size = good[i].size;
    }
    return file;
}

/** @brief Loads the texts of a language over those already loaded: whatever it does not have stays as it was. */
void language_load(const char *code) {
    char path[40];
    size_t size = 0;
    SDL_snprintf(path, sizeof path, "lang/%s.txt", code);
    char *file = read_language(path, &size), *rest;
    if (!file) {
        return;
    }
    make_room();
    files[next_file] = file;
    file_long[next_file] = size;
    next_file = (next_file + 1) % FILES;
    char *first =
        SDL_strncmp(file, "\xEF\xBB\xBF", 3) ? file : file + 3; // a mark that some editors put at the beginning
    for (char *line = SDL_strtok_r(first, "\r\n", &rest); line; line = SDL_strtok_r(NULL, "\r\n", &rest)) {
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
