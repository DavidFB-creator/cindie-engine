/**
 * @file engine.h
 * @brief All that a game has to say about itself. The engine opens the window, reads what the player does and
 *   calls it once per picture.
 */
#pragma once
#include "audio/audio.h"
#include "base/controls.h"
#include "base/save.h"
#include "graphics/gfx.h"
#include <SDL3/SDL.h>
#include <stdbool.h>

/** @brief A game. Only name, id, gfx.font and frame are needed: whatever else is missing is not used. */
typedef struct {
    const char *name; ///< what its window says
    const char *id; ///< for the system, and never repeated: dev.somebody.game
    const char *version; ///< such as "0.1.0"
    const char *icon; ///< a small image of assets for its window, or NULL
    GfxSetup gfx; ///< its typefaces, and how much it draws

    AudioSetup audio; ///< its effects, its songs and its instruments

    const Control *controls; ///< what the player can do, besides moving, such as jumping: see controls.h
    int control_count; ///< how many

    void (*start)(void); ///< once, with everything open
    void (*frame)(void); ///< every picture: what happens and what is drawn, between ui_begin() and ui_end()
    void (*stop)(void); ///< once, before closing: the place to save
    Color (*background)(void); ///< the colour behind everything; white if it is missing

    // what the player does is already in `input`; these are for whatever is not there
    bool (*on_key)(const SDL_KeyboardEvent *key); ///< a key goes down; true if the game has used it
    bool (*on_pad_button)(int dev, int button); ///< a button of a gamepad goes down; true if the game has used it
    /** Arrows, stick or d-pad; dev is 0 for the keyboard; true if the game has used it. */
    bool (*on_step)(int dev, int x, int y);
    void (*on_pad_removed)(int dev); ///< a gamepad has been unplugged
    /** One of its files has changed while it is open: see live.h. For what the engine does not change on its own, such as a map. */
    void (*on_change)(const char *name);
} Game;

extern bool game_quit; ///< the game wants to close

/**
 * @brief Runs a game until it closes. main() only has to call it.
 *
 * For tests: --shot FILE.png [--at SECOND] draws without opening a window, always the same; --size 1920x1080;
 * --keys "1:ok,2:right"
 * plays on its own; --sound FILE.wav saves what is heard until --at; --door hidden|shown lets a program give the orders: see door.h; --bench 5 measures the pictures per second, and --shown yes does it with a window; --another yes opens it though it is already open, to play online with oneself; --live FOLDER reads its files from there, and changes them while it is open; --bench SECONDS measures the frames per second without opening a window, and writes bench.txt: with --shown yes, it opens it.
 * @param g the game
 * @param argc from main()
 * @param argv from main()
 * @return what main() has to return
 */
int engine_run(const Game *g, int argc, char **argv);
