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
static Rect areas[512]; ///< where something can be pressed, also what the arrows do not stop at
static int area_count; ///< how many of them there are
static int focused_id = -1; ///< the one that is selected
static int held_id = -1; ///< the one that is held down with the mouse, or -1
static Animation animations[256]; ///< a table: each button is found by its id
static bool buttons_blocked; ///< see ui_block()
static bool mouse_only_buttons; ///< see ui_mouse_only()
static Rect cover_area; ///< where the button that is over everything is
static Uint64 frame_number; ///< pictures since the start: to know which buttons are no longer there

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
    item_count = area_count = 0;
    buttons_blocked = mouse_only_buttons = input.typing = false; // whoever is written in says so in every picture
    frame_number++;
    if (input.step_x || input.step_y || input.ok) {
        input.using_keys = true;
    }
    if (input.mouse_moved) {
        input.using_keys = false;
    }
}

/** @brief How many there have been. */
Uint64 ui_pictures(void) {
    return frame_number;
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

/** @brief Do the buttons do nothing now? */
bool ui_blocked(void) {
    return buttons_blocked;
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

/** @brief Is a place inside of an area? */
static bool is_in(Rect area, float x, float y) {
    return x >= area.x && x <= area.x + area.w && y >= area.y && y <= area.y + area.h;
}

/** @brief Whether the mouse is on the button that is over everything. */
bool ui_covered(void) {
    return cover_area.w > 0 && is_in(cover_area, input.mouse.x, input.mouse.y);
}

/** @brief Is there anything to press at this place? */
bool ui_at(float x, float y) {
    bool found = cover_area.w > 0 && is_in(cover_area, x, y);
    for (int i = 0; i < area_count && !found; i++) {
        found = is_in(areas[i], x, y);
    }
    return found;
}

/** @brief Declares an area that can be pressed. */
bool ui_area(int id, Rect area, float *hot, float *press) {
    Animation *moves = animation_of(id);
    bool over = !buttons_blocked && (mouse_only_buttons || !ui_covered()) && is_in(area, input.mouse.x, input.mouse.y),
         pressed = false;
    if (!buttons_blocked && area_count < 512) {
        areas[area_count++] = area;
    }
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
        held_id = input.click && input.mouse_down ? id : -1; // it can be let go and pressed again in the same picture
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
    if (!input.mouse_down) {
        held_id = -1; // it was let go, also if that button was not there any more to notice it
    }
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
void ui_name(int id, const char *text) {
    if (item_count && items[item_count - 1].id == id) {
        UiButton *last = &items[item_count - 1];
        last->cut = SDL_utf8strlcpy(last->says, text, sizeof last->says) < strlen(text);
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
    if (shown <= 0) { // it is not there yet: nobody can select it, nor be told of it
        return false;
    }
    float hot, press;
    bool hit = ui_area(id, area, &hot, &press);
    ui_name(id, text);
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
    if (shown <= 0) { // it is not there yet: nobody can select it, nor be told of it
        return false;
    }
    float hot, press;
    bool hit = ui_area(id, area, &hot, &press);
    ui_name(id, text);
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
    if (shown <= 0) { // the same
        return false;
    }
    float width = text_width(FONT_BOLD, size, 0, text), hot, press;
    Rect area = {x - 14, center_y - size * 1.1f, width + 28, size * 2.2f};
    bool hit = ui_area(id, area, &hot, &press);
    ui_name(id, text);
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
