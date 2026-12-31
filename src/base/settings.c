/**
 * @file settings.c
 * @brief The settings, kept in a file next to the program, and the language of the game.
 */
#include "base/settings.h"
#include "base/text.h"
#include <SDL3/SDL.h>
#include <string.h>

/** The most settings that there can be, counting those of the game. */
#define MAX_SETTINGS 128

/** @brief A setting: what it is called in the file, where it is, and what it can be. */
typedef struct {
    const char *name; ///< in the file
    int *value; ///< where it is
    int low; ///< the least
    int high; ///< the most
    int usual; ///< what it is the first time
} Entry;

Settings settings = {.vsync = 1, .effects_volume = 8, .music_volume = 5, .rumble = 10};
bool game_testing;
static char program_folder[1024]; ///< folder of the program

/** All the settings: first the ones of every game, and then those of settings_add(). */
static Entry list[MAX_SETTINGS] = {{"full", &settings.fullscreen, 0, 1, 0}, {"vsync", &settings.vsync, 0, 1, 1},
    {"calm", &settings.calm, 0, 1, 0}, {"fps", &settings.show_fps, 0, 1, 0},
    {"fps_limit", &settings.fps_limit, 0, FPS_MAX, 0}, {"fx", &settings.effects_volume, 0, 10, 8},
    {"music", &settings.music_volume, 0, 10, 5}, {"language", &settings.language, 0, LANG_COUNT - 1, LANG_EN},
    {"rumble", &settings.rumble, 0, 10, 10}, {"press_once", &settings.press_once, 0, 1, 0},
    {"mono", &settings.mono, 0, 1, 0}};
static int list_count = 11; ///< how many there are

void settings_add(const char *name, int *value, int low, int high) {
    if (list_count < MAX_SETTINGS) {
        list[list_count++] = (Entry){name, value, low, high, *value};
    } else {
        SDL_Log("too many settings: %s is not kept", name);
    }
}

/** @brief Writes a file next to the program in one go: if the power goes off halfway, the old one is still there. */
bool player_file_write(const char *name, const char *text) {
    char path[1200], new_path[1210];
    SDL_snprintf(path, sizeof path, "%s%s", program_folder, name);
    SDL_snprintf(new_path, sizeof new_path, "%s.tmp", path);
    if (!SDL_SaveFile(new_path, text, strlen(text))) {
        return false;
    }
    if (SDL_RenamePath(new_path, path)) {
        return true;
    }
    bool ok = SDL_SaveFile(path, text, strlen(text)); // somebody else has it open
    SDL_RemovePath(new_path);
    return ok;
}

char *player_file_read(const char *name) {
    char path[1200];
    SDL_snprintf(path, sizeof path, "%s%s", program_folder, name);
    return SDL_LoadFile(path, NULL);
}

/** @brief A file of the player goes. */
bool player_file_erase(const char *name) {
    char path[1200];
    SDL_snprintf(path, sizeof path, "%s%s", program_folder, name);
    return SDL_RemovePath(path); // it is also true if it was not there
}

/** @brief Saves the settings to settings.txt, next to the executable. */
void settings_save(void) {
    if (game_testing) {
        return;
    }
    char text[MAX_SETTINGS * 64] = "";
    size_t length = 0;
    for (int i = 0; i < list_count && length < sizeof text; i++) {
        length += (size_t)SDL_snprintf(text + length, sizeof text - length, "%s %d\n", list[i].name, *list[i].value);
    }
    player_file_write("settings.txt", text);
}

/**
 * @brief Everything as the first time, except the language, which would leave somebody without understanding a
 * word.
 */
void settings_reset(void) {
    for (int i = 0; i < list_count; i++) {
        if (list[i].value != &settings.language) {
            *list[i].value = list[i].usual;
        }
    }
    settings_save();
}

/** @brief One line of the file: it is only believed within what is possible. */
static void read_line(const char *line) {
    for (int i = 0; i < list_count; i++) {
        size_t length = strlen(list[i].name);
        if (strncmp(line, list[i].name, length) || line[length] != ' ') {
            continue;
        }
        *list[i].value = SDL_clamp(SDL_atoi(line + length), list[i].low, list[i].high);
        if (list[i].value == &settings.fps_limit && settings.fps_limit) {
            settings.fps_limit = SDL_max(settings.fps_limit, FPS_MIN);
        }
    }
}

/** @brief The language of the computer, the first time. */
static void guess_lang(void) {
    int n = 0;
    SDL_Locale **had = SDL_GetPreferredLocales(&n);
    for (int k = 0; had && k < n; k++) {
        for (int l = 0; l < LANG_COUNT; l++) {
            if (!SDL_strncasecmp(had[k]->language, language_code(l), 2)) {
                settings.language = l;
                SDL_free(had);
                return;
            }
        }
    }
    SDL_free(had);
}

/** @brief Reads the settings, and the texts of the language that they say. */
void settings_load(const char *base) {
    SDL_strlcpy(program_folder, base ? base : "", sizeof program_folder);
    char *file = game_testing ? NULL : player_file_read("settings.txt"), *rest;
    if (file) {
        for (char *line = SDL_strtok_r(file, "\r\n", &rest); line; line = SDL_strtok_r(NULL, "\r\n", &rest)) {
            read_line(line);
        }
        SDL_free(file);
    } else if (!game_testing) {
        guess_lang();
    }
    language_set(settings.language);
}

/** @brief The code of a language, which is also the name of its files. */
const char *language_code(int lang) {
    return lang == LANG_ES ? "es" : lang == LANG_CA ? "ca" : "en";
}

/** @brief What a language is called in itself. */
const char *language_name(int lang) {
    return lang == LANG_ES ? "Castellano" : lang == LANG_CA ? "Català" : "English";
}

/** @brief Changes the language of the game. Whatever is missing in it stays in English. */
void language_set(int lang) {
    settings.language = SDL_clamp(lang, 0, LANG_COUNT - 1);
    language_load("en");
    if (settings.language != LANG_EN) {
        language_load(language_code(settings.language));
    }
}
