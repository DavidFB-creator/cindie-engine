/**
 * @file ui.c
 * @brief Immediate-mode interface: every frame says which buttons there are, and here it is decided which
 * one is selected, with mouse, keyboard or gamepad. Also the springs and the texts.
 */
#include "draw/ui.h"
#include "audio/audio.h"
#include "graphics/gfx.h"
#include <SDL3/SDL.h>
#include <string.h>

Input input;
Sound ui_hover_sound = -1; // until the game says it, none

/** @brief What is remembered about a button from one frame to the next. */
typedef struct {
    int id; ///< of which button, or 0 if this place is free
    Spring hot; ///< how selected it is
    Spring press; ///< how far it is pressed in
    Uint64 seen; ///< last frame in which it was seen
} Animation;

static UiButton items[512]; ///< the buttons of this picture
static int item_count; ///< how many of them there are
static int focused_id = -1; ///< the one that is selected
static int held_id = -1; ///< the one that is held down with the mouse, or -1
static Animation animations[256]; ///< a table: each button is found by its id
static bool buttons_blocked; ///< see ui_block()
static bool mouse_only_buttons; ///< see ui_mouse_only()
static Rect cover_area; ///< where the button that is over everything is
static Uint64 frame_number; ///< pictures since the start: to know which buttons are no longer there

/** @brief Moves a spring towards its place. */
void spring_move(Spring *spring, float goal, float strength, float damping, float dt) {
    int steps = (int)SDL_ceilf(dt / .004f);
    steps = SDL_clamp(steps, 1, 12);
    dt /= steps;
    while (steps--) {
        spring->speed += (-strength * (spring->value - goal) - damping * spring->speed) * dt;
        spring->value += spring->speed * dt;
    }
}

/** @brief A curve that slows down at the end. */
float ease_out(float t) {
    t = SDL_clamp(t, 0.f, 1.f);
    t = 1 - t;
    return 1 - t * t * t;
}

/** @brief A curve that goes slightly too far and comes back. */
float ease_back(float t) {
    t = SDL_clamp(t, 0.f, 1.f);
    float c = 1.9f, u = t - 1;
    return 1 + (c + 1) * u * u * u + c * u * u;
}

/** @brief How far something that comes in late has appeared. */
float appear(float time, float delay, float length) {
    return time <= delay ? 0 : ease_back((time - delay) / length);
}

/**
 * @brief The same for something wide: when it bounces it does not go more than a few pixels further, so that it
 *   does not step on what is
 * next to it.
 */
float appear_wide(float shown, float width) {
    return SDL_min(shown, 1 + 12 / width);
}

/**
 * @brief The springs of a button, created the first time.
 * @param id identifier
 * @return its springs
 */
static Animation *animation_of(int id) {
    int slot = (id * 31) & 255;
    for (int i = 0; i < 256; i++, slot = (slot + 1) & 255) {
        if (animations[slot].id == id) {
            if (animations[slot].seen + 40 < frame_number) {
                animations[slot].hot = animations[slot].press = (Spring){0};
            }
            animations[slot].seen = frame_number;
            return &animations[slot];
        }
        if (!animations[slot].id) {
            animations[slot] = (Animation){.id = id, .seen = frame_number};
            return &animations[slot];
        }
    }
    memset(animations, 0, sizeof animations);
    return animation_of(id);
}

/** @brief Starts declaring the buttons of this frame. */
void ui_begin(void) {
    item_count = 0;
    buttons_blocked = mouse_only_buttons = false;
    frame_number++;
    if (input.step_x || input.step_y || input.ok) {
        input.using_keys = true;
    }
    if (input.mouse_moved) {
        input.using_keys = false;
    }
}

/** @brief Selects a button, for example when arriving at a screen. */
void ui_select(int id) {
    focused_id = id;
    held_id = -1;
}

/** @brief The selected button. */
int ui_focus(void) {
    return focused_id;
}

/** @brief The buttons that come next do not react: there is something on top. */
void ui_block(bool on) {
    buttons_blocked = on;
}

/** @brief The buttons that come next can only be used with the mouse: the arrows do not stop at them. */
void ui_mouse_only(bool on) {
    mouse_only_buttons = on;
}

/** @brief Whatever is held down is not pressed when the finger is lifted: it was dragging and not touching. */
void ui_release(void) {
    held_id = -1;
}

/** @brief Says where the button that is over everything is: nothing that is under it reacts to the mouse there. */
void ui_cover(Rect area) {
    cover_area = area;
}

/** @brief Whether the mouse is on the button that is over everything. */
bool ui_covered(void) {
    return cover_area.w > 0 && input.mouse.x >= cover_area.x && input.mouse.x <= cover_area.x + cover_area.w &&
           input.mouse.y >= cover_area.y && input.mouse.y <= cover_area.y + cover_area.h;
}

/** @brief Declares an area that can be pressed. */
bool ui_area(int id, Rect area, float *hot, float *press) {
    Animation *moves = animation_of(id);
    bool over = !buttons_blocked && (mouse_only_buttons || !ui_covered()) && input.mouse.x >= area.x &&
                input.mouse.x <= area.x + area.w && input.mouse.y >= area.y && input.mouse.y <= area.y + area.h,
         pressed = false;
    if (!buttons_blocked && !mouse_only_buttons && item_count < 512) {
        items[item_count++] = (UiButton){.id = id, .area = area};
    }
    if (over && input.mouse_moved && focused_id != id && !mouse_only_buttons) {
        focused_id = id;
        sound_play(ui_hover_sound, .5f, sound_note(id % 5));
    }
    if (over && input.click) {
        held_id = id;
        focused_id = mouse_only_buttons ? focused_id : id;
    }
    if (held_id == id && input.mouse_up) {
        pressed = over;
        held_id = -1;
        moves->press.speed = -7;
    }
    if (!buttons_blocked && !mouse_only_buttons && focused_id == id && input.ok) {
        pressed = true;
        moves->press.value = 1;
        moves->press.speed = -7;
    }
    bool selected = !buttons_blocked &&
                    (mouse_only_buttons ? over && !input.using_keys : focused_id == id && (input.using_keys || over));
    spring_move(&moves->hot, selected ? 1.f : 0.f, 420, 24, input.dt);
    spring_move(&moves->press, held_id == id ? 1.f : 0.f, 700, 24, input.dt);
    if (hot) {
        *hot = moves->hot.value;
    }
    if (press) {
        *press = moves->press.value;
    }
    return pressed;
}

/** @brief With every button declared, moves the selection with the arrows or the gamepad. */
void ui_end(void) {
    if (!input.step_x && !input.step_y) {
        return;
    }
    int current = -1;
    for (int i = 0; i < item_count; i++) {
        if (items[i].id == focused_id) {
            current = i;
        }
    }
    if (current < 0) {
        if (item_count) {
            focused_id = items[0].id;
            sound_play(ui_hover_sound, .5f, 1);
        }
        return;
    }
    Rect from = items[current].area;
    float from_x = from.x + from.w / 2, from_y = from.y + from.h / 2, nearest = 1e9f;
    int nearest_item = -1;
    for (int i = 0; i < item_count; i++) {
        if (i == current) {
            continue;
        }
        Rect other = items[i].area;
        float dx = other.x + other.w / 2 - from_x, dy = other.y + other.h / 2 - from_y,
              along = input.step_x ? dx * input.step_x : dy * input.step_y,
              across =
                  input.step_x ? SDL_fabsf(dy) - (from.h + other.h) * .25f : SDL_fabsf(dx) - (from.w + other.w) * .25f;
        if (along < 8) {
            continue;
        }
        float far = along + SDL_max(across, 0) * 3.2f;
        if (far < nearest) {
            nearest = far;
            nearest_item = i;
        }
    }
    if (nearest_item >= 0) {
        focused_id = items[nearest_item].id;
        sound_play(ui_hover_sound, .6f, sound_note(focused_id % 5));
    }
}

/** @brief Notes what the last button says: for whoever cannot see it. */
static void name_button(int id, const char *text) {
    if (item_count && items[item_count - 1].id == id) {
        SDL_strlcpy(items[item_count - 1].says, text, sizeof items[0].says);
    }
}

/** @brief The buttons of the last picture. */
int ui_buttons(UiButton *out, int most) {
    int count = SDL_min(item_count, most);
    memcpy(out, items, (size_t)count * sizeof *out);
    return count;
}

/** @brief A button with a background. */
bool ui_button(int id, Rect area, float radius, Color back, Color letters, float size, const char *text, float shown) {
    float hot, press;
    bool hit = ui_area(id, area, &hot, &press);
    name_button(id, text);
    if (shown <= 0) {
        return false;
    }
    float grow = (1 + .045f * hot - .07f * press) * appear_wide(shown, area.w);
    transform_push();
    transform_move(area.x + area.w / 2, area.y + area.h / 2 - 3 * hot + 5 * press);
    transform_scale(grow, grow);
    transform_rotate(.012f * hot * SDL_sinf(input.time * 7));
    if (hot > .02f) {
        draw_rect(-area.w / 2 - 6 * hot, -area.h / 2 - 6 * hot, area.w + 12 * hot, area.h + 12 * hot, radius + 6 * hot,
            back.r + back.g + back.b < 200 ? COLOR_YELLOW : COLOR_INK);
    }
    draw_rect(-area.w / 2, -area.h / 2, area.w, area.h, radius, back);
    text_draw(FONT_BOLD, size, 0, 0, 0, ALIGN_CENTER, letters, text);
    transform_pop();
    return hit;
}

/** @brief A button in pixel art. */
bool ui_pixel_button(
    int id, Rect area, float step, Color back, Color letters, float size, const char *text, float shown) {
    float hot, press;
    bool hit = ui_area(id, area, &hot, &press);
    name_button(id, text);
    if (shown <= 0) {
        return false;
    }
    float deep = 2 * step, down = SDL_clamp(press, 0, 1) * deep, comes = (1 - appear_wide(shown, area.w)) * 60;
    float x = area.x, y = area.y + down + comes, w = area.w, h = area.h - deep;
    Color edge = hot > .5f ? COLOR_WHITE : COLOR_INK, light = color_mix(back, COLOR_WHITE, .45f),
          dark = color_mix(back, COLOR_INK, .45f);
    draw_pixel_rect(x - step, y - step, w + 2 * step, h + deep - down + 2 * step, step, edge);
    draw_pixel_rect(x, y, w, h + deep - down, step, dark);
    draw_pixel_rect(x, y, w, h, step, back);
    draw_sharp_rect(x + step, y, w - 2 * step, step, light);
    text_draw(FONT_BOLD, size, 0, x + w / 2, y + h / 2, ALIGN_CENTER, letters, text);
    return hit;
}

/** @brief A text-only button, which gets underlined. */
bool ui_text_button(int id, float x, float center_y, float size, const char *text, float shown) {
    float width = text_width(FONT_BOLD, size, 0, text), hot, press;
    Rect area = {x - 14, center_y - size * 1.1f, width + 28, size * 2.2f};
    bool hit = ui_area(id, area, &hot, &press);
    name_button(id, text);
    if (shown <= 0) {
        return false;
    }
    float grow = (1 + .08f * hot - .08f * press) * shown;
    transform_push();
    transform_move(x + width / 2, center_y - 2 * hot);
    transform_scale(grow, grow);
    if (hot > .02f) {
        draw_rect(-width / 2 * hot, size * .78f, width * hot, 6, 3, COLOR_PINK);
    }
    text_draw(FONT_BOLD, size, 0, 0, 0, ALIGN_CENTER, COLOR_INK, text);
    transform_pop();
    return hit;
}

// ---------- texts

/** @brief Where the attention is: the mouse, or whatever is selected with the arrows. */
Vec2 ui_gaze(void) {
    if (input.using_keys) {
        for (int i = 0; i < item_count; i++) {
            if (items[i].id == focused_id) {
                return (Vec2){items[i].area.x + items[i].area.w / 2, items[i].area.y + items[i].area.h / 2};
            }
        }
    }
    return input.mouse;
}
