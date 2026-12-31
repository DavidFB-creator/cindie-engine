/**
 * @file layout.h
 * @brief Where things go on a screen of any shape: a phone, a monitor or a television.
 *
 * It starts with the whole screen, and pieces are cut from it: "the 80 from the top for the points, the 300 from the right for the bag, and
 * the rest for the game". With another shape, everything still has its place.
 */
#pragma once
#include "graphics/gfx.h"

Rect layout_screen(
    float margin); ///< all of the screen that can be used, with a margin inside; around it there may be more to see
bool layout_tall(
    void); ///< is the space higher than wide? Then what goes side by side has to go one over the other. Only with GfxSetup.tall: without it, the space is always wide, whatever the window is
/** The least that something has to measure so that a finger does not miss, on this screen: 48 dp, which are some 9 mm. */
float layout_finger(void);

Rect rect_inset(Rect r, float by); ///< the same, smaller on its four sides; bigger, with a negative one
Rect rect_left(Rect *from, float size); ///< cuts a piece from the left: it gives it, and what is left stays in from
Rect rect_right(Rect *from, float size); ///< the same, from the right
Rect rect_top(Rect *from, float size); ///< the same, from the top
Rect rect_bottom(Rect *from, float size); ///< the same, from the bottom
/** One of the places of a grid, by rows; gap is what there is between them. */
Rect rect_cell(Rect in, int columns, int rows, float gap, int which);
/** Something of a size inside of a place: 0, 0 is its top left corner, .5, .5 its middle, and 1, 1 its bottom right corner. */
Rect rect_place(Rect in, float width, float height, float across, float down);
Vec2 rect_middle(Rect r); ///< its middle
