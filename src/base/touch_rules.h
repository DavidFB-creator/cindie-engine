/**
 * @file touch_rules.h
 * @brief What the fingers on the screen mean, without knowing anything about the screen: a stick that comes out
 *   wherever the thumb
 * goes down on the left, the button on the right, and lists that are dragged. The sizes are in design units: the
 * screen is 1280 wide.
 */
#pragma once
#include <stdbool.h>

/** From here to the right, a finger is the button. The left side is wider because the stick needs to move. */
#define TOUCH_BUTTON_X 704.f
/** How far the thumb goes for top speed. */
#define TOUCH_REACH 96.f
/** A finger that moves less than this has only touched. */
#define TOUCH_STILL 16.f
/** A longer touch is not a tap. */
#define TOUCH_TAP_S .35f

/** @brief The fingers while playing. */
typedef struct {
    bool held; ///< there is a thumb on the stick
    long long finger; ///< which one
    float x0; ///< where the stick is
    float y0; ///< the same, downwards
    float x; ///< where it points, from -1 to 1
    float y; ///< the same, downwards
    float t; ///< seconds since it went down
    bool moved; ///< it has gone further than TOUCH_STILL
    int way; ///< the last step that it has given: 0, or 1 to 4 for left, right, up and down
} TouchPad;

/** @brief What a finger has just done. */
typedef struct {
    bool press; ///< the button
    int step_x; ///< a step, as with the arrows: -1, 0 or 1
    int step_y; ///< the same, downwards
} TouchResult;

TouchResult touch_down(TouchPad *t, long long finger, float x, float y); ///< a finger goes down
/** It moves; the one on the button does nothing. */
TouchResult touch_move(TouchPad *t, long long finger, float x, float y);
TouchResult touch_up(TouchPad *t, long long finger); ///< it is lifted: a quick tap on the left is also the button
void touch_time(TouchPad *t, float dt); ///< time goes by: once per picture

/** @brief A list that is dragged with a finger. */
typedef struct {
    bool held; ///< a finger is on it
    bool pulled; ///< and it is being dragged, not only touched
    float from; ///< where the finger went down
    float last; ///< where it was the last time
    float speed; ///< how fast it goes, in units a second, for when it is let go
} TouchDrag;

/**
 * @brief Moves a list with a finger. When it is let go, it goes on for a while.
 * @param d how it is going; the first time, all zeros
 * @param down is there a finger on the list?
 * @param y where the finger is
 * @param dt seconds since the last time
 * @param let_go output: true once, when it stops being a tap and becomes a drag; then call ui_release()
 * @return how much the list has to go up now
 */
float touch_drag(TouchDrag *d, bool down, float y, float dt, bool *let_go);
