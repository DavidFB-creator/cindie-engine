/**
 * @file settings.h
 * @brief The settings that every game has, those that each one adds, and the language.
 */
#pragma once
#include <stdbool.h>

/** @brief The languages. */
enum { LANG_EN, LANG_ES, LANG_CA, LANG_COUNT };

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
void settings_save(void); ///< writes them: after changing any
void settings_reset(void); ///< everything as the first time, except the language
/** A file of the player, where the settings are, to be released with SDL_free(); or NULL. */
char *player_file_read(const char *name);
/** Writes one, whole or not at all: such as a saved game. False if it cannot. */
bool player_file_write(const char *name, const char *text);
bool player_file_erase(const char *name); ///< takes one away; true if it is not there any more

const char *language_code(int lang); ///< "en", "es" or "ca"
const char *language_name(int lang); ///< what it is called in itself
void language_set(int lang); ///< changes the language of the game
