/**
 * @file widgets.h
 * @brief The pieces of a menu: panels, buttons, switches, sliders, choices, bars and tips, all of them dressed with the style of the game.
 *
 * Each game says once how its interface looks, in ui_style, and all of its screens look as if they were from the same hand. They work with
 * the mouse, the keyboard, a gamepad and a finger, and what is selected is always seen.
 */
#pragma once
#include "draw/ui.h"

/** @brief How the interface of a game looks. */
typedef struct {
    Color panel; ///< what is behind the pieces
    Color line; ///< around the panels and the pieces; with a at 0, there is none
    Color button; ///< a button, and the track of the sliders
    Color accent; ///< the button that matters the most on a screen, and what is on or full
    Color on_accent; ///< letters over accent
    Color letters; ///< letters over the panels and over the buttons
    Color quiet; ///< what matters less
    Color focus; ///< around what is selected: it has to be seen over all of the others
    float radius; ///< how round the corners are
    float thick; ///< how thick the lines are
    float pixel; ///< if it is not 0, the corners go in steps of this size, as in pixel art, and radius is not used
    float size; ///< size of the letters: 18 is the least that is read well far from the screen
} UiStyle;

extern UiStyle ui_style; ///< the game changes it in start()

/** The colours of a style from only four: what is behind, the letters, what matters and what is selected. The rest are mixed. */
UiStyle ui_style_from(Color panel, Color letters, Color accent, Color focus);
/** How well two colours are told apart, from 1 to 21. For letters, 4.5 at least. */
float color_contrast(Color a, Color b);

void ui_panel(Rect area); ///< a panel, to put things on it
/** A button with the style; the main one is the one that nearly everybody will press. True if it has just been pressed. */
bool ui_press(int id, Rect area, const char *text, bool main);

// ---------- rows: what it is on the left, and how it is on the right. All of the row can be touched

bool ui_switch(int id, Rect area, const char *label,
    int *on); ///< something that is on or off, 1 or 0; true if it has just changed
/** A number between two; it is dragged, or changed with the arrows. True if it has just changed. */
bool ui_slider(int id, Rect area, const char *label, int *value, int least, int most);
/** One of several things, of which only the one of now is seen. -1 or 1 if the one before or the next has just been asked for. */
int ui_choice(int id, Rect area, const char *label, const char *now);
/**
 * @brief A place to write in, such as a name or a code. It is written in while it is selected; Ctrl+V pastes.
 * @param id its number
 * @param area where it is
 * @param label what has to be written
 * @param text what is written, which the game keeps
 * @param room how many bytes fit in it, with its end
 * @param code true for only letters without accents and digits, all of them capital; false for anything
 * @return true if they have finished, with Enter
 */
bool ui_field(int id, Rect area, const char *label, char *text, int room, bool code);

// ---------- what is not pressed

/**
 * @brief A bar, such as the life. When it goes down, what has been lost stays for a moment in another colour, so that the blow is seen.
 * @param area where it is
 * @param part how full it is, from 0 to 1
 * @param late what is kept from one picture to the next: the game only has to give it a number that lasts
 * @param color its colour
 */
void ui_bar(Rect area, float part, float *late, Color color);
void ui_tip(Rect near, const char *text); ///< a note beside something, that never goes out of the screen
/**
 * @brief A whole screen of options, the ones that all games need: volumes, full screen, less motion and language. They are saved.
 *
 * If the game has things to do in Game.controls, there is also a button to the screen where they are changed.
 *
 * Show it while the player wants, over anything; before, ui_block(true) for the buttons that are under it, and after them ui_block(false).
 * @param first_id its first number; it uses 10 from there on
 * @param area where; 560 x 520 is enough
 * @return true when the player closes it
 */
bool ui_options(int first_id, Rect area);

/** What ui_saves() says when no saved game has been chosen. */
enum { SAVES_NONE = -1, SAVES_CLOSED = -2 };

/**
 * @brief The screen where the player chooses a saved game: what each one says, when it was, and a button to erase it, which asks first.
 * @param first_id its first number; it uses 40 from there on
 * @param area where; 640 x 90 for each one, and 160 more, is enough
 * @param from the first place that is shown, such as 1 if 0 is for what the game saves on its own
 * @param count how many places are shown
 * @param with_empty those that are empty can also be chosen: to start a new game, or to save
 * @return the place that has been chosen; SAVES_NONE if nothing yet, or SAVES_CLOSED if the player goes back
 */
int ui_saves(int first_id, Rect area, int from, int count, bool with_empty);
/**
 * @brief The screen where the player chooses the key and the button of each thing, how much the gamepad shakes, and whether what is held is
 *   only pressed once. ui_options() already has it inside.
 * @param first_id its first number; it uses 80 from there on
 * @param area where; 640 x 560 is enough. If there are more things than fit, they go in pages
 * @return true when the player closes it
 */
bool ui_controls(int first_id, Rect area);
