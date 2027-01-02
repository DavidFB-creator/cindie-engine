/**
 * @file settings.h
 * @brief The settings that every game has, those that each one adds, and the language.
 */
#pragma once
#include <stdbool.h>

/** @brief The languages. A game has those whose texts are in assets/lang, with the code of each one: en.txt, fr.txt, zh-TW.txt... */
enum {
    LANG_EN, ///< English
    LANG_ES, ///< Castellano
    LANG_CA, ///< Català
    LANG_GL, ///< Galego
    LANG_EU, ///< Euskara
    LANG_FR, ///< Français
    LANG_DE, ///< Deutsch
    LANG_IT, ///< Italiano
    LANG_PT, ///< Português
    LANG_NL, ///< Nederlands
    LANG_SV, ///< Svenska
    LANG_DA, ///< Dansk
    LANG_NB, ///< Norsk
    LANG_FI, ///< Suomi
    LANG_PL, ///< Polski
    LANG_CS, ///< Čeština
    LANG_SK, ///< Slovenčina
    LANG_HU, ///< Magyar
    LANG_RO, ///< Română
    LANG_HR, ///< Hrvatski
    LANG_TR, ///< Türkçe
    LANG_EL, ///< Ελληνικά
    LANG_BG, ///< Български
    LANG_RU, ///< Русский
    LANG_UK, ///< Українська
    LANG_VI, ///< Tiếng Việt
    LANG_ID, ///< Bahasa Indonesia
    LANG_JA, ///< 日本語
    LANG_ZH, ///< 简体中文
    LANG_ZH_TW, ///< 繁體中文
    LANG_KO, ///< 한국어
    LANG_AR, ///< العربية
    LANG_HE, ///< עברית
    LANG_HI, ///< हिन्दी
    LANG_TH, ///< ไทย
    LANG_COUNT ///< how many there are; the next ones go at the end, because the number is what is kept
};

/** The lowest limit of frames per second: below it, the games are not smooth. */
#define FPS_MIN 30
/** The highest one: hardly any screen shows more. */
#define FPS_MAX 500

/** @brief The settings. */
typedef struct {
    int fullscreen; ///< 0 or 1
    int vsync; ///< waits for the screen, so that the picture is never seen cut: 0 or 1
    int calm; ///< less motion, and no flashes: 0 or 1
    int show_fps; ///< shows the frames per second: 0 or 1
    int fps_limit; ///< frames per second at most, from FPS_MIN to FPS_MAX, or 0 for as many as fit
    int language; ///< language, one of LANG_
    int effects_volume; ///< from 0 to 10
    int music_volume; ///< from 0 to 10
    int rumble; ///< how much the gamepads shake, from 0 to 10
    int mono; ///< the same in both ears, for whoever only hears with one: 0 or 1
    int press_once; ///< what has to be held is only pressed once: 0 or 1
} Settings;

extern Settings settings; ///< what the player has chosen
extern bool game_testing; ///< this is a test: the player's settings are neither read nor written

/**
 * @brief Adds a setting of the game, which is kept with the others. Before engine_run().
 * @param name what it is called in the file, without spaces; it has to last
 * @param value where it is; what it has now is what it has the first time
 * @param low the least
 * @param high the most
 */
void settings_add(const char *name, int *value, int low, int high);

void settings_load(const char *base); ///< reads them; engine_run() already does it
/**
 * @brief Changes one by the name that it has in the file, such as "calm", or one of settings_add(). For tests: it is not written.
 * @param name its name; for "language", see language_set()
 * @param value what it will be, kept within its limits
 * @return false if there is none with that name
 */
bool settings_change(const char *name, int value);
void settings_apply(void); ///< what has been chosen is heard from now on: the volumes, and the same in both ears
void settings_save(void); ///< writes them: after changing any
void settings_reset(void); ///< everything as the first time, except the language
/** A file of the player, where the settings are, to be released with SDL_free(); or NULL. */
char *player_file_read(const char *name);
/** Writes one, whole or not at all: such as a saved game. False if it cannot. It waits for the disk: a millisecond or two, and some more if it is old. */
bool player_file_write(const char *name, const char *text);

/** @brief The steps of writing a file of the player, for the tests of what happens when one of them fails. */
typedef enum {
    PLAYER_FILE_FINE, ///< none fails
    PLAYER_FILE_WRITE, ///< the disk is full
    PLAYER_FILE_FLUSH, ///< it does not get to the disk
    PLAYER_FILE_CLOSE, ///< the same, which is known later
    PLAYER_FILE_REPLACE, ///< it cannot take the place of the one before, such as when somebody has it open
    PLAYER_FILE_ROTATE ///< player_file_rename() cannot
} PlayerFileStep;

extern PlayerFileStep player_file_breaks; ///< only for tests: the step that is going to fail
bool player_folder_writes(
    const char *folder); ///< can something be written in a folder, which ends in a bar? It leaves it as it was
bool player_file_rename(
    const char *name, const char *to); ///< gives it another name, and takes the place of the one that had it
bool player_file_erase(const char *name); ///< takes one away; true if it is not there any more

const char *language_code(int lang); ///< such as "en", which is the name of its file
const char *language_name(int lang); ///< what it is called in itself
bool language_there(int lang); ///< does the game have its texts?
int language_next(int way); ///< the next one that the game has, after the one in use, or the one before if way is -1
void language_set(int lang); ///< changes the language of the game
