/**
 * @file ui.h
 * @brief Immediate-mode interface: mouse, keyboard and gamepad alike. Each button has its own spring.
 */
#pragma once
#include "audio/audio.h"
#include "draw/motion.h"
#include "graphics/gfx.h"
#include <stdbool.h>

/** @brief A button that is on the screen. */
typedef struct {
    int id; ///< its number
    char says[96]; ///< its text, or nothing if it is a drawing
    bool cut; ///< there was more text than what fits in says
    Rect area; ///< where it is
} UiButton;

/** @brief What the player did in this frame. */
typedef struct {
    Vec2 mouse; ///< where the mouse is, in design units
    bool mouse_moved; ///< it has moved now
    bool mouse_down; ///< its left button is held down
    bool mouse_up; ///< its left button has just been released
    bool click; ///< its left button has just gone down
    bool right_click; ///< the right one has just gone down
    bool ok; ///< accept: Enter, Space or the lower button of a gamepad
    bool ok_down; ///< and it is still held: for jumps that are shorter if it is let go
    bool back; ///< back: Esc or the button on the right
    bool pause; ///< Start
    float wheel; ///< how much the wheel has turned, up or down
    int step_x; ///< a step with the arrows, the stick or the d-pad: -1, 0 or 1
    int step_y; ///< the same, downwards
    float dt; ///< seconds since the picture before: whatever moves is multiplied by it
    float
        time; ///< seconds since the game was opened, for what goes round and round, such as SDL_sinf(input.time): after ten hours it starts again from 0. To wait, add up dt, or use now_ms
    double now_ms; ///< the exact moment of what is being handled, in milliseconds; unlike time, it never slows down
    bool using_finger; ///< the last thing used was a finger on the screen
    bool using_keys; ///< the last thing used was the keyboard or a gamepad, not the mouse
    bool typing; ///< a ui_field() is being written in: the letters are for it, and not for the game
    char typed[64]; ///< what has been written in this picture, or pasted
    int erased; ///< how many letters have been taken back
    int pad; ///< the last gamepad used, or 0 if they have gone back to the keyboard, the mouse or the screen
} Input;

extern Input input; ///< what the player does now; src/run/input.c fills it in
extern Sound ui_hover_sound; ///< what sounds when another button is selected, or -1

// ---------- buttons. The id of each one is a number of the game, over 0 and never repeated on the same screen

/**
 * @brief A button with a background, which grows when it is selected.
 * @param id its number
 * @param area where it is
 * @param radius how round its corners are
 * @param back its colour
 * @param letters colour of its letters
 * @param size size of its letters
 * @param text what it says
 * @param shown how far it has come in, from 0 to 1: see appear(); with 0 it is not seen, and it cannot be pressed
 * @return true if it has just been pressed
 */
bool ui_button(int id, Rect area, float radius, Color back, Color letters, float size, const char *text, float shown);
/**
 * @brief The same in pixel art: with a dark line, light above, shadow below, and it sinks when it is pressed.
 * @param id its number
 * @param area where it is
 * @param step how big its pixels are, in design units, such as 4
 * @param back its colour
 * @param letters colour of its letters
 * @param size size of its letters
 * @param text what it says
 * @param shown how far it has come in, from 0 to 1: see appear()
 * @return true if it has just been pressed
 */
bool ui_pixel_button(
    int id, Rect area, float step, Color back, Color letters, float size, const char *text, float shown);
/** Only letters, from x; the rest, as in ui_button(). */
bool ui_text_button(int id, float x, float center_y, float size, const char *text, float shown);

/**
 * @brief Anything as a button: it draws nothing, and only says how it is.
 * @param id its number
 * @param area where it is
 * @param hot how selected it is, from 0 to 1, output; it goes a little too far, so that it bounces. NULL if it is
 *   not wanted
 * @param press how far it is pushed in, the same
 * @return true if it has just been pressed
 */
bool ui_area(int id, Rect area, float *hot, float *press);
/** What a button of ui_area() says, for agents and for whoever cannot see it: right after it. The others already do it. */
void ui_name(int id, const char *text);
void ui_select(int id); ///< selects a button, such as the first one when a screen is opened
int ui_focus(void); ///< the button that is selected
Vec2 ui_gaze(void); ///< where the attention is: the mouse, or whatever is selected
void ui_block(bool on); ///< the buttons that come next are drawn, but do nothing: there is something on top
bool ui_blocked(void); ///< are they blocked now?
void ui_mouse_only(bool on); ///< the arrows do not stop at the buttons that come next
/** Where a button is that is over everything: nothing under it reacts there. Empty for none. */
void ui_cover(Rect area);
bool ui_covered(void); ///< is the mouse on what ui_cover() said?
bool ui_at(float x, float y); ///< is there anything to press at this place?
void ui_release(void); ///< whatever is held down will not be pressed: the player was dragging

// ---------- only for src/run

void ui_begin(void); ///< before the buttons of a picture
/** How many times ui_begin() has been called: what was not there in the one before has just come out, and does not remember what it was doing. */
Uint64 ui_pictures(void);
int ui_buttons(UiButton *out, int most); ///< the buttons of the last picture; how many
void ui_end(void); ///< after them: here the arrows move the selection
