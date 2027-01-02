/**
 * @file settings.c
 * @brief The settings, kept in a file next to the program, and the language of the game.
 */
#include "base/settings.h"
#include "audio/audio.h"
#include "base/text.h"
#include "graphics/gfx.h"
#include "platform/asset.h"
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

/** The code of each language and what it is called in itself, in the order of LANG_. */
static const char *const LANGUAGES[LANG_COUNT][2] = {{"en", "English"}, {"es", "Castellano"}, {"ca", "Català"},
    {"gl", "Galego"}, {"eu", "Euskara"}, {"fr", "Français"}, {"de", "Deutsch"}, {"it", "Italiano"}, {"pt", "Português"},
    {"nl", "Nederlands"}, {"sv", "Svenska"}, {"da", "Dansk"}, {"nb", "Norsk"}, {"fi", "Suomi"}, {"pl", "Polski"},
    {"cs", "Čeština"}, {"sk", "Slovenčina"}, {"hu", "Magyar"}, {"ro", "Română"}, {"hr", "Hrvatski"}, {"tr", "Türkçe"},
    {"el", "Ελληνικά"}, {"bg", "Български"}, {"ru", "Русский"}, {"uk", "Українська"}, {"vi", "Tiếng Việt"},
    {"id", "Bahasa Indonesia"}, {"ja", "日本語"}, {"zh", "简体中文"}, {"zh-TW", "繁體中文"}, {"ko", "한국어"},
    {"ar", "العربية"}, {"he", "עברית"}, {"hi", "हिन्दी"}, {"th", "ไทย"}};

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

PlayerFileStep player_file_breaks;

/** @brief Does this step go well? In a test, one can be asked to fail. */
static bool goes_well(PlayerFileStep step, bool ok) {
    return ok && player_file_breaks != step;
}

/** @brief Writes a file, and waits until it is on the disk, and not only on its way there. */
static bool write_for_sure(const char *path, const char *text) {
    SDL_IOStream *file = SDL_IOFromFile(path, "wb");
    size_t size = strlen(text);
    bool ok = file && goes_well(PLAYER_FILE_WRITE, SDL_WriteIO(file, text, size) == size) &&
              goes_well(PLAYER_FILE_FLUSH, SDL_FlushIO(file));
    return goes_well(PLAYER_FILE_CLOSE, file && SDL_CloseIO(file)) && ok;
}

/** @brief A file takes the place of another one. On Windows somebody can have it open for a moment, such as an antivirus: it is asked for again. */
static bool take_place(const char *path, const char *new_path) {
    for (int i = 0; i < 4; i++) {
        if (i) {
            SDL_Delay(2);
        }
        if (goes_well(PLAYER_FILE_REPLACE, true) && SDL_RenamePath(path, new_path)) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Writes a file next to the program in one go: if the power goes off halfway, or anything fails, the old one is still there. It is never
 * opened to write over it, because that empties it first.
 */
bool player_file_write(const char *name, const char *text) {
    char path[1200], new_path[1210];
    SDL_snprintf(path, sizeof path, "%s%s", program_folder, name);
    SDL_snprintf(new_path, sizeof new_path, "%s.tmp", path);
    bool ok = write_for_sure(new_path, text) && take_place(new_path, path);
    if (!ok) {
        SDL_RemovePath(new_path);
    }
    return ok;
}

bool player_folder_writes(const char *folder) {
    char path[1200];
    for (int i = 0; i < 8; i++) { // only a file that was not there is made, and only that one is taken away
        SDL_snprintf(
            path, sizeof path, "%s.%08x%08x.tmp", folder, (unsigned)SDL_GetTicksNS(), (unsigned)SDL_rand_bits());
        if (SDL_GetPathInfo(path, NULL)) {
            continue;
        }
        SDL_IOStream *file = SDL_IOFromFile(path, "wbx");
        return file && SDL_CloseIO(file) && SDL_RemovePath(path);
    }
    return false;
}

bool player_file_rename(const char *name, const char *to) {
    char path[1200], new_path[1200];
    SDL_snprintf(path, sizeof path, "%s%s", program_folder, name);
    SDL_snprintf(new_path, sizeof new_path, "%s%s", program_folder, to);
    return goes_well(PLAYER_FILE_ROTATE, true) && take_place(path, new_path);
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

bool settings_change(const char *name, int value) {
    for (int i = 0; i < list_count; i++) {
        if (!strcmp(list[i].name, name)) {
            *list[i].value = SDL_clamp(value, list[i].low, list[i].high);
            if (list[i].value == &settings.fps_limit && settings.fps_limit) {
                settings.fps_limit = SDL_max(settings.fps_limit, FPS_MIN);
            }
            return true;
        }
    }
    return false;
}

void settings_apply(void) {
    audio_volume((float)settings.effects_volume / 10, (float)settings.music_volume / 10);
    audio_mono(settings.mono);
}

/** @brief One line of the file: it is only believed within what is possible. */
static void read_line(char *line) {
    char *value = strchr(line, ' ');
    if (value) {
        *value = 0;
        settings_change(line, SDL_atoi(value + 1));
    }
}

/** @brief The language of the computer, the first time. */
static void guess_lang(void) {
    int n = 0, best = -1;
    SDL_Locale **had = SDL_GetPreferredLocales(&n);
    for (int k = 0; had && k < n && best < 0; k++) {
        bool far_china = had[k]->country && (!strcmp(had[k]->country, "TW") || !strcmp(had[k]->country, "HK"));
        for (int l = 0; l < LANG_COUNT; l++) {
            bool same = !strcmp(had[k]->language, "iw") ? l == LANG_HE // as it was called before
                        : !strcmp(had[k]->language, "zh") && far_china && language_there(LANG_ZH_TW) ? l == LANG_ZH_TW
                        : !SDL_strcasecmp(had[k]->language, "no") ? l == LANG_NB
                                                                  : !SDL_strcasecmp(had[k]->language, language_code(l));
            best = same && (language_there(l) || !asset_ready()) ? l : best;
        }
    }
    settings.language = best < 0 ? LANG_EN : best;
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
    return LANGUAGES[SDL_clamp(lang, 0, LANG_COUNT - 1)][0];
}

/** @brief What a language is called in itself. */
const char *language_name(int lang) {
    return LANGUAGES[SDL_clamp(lang, 0, LANG_COUNT - 1)][1];
}

/** @brief Does the game have it? */
bool language_there(int lang) {
    static Sint8 known[LANG_COUNT]; // 1 is yes, and -1, no: its files do not come and go
    if (lang < 0 || lang >= LANG_COUNT) {
        return false;
    }
    if (!known[lang]) {
        char path[40];
        SDL_snprintf(path, sizeof path, "lang/%s.txt", language_code(lang));
        void *file = asset_load(path, NULL);
        known[lang] = file ? 1 : -1;
        SDL_free(file);
    }
    return known[lang] > 0;
}

/** @brief The next one that the game has. */
int language_next(int way) {
    for (int i = 1; i <= LANG_COUNT; i++) {
        int lang = ((settings.language + i * (way < 0 ? -1 : 1)) % LANG_COUNT + LANG_COUNT) % LANG_COUNT;
        if (language_there(lang)) {
            return lang;
        }
    }
    return settings.language;
}

/** @brief Changes the language of the game. Whatever is missing in it stays in English. */
void language_set(int lang) {
    // without its files the game only says that they are missing, and that the engine knows how to say
    settings.language = language_there(lang) || !asset_ready() ? SDL_clamp(lang, 0, LANG_COUNT - 1) : LANG_EN;
    gfx_language(language_code(settings.language));
    language_forget();
    language_load("en");
    if (settings.language != LANG_EN) {
        language_load(language_code(settings.language));
    }
}
