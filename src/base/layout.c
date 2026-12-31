/**
 * @file layout.c
 * @brief Where things go on a screen of any shape.
 */
#include "base/layout.h"
#include "base/window.h"

/** What a finger needs, in the units of Android, which are the same size on all screens. */
#define FINGER_DP 48.f

/** @brief All of the screen that can be used. */
Rect layout_screen(float margin) {
    return rect_inset(safe_area, margin);
}

/** @brief Is the screen higher than wide? */
bool layout_tall(void) {
    return design_size.y > design_size.x;
}

/** @brief The least that something has to measure to be touched. */
float layout_finger(void) {
    float scale = main_window ? SDL_GetWindowDisplayScale(main_window) : 1;
    return FINGER_DP * (scale > 0 ? scale : 1) / SDL_max(pixels_per_unit, .01f);
}

/** @brief The same, smaller on its four sides. */
Rect rect_inset(Rect r, float by) {
    return (Rect){r.x + by, r.y + by, SDL_max(r.w - 2 * by, 0), SDL_max(r.h - 2 * by, 0)};
}

/** @brief Cuts a piece from the left. */
Rect rect_left(Rect *from, float size) {
    size = SDL_clamp(size, 0, from->w);
    Rect piece = {from->x, from->y, size, from->h};
    from->x += size;
    from->w -= size;
    return piece;
}

/** @brief Cuts a piece from the right. */
Rect rect_right(Rect *from, float size) {
    size = SDL_clamp(size, 0, from->w);
    from->w -= size;
    return (Rect){from->x + from->w, from->y, size, from->h};
}

/** @brief Cuts a piece from the top. */
Rect rect_top(Rect *from, float size) {
    size = SDL_clamp(size, 0, from->h);
    Rect piece = {from->x, from->y, from->w, size};
    from->y += size;
    from->h -= size;
    return piece;
}

/** @brief Cuts a piece from the bottom. */
Rect rect_bottom(Rect *from, float size) {
    size = SDL_clamp(size, 0, from->h);
    from->h -= size;
    return (Rect){from->x, from->y + from->h, from->w, size};
}

/** @brief One of the places of a grid. */
Rect rect_cell(Rect in, int columns, int rows, float gap, int which) {
    columns = SDL_max(columns, 1);
    rows = SDL_max(rows, 1);
    float w = (in.w - gap * (float)(columns - 1)) / (float)columns, h = (in.h - gap * (float)(rows - 1)) / (float)rows;
    return (Rect){in.x + (float)(which % columns) * (w + gap), in.y + (float)(which / columns) * (h + gap), w, h};
}

/** @brief Something of a size inside of a place. */
Rect rect_place(Rect in, float width, float height, float across, float down) {
    return (Rect){in.x + (in.w - width) * across, in.y + (in.h - height) * down, width, height};
}

/** @brief Its middle. */
Vec2 rect_middle(Rect r) {
    return (Vec2){r.x + r.w / 2, r.y + r.h / 2};
}
