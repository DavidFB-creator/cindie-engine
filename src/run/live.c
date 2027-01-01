/**
 * @file live.c
 * @brief What is changed in the files of a game is seen at once.
 */
#include "run/live.h"
#include "audio/audio.h"
#include "base/settings.h"
#include "graphics/images.h"
#include "platform/asset.h"
#include "run/door.h"
#include "run/inside.h"

/** @brief Before anything is read. */
void live_start(const char *folder) {
    SDL_PathInfo is;
    if (SDL_GetPathInfo(folder, &is) && is.type == SDL_PATHTYPE_DIRECTORY) {
        asset_live(folder);
    } else {
        SDL_Log("There is no folder %s: nothing will change while the game is open", folder);
    }
}

/** @brief Puts in what has changed. */
void live_look(void) {
    char text[160];
    for (const char *name; asset_is_live() && (name = asset_changed()) != NULL;) {
        SDL_snprintf(text, sizeof text, "%s has changed", name);
        door_note(text);
        if (!SDL_strncmp(name, "lang/", 5)) {
            language_set(settings.language);
        } else if (!SDL_strncmp(name, "sfx/", 4) || !SDL_strncmp(name, "music/", 6)) {
            audio_reload(name);
        } else {
            image_reload(name);
        }
        game_changed(name);
    }
}
