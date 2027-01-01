/**
 * @file controls.h
 * @brief What the player can do, and with which key or button: each one can change them.
 *
 * A game says in Game.controls what there is to do, such as jumping, and asks for it with control_pressed(). It does not care about which
 * key it was. The screen to change them is ui_controls(), which is also inside ui_options(), and {jump} in a text draws the button of now.
 * Moving is always there: input_move().
 */
#pragma once
#include <SDL3/SDL.h>
#include <stdbool.h>

/** The most things that a game can have to do. */
#define CONTROLS_MOST 24

/** @brief What is not a key nor a button for SDL, but can also be used. */
enum {
    CONTROL_MOUSE_LEFT = 1001, ///< as a key: the left button of the mouse
    CONTROL_MOUSE_MIDDLE, ///< the one in the middle
    CONTROL_MOUSE_RIGHT, ///< and the right one
    CONTROL_TRIGGER_LEFT = 101, ///< as a button: the left trigger of a gamepad
    CONTROL_TRIGGER_RIGHT, ///< and the right one
};

/** @brief The four that all games have, for the lists; a game asks for them all together, with input_move(). */
enum { CONTROL_UP = -4, CONTROL_DOWN, CONTROL_LEFT, CONTROL_RIGHT };

/** @brief Something that can be done. */
typedef struct {
    const char *name; ///< such as "jump": its text in assets/lang, how it is kept, and what is written in {jump}
    int key; ///< the usual key, as a SDL_SCANCODE_, or one of CONTROL_MOUSE_
    int button; ///< the usual button, as a SDL_GAMEPAD_BUTTON_, or one of CONTROL_TRIGGER_
    bool holds; ///< it is held for a while, such as running: who cannot do that can choose to press it only once
} Control;

/**
 * @brief Has it just been pressed? Ask before looking at input.back: if the player has put it in the button for going back, that press is
 *   only for this.
 * @param which its place in Game.controls
 */
bool control_pressed(int which);
bool control_down(int which); ///< it is held or, if it holds and the player has chosen so, it is on

// ---------- for the screen where they are changed

int controls_count(void); ///< how many the game has
const char *control_name(int which); ///< its name; also of the four for moving
int control_find(const char *name, size_t length); ///< which one is called like this, or CONTROLS_MOST if there is none
int control_key(int which); ///< its key now
int control_button(int which); ///< its button now; -1 for those for moving
/** What its key says on this keyboard, whatever its language is. It is good until the next call. */
const char *control_says(int which);
/** The same in words, for whoever cannot see it: the key, or the button of the gamepad. */
const char *control_reads(int which, bool of_gamepad);
/** The next key, or the next button, that is pressed will be of this one. If another one had it, they change places. Esc, or the button for the pause, leaves it as it was. */
void control_change(int which, bool of_gamepad);
bool control_waits(int *which, bool *of_gamepad); ///< is somebody choosing one now, and which?
void controls_reset(void); ///< all of them as the first time

// ---------- only for src/run

void controls_setup(const Control *controls, int count); ///< what the game has, before its settings are read
bool controls_event(const SDL_Event *event,
    bool typing); ///< something has happened; true if it was to choose a key, and nobody else has to see it
void controls_back(bool *back); ///< where input.back is: whoever asks for a control that is also that button takes it
void controls_clear(void); ///< before each picture: nothing has just been pressed
void controls_let_go(void); ///< nothing is held any more
void controls_ok(bool
        down); ///< the button that is drawn for the fingers, and the ok of a test: it is the one of accepting or, if there is none, the first
bool control_act(const char *name, bool down); ///< does one of them, in a test; false if there is none
