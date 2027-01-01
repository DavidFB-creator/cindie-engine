/**
 * @file prompts.h
 * @brief The buttons, drawn: what whoever plays has to press, with the symbols of what they have in their hands.
 *
 * It changes on its own. With a PlayStation gamepad there are crosses and circles; with one of Xbox, its letters; with the keyboard, keys;
 * and on a phone, a finger. A drawing is understood without reading, and does not have to be translated.
 */
#pragma once
#include "graphics/gfx.h"

/** @brief What whoever plays has in their hands. */
typedef enum {
    WITH_KEYBOARD, ///< keyboard and mouse
    WITH_XBOX, ///< letters in colours: A below, B on the right
    WITH_PLAYSTATION, ///< cross, circle, square and triangle
    WITH_NINTENDO, ///< letters the other way round: B below, A on the right
    WITH_GAMEPAD, ///< any other: the four buttons, with the one that has to be pressed filled in
    WITH_FINGERS, ///< a touch screen
    WITH_COUNT ///< how many there are
} PromptWith;

/** @brief What has to be done. */
typedef enum {
    PROMPT_MOVE, ///< {move}: the left stick or the arrows, to any side
    PROMPT_ACROSS, ///< {across}: only left and right
    PROMPT_UP, ///< {up}
    PROMPT_DOWN, ///< {down}
    PROMPT_OK, ///< {ok}: input.ok
    PROMPT_BACK, ///< {back}: input.back
    PROMPT_LEFT, ///< {x}: the button on the left of a gamepad. The key is said by the game: {x|E}
    PROMPT_TOP, ///< {y}: the button at the top. The same: {y|Q}
    PROMPT_PAUSE, ///< {pause}: input.pause
    PROMPT_SHOULDER_LEFT, ///< {l}: the upper left button. The same: {l|1}
    PROMPT_SHOULDER_RIGHT, ///< {r}: the upper right button. The same: {r|2}
    PROMPT_CLICK, ///< {click}: the left button of the mouse
    PROMPT_AIM, ///< {aim}: the right stick, or the mouse
    PROMPT_PUSH_LEFT, ///< {l3}: to push the left stick in, as a button. The key is said by the game: {l3|Shift}
    PROMPT_PUSH_RIGHT, ///< {r3}: the same with the right one
    PROMPT_TRIGGER_LEFT, ///< {lt}: the lower left button, the one with a long way. The same: {lt|Q}
    PROMPT_TRIGGER_RIGHT, ///< {rt}: the lower right one
    PROMPT_DPAD, ///< {pad}: the cross, for menus and for choosing things
    PROMPT_COUNT ///< how many there are
} Prompt;

extern int prompts_forced; ///< one of PromptWith, for tests and for an option of the game; -1 to follow whoever plays

/**
 * For a game that draws its own, so that they go with its style: NULL for these.
 *
 * It is called for each one, with its left side at 0, its middle at 0 and a height of 1. It gives how wide it is, or 0 to leave that one to
 * the engine. When draws is false, it is only asked how wide it is, and nothing is to be drawn.
 */
extern float (*prompts_own)(Prompt what, PromptWith with, const char *key, bool draws);

PromptWith prompts_with(void); ///< what they are playing with now: the last thing that they have pressed
/**
 * @brief Draws one.
 * @param what what has to be done
 * @param key what its key says, for those that depend on the game, or NULL
 * @param x its left side
 * @param center_y its middle, downwards
 * @param size how high it is
 * @param around a colour that is seen over what is behind: its line, and what it is not said in another
 * @return how wide it is
 */
float prompt_draw(Prompt what, const char *key, float x, float center_y, float size, Color around);
/**
 * @brief Draws the key or the button that something is done with now: that of whoever plays, if they have changed it.
 * @param which its place in Game.controls; also CONTROL_UP and the others for moving, with the keyboard
 * @param x its left side
 * @param center_y its middle
 * @param size how high it is
 * @param around the colour of its border, and of what is around: that of the text beside it
 * @return how wide it is
 */
float control_draw(int which, float x, float center_y, float size, Color around);
/**
 * @brief Writes a text with buttons inside, such as "{move}  {ok}" or "{x|E} open". What is not between braces is written as it is.
 * @param font typeface
 * @param size size of the letters; the buttons are a bit bigger
 * @param x where it is, depending on align
 * @param center_y the middle of the letters
 * @param align which part of it is at x
 * @param color colour of the letters
 * @param text the text, in UTF-8
 * @return how wide it is
 */
float prompt_text(Font font, float size, float x, float center_y, Align align, Color color, const char *text);
