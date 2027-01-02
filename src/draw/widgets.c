/**
 * @file widgets.c
 * @brief The pieces of a menu.
 */
#include "draw/widgets.h"
#include "base/controls.h"
#include "base/own_texts.h"
#include "base/save.h"
#include "base/layout.h"
#include "base/text.h"
#include "draw/prompts.h"
#include "base/settings.h"
#include "base/window.h"

UiStyle ui_style = {.panel = {244, 246, 252, 255},
    .line = {19, 26, 58, 40},
    .button = {220, 226, 242, 255},
    .accent = {42, 98, 208, 255},
    .on_accent = {255, 255, 255, 255},
    .letters = {19, 26, 58, 255},
    .quiet = {90, 100, 143, 255},
    .focus = {19, 26, 58, 255},
    .radius = 14,
    .thick = 3,
    .size = 22};

static int dragged; ///< the slider that is being dragged, or 0

/** The least contrast of a text with what is behind it. */
#define READ 4.5f

/** @brief How much light a colour gives, as people see it, from 0 to 1. */
static float light_of(Color c) {
    float part[3] = {(float)c.r / 255, (float)c.g / 255, (float)c.b / 255};
    for (int i = 0; i < 3; i++) {
        part[i] = part[i] <= .04045f ? part[i] / 12.92f : SDL_powf((part[i] + .055f) / 1.055f, 2.4f);
    }
    return .2126f * part[0] + .7152f * part[1] + .0722f * part[2];
}

/** @brief How well two colours are told apart. */
float color_contrast(Color a, Color b) {
    float x = light_of(a), y = light_of(b);
    return (SDL_max(x, y) + .05f) / (SDL_min(x, y) + .05f);
}

/** @brief A style from four colours. */
UiStyle ui_style_from(Color panel, Color letters, Color accent, Color focus) {
    UiStyle style = ui_style;
    Color white = {255, 255, 255, 255}, ink = {16, 18, 28, 255};
    style.panel = panel;
    style.letters = letters;
    style.accent = accent;
    style.focus = focus;
    style.line = color_fade(letters, .18f);
    style.button = color_mix(panel, letters, .13f);
    style.quiet = color_mix(letters, panel, .3f);
    style.on_accent = color_contrast(white, accent) >= color_contrast(ink, accent) ? white : ink;
    return style;
}

/** @brief A shape with the corners of the style. */
static void draw_shape(Rect a, float radius, Color color) {
    if (!color.a) {
        return;
    }
    if (ui_style.pixel > 0) {
        draw_pixel_rect(a.x, a.y, a.w, a.h, ui_style.pixel, color);
    } else {
        draw_rect(a.x, a.y, a.w, a.h, SDL_min(radius, SDL_min(a.w, a.h) / 2), color);
    }
}

/** @brief The same, bigger or smaller on all of its sides. */
static Rect grown(Rect a, float by) {
    return (Rect){a.x - by, a.y - by, a.w + 2 * by, a.h + 2 * by};
}

/** @brief A shape with its line around it. */
static void draw_lined(Rect a, float radius, Color inside, Color line) {
    draw_shape(a, radius, inside);
    if (!line.a) {
        return;
    }
    float t = ui_style.pixel > 0 ? ui_style.pixel : ui_style.thick;
    Color solid = color_mix(inside, (Color){line.r, line.g, line.b, 255},
        (float)line.a / 255); // so that it does not cover what is behind twice
    draw_shape(a, radius, solid);
    draw_shape(grown(a, -t), radius - t, inside);
}

/** @brief A panel. */
void ui_panel(Rect area) {
    draw_lined(area, ui_style.radius * 1.4f, ui_style.panel, ui_style.line);
}

/** @brief What is selected has a line around it. It does not depend on colour only: it is also a bit bigger. */
static void draw_focus(Rect area, float hot) {
    if (hot > .05f) {
        float t = ui_style.pixel > 0 ? ui_style.pixel : ui_style.thick;
        draw_shape(
            grown(area, t * SDL_min(hot, 1.2f)), ui_style.radius + t, color_fade(ui_style.focus, SDL_min(hot, 1)));
    }
}

/** @brief A button with the style. */
bool ui_press(int id, Rect area, const char *text, bool main) {
    float hot, press;
    bool hit = ui_area(id, area, &hot, &press);
    ui_name(id, text);
    area.y += 3 * SDL_clamp(press, 0, 1);
    draw_focus(area, hot);
    Color back = main ? ui_style.accent : ui_style.button;
    Color letters = main ? ui_style.on_accent : ui_style.letters,
          lit = color_mix(back, letters, .1f * SDL_clamp(hot, 0, 1));
    if (color_contrast(lit, letters) < READ && color_contrast(lit, letters) < color_contrast(back, letters)) {
        lit =
            back; // what is selected has to be read as well as the others: the line around it already says which one it is
    }
    draw_shape(area, ui_style.radius, lit);
    text_draw(FONT_BOLD, ui_style.size, 0, area.x + area.w / 2, area.y + area.h / 2, ALIGN_CENTER,
        main ? ui_style.on_accent : ui_style.letters, text);
    return hit;
}

/** @brief Was something also there in the picture before? If not, it has just come out. seen: output, when it was there for the last time. */
static bool still_there(Uint64 *seen) {
    bool there = ui_pictures() - *seen <= 1;
    *seen = ui_pictures();
    return there;
}

/** @brief What all the rows have. */
static bool row_begin(int id, Rect area, const char *label, float *hot) {
    float press;
    bool hit = ui_area(id, area, hot, &press);
    ui_name(id, label);
    if (*hot > .05f) {
        draw_focus(area, *hot);
        draw_shape(area, ui_style.radius, color_mix(ui_style.panel, ui_style.letters, .06f));
    }
    text_draw(FONT_REGULAR, ui_style.size, 0, area.x + 18, area.y + area.h / 2, ALIGN_LEFT, ui_style.letters, label);
    return hit;
}

/** @brief Is this the row that is being used? Never while they are blocked, though it is still the selected one. */
static bool in_use(int id) {
    return !ui_blocked() && ui_focus() == id;
}

/** @brief The arrows change the row that is selected, and do not go to another button. */
static int row_step(int id) {
    if (!in_use(id) || !input.step_x) {
        return 0;
    }
    int way = input.step_x;
    input.step_x = 0;
    return way;
}

/** @brief Something that is on or off. */
bool ui_switch(int id, Rect area, const char *label, int *on) {
    float hot;
    bool hit = row_begin(id, area, label, &hot);
    int way = row_step(id);
    bool changes = hit || (way > 0 && !*on) || (way < 0 && *on);
    if (changes) {
        *on = !*on;
    }
    Rect track = {area.x + area.w - 78, area.y + area.h / 2 - 16, 60, 32};
    float inset = ui_style.pixel > 0 ? ui_style.pixel : 4;
    draw_shape(track, 16, *on ? ui_style.accent : ui_style.button);
    draw_shape((Rect){track.x + (*on ? track.w - 32 + inset : inset), track.y + inset, 32 - 2 * inset, 32 - 2 * inset},
        16, *on ? ui_style.on_accent : ui_style.quiet);
    return changes;
}

/** @brief A number between two. */
bool ui_slider(int id, Rect area, const char *label, int *value, int least, int most) {
    float hot;
    row_begin(id, area, label, &hot);
    Rect track = {area.x + area.w * .5f, area.y + area.h / 2 - 5, area.w * .5f - 76, 10};
    Rect hand = {track.x - 14, area.y, track.w + 28, area.h}; // it can be touched without aiming
    static Uint64 seen;
    if (dragged == id && !still_there(&seen)) {
        dragged = 0; // it went away while it was being held
    }
    int before = *value;
    *value += row_step(id) * SDL_max((most - least) / 20, 1);
    if (input.click && in_use(id) && input.mouse.x >= hand.x && input.mouse.x <= hand.x + hand.w &&
        input.mouse.y >= hand.y && input.mouse.y <= hand.y + hand.h) {
        dragged = id;
        seen = ui_pictures();
    }
    if (dragged == id && !ui_blocked() && (input.mouse_down || input.click)) { // it can be let go in the same picture
        *value = least + (int)SDL_roundf((input.mouse.x - track.x) / track.w * (float)(most - least));
    } else if (dragged == id) {
        dragged = 0;
    }
    *value = SDL_clamp(*value, least, most);
    float part = most > least ? (float)(*value - least) / (float)(most - least) : 0;
    draw_shape(track, 5, ui_style.button);
    if (part > 0) {
        draw_shape((Rect){track.x, track.y, SDL_max(track.w * part, 10), track.h}, 5, ui_style.accent);
    }
    float big = 11 + 2 * SDL_clamp(hot, 0, 1);
    draw_shape((Rect){track.x + track.w * part - big, track.y + 5 - big, big * 2, big * 2}, big, ui_style.accent);
    char says[16];
    SDL_snprintf(says, sizeof says, "%d", *value);
    text_draw(
        FONT_BOLD, ui_style.size, 0, area.x + area.w - 18, area.y + area.h / 2, ALIGN_RIGHT, ui_style.letters, says);
    return *value != before;
}

/** @brief One of several things. */
int ui_choice(int id, Rect area, const char *label, const char *now) {
    float hot;
    bool hit = row_begin(id, area, label, &hot);
    float right = area.x + area.w - 28, y = area.y + area.h / 2;
    float left = SDL_min(
        area.x + area.w * .5f, right - text_width(FONT_BOLD, ui_style.size, 0, now) - 44); // the arrows never touch it
    int way = row_step(id);
    if (hit) { // the arrow on the left goes back; everywhere else, on
        way = !input.using_keys && SDL_fabsf(input.mouse.x - left) < 40 ? -1 : 1;
    }
    for (int k = -1; k <= 1; k += 2) {
        float x = k < 0 ? left : right;
        draw_polygon((Vec2[]){{x + 6 * (float)k, y}, {x - 5 * (float)k, y - 8}, {x - 5 * (float)k, y + 8}}, 3,
            color_mix(ui_style.quiet, ui_style.accent, SDL_clamp(hot, 0, 1)));
    }
    text_draw(FONT_BOLD, ui_style.size, 0, (left + right) / 2, y, ALIGN_CENTER, ui_style.letters, now);
    return way;
}

/** @brief Puts what has been typed in a text, as much as fits. A letter with accent takes several bytes, and is not cut. */
static void write_in(char *text, int room, bool code) {
    for (; input.erased > 0 && *text; input.erased--) {
        const char *end = text + SDL_strlen(text);
        SDL_StepBackUTF8(text, &end);
        text[end - text] = 0;
    }
    int length = (int)SDL_strlen(text);
    for (const char *at = input.typed; *at;) {
        const char *from = at;
        Uint32 letter = SDL_StepUTF8(&at, NULL);
        int bytes = (int)(at - from);
        if (letter < 32 || letter == 127 || letter == SDL_INVALID_UNICODE_CODEPOINT ||
            (code && (letter > 127 || !SDL_isalnum((int)letter)))) {
            continue;
        }
        if (length + bytes >= room) {
            break;
        }
        SDL_memcpy(text + length, from, (size_t)bytes);
        text[length] = code ? (char)SDL_toupper(text[length]) : text[length];
        length += bytes;
    }
    text[length] = 0;
    input.typed[0] = 0;
}

/** @brief A place to write in. */
bool ui_field(int id, Rect area, const char *label, char *text, int room, bool code) {
    static int written; // the one that was pressed: it goes on though the mouse moves away
    static Uint64 seen; // when it was there for the last time
    if (written == id) {
        written = still_there(&seen) ? written : 0;
    }
    float hot;
    bool hit = row_begin(id, area, label, &hot);
    written = hit ? id : input.click && written == id ? 0 : written;
    seen = hit ? ui_pictures() : seen;
    bool on = !ui_blocked() && (written == id || (ui_focus() == id && input.using_keys));
    written = on && input.step_y ? 0 : written;
    if (on) {
        input.typing = true;
        write_in(text, room, code);
    }
    Rect box = {area.x + area.w * .42f, area.y + 6, area.w * .58f - 12, area.h - 12};
    draw_shape(box, ui_style.radius, ui_style.button);
    float wide = text_width(FONT_BOLD, ui_style.size, 0, text), hidden = SDL_max(0, wide + 30 - box.w);
    bool right = text_from_right(text);
    float x = right ? box.x + box.w - 14 - wide + hidden : box.x + 14 - hidden; // its end is always seen
    clip_begin(box.x + 8, box.y, box.w - 16, box.h);
    text_draw(FONT_BOLD, ui_style.size, 0, x, box.y + box.h / 2, ALIGN_LEFT, ui_style.letters, text);
    clip_end();
    if (on && (settings.calm || SDL_fmodf(input.time, 1) < .6f)) {
        draw_rect(right ? x - 4 : x + wide + 2, box.y + box.h / 2 - ui_style.size * .6f, 2, ui_style.size * 1.2f, 0,
            ui_style.accent);
    }
    return on && input.ok && hit;
}

/** @brief A bar, such as the life. */
void ui_bar(Rect area, float part, float *late, Color color) {
    part = SDL_clamp(part, 0, 1);
    *late = *late > part ? SDL_max(*late - input.dt * SDL_max((*late - part) * 2.5f, .12f), part) : part;
    draw_shape(area, SDL_min(ui_style.radius, area.h / 2), color_mix(color, COLOR_INK, .72f));
    float least = ui_style.pixel > 0 ? 2 * ui_style.pixel : area.h;
    if (*late > part) {
        draw_shape((Rect){area.x, area.y, SDL_max(area.w * *late, least), area.h}, area.h / 2,
            color_mix(color, COLOR_WHITE, .7f));
    }
    if (part > 0) {
        draw_shape(
            (Rect){area.x, area.y, SDL_max(area.w * part, least), area.h}, SDL_min(ui_style.radius, area.h / 2), color);
    }
}

/** @brief A note beside something. It goes over it or, if it does not fit, under it. */
void ui_tip(Rect near, const char *text) {
    float size = ui_style.size * .86f, wide = SDL_min(text_width(FONT_REGULAR, size, 0, text), 340);
    float high = text_block(FONT_REGULAR, size, 0, 0, wide + 2, ALIGN_LEFT, COLOR_WHITE, text, 0);
    Rect area = {near.x + near.w / 2 - wide / 2 - 16, near.y - high - 34, wide + 32, high + 22};
    if (area.y < view_area.y + 8) {
        area.y = near.y + near.h + 12;
    }
    area.y = SDL_clamp(area.y, view_area.y + 8, SDL_max(view_area.y + view_area.h - area.h - 8, view_area.y + 8));
    area.x = SDL_clamp(area.x, view_area.x + 8, view_area.x + view_area.w - area.w - 8);
    draw_shape(area, ui_style.radius, ui_style.letters);
    text_block(FONT_REGULAR, size, area.x + 16, area.y + 11, wide + 2, ALIGN_LEFT, ui_style.panel, text, -1);
}

/** @brief When something was saved, as it is written where the player lives. */
static void write_date(SDL_Time when, char *to, size_t room) {
    SDL_DateTime d;
    SDL_DateFormat order = SDL_DATE_FORMAT_DDMMYYYY;
    SDL_TimeFormat hours = SDL_TIME_FORMAT_24HR;
    to[0] = 0;
    if (!when || !SDL_TimeToDateTime(when, &d, !game_testing)) {
        return;
    }
    if (!game_testing) { // a test says the same in any country
        SDL_GetDateTimeLocalePreferences(&order, &hours);
    }
    const int first = order == SDL_DATE_FORMAT_MMDDYYYY ? d.month : d.day,
              second = order == SDL_DATE_FORMAT_MMDDYYYY ? d.day : d.month;
    if (order == SDL_DATE_FORMAT_YYYYMMDD) {
        SDL_snprintf(to, room, "%d-%02d-%02d  %d:%02d", d.year, d.month, d.day, d.hour, d.minute);
    } else {
        SDL_snprintf(to, room, "%d/%d/%d  %d:%02d", first, second, d.year, d.hour, d.minute);
    }
}

/** @brief One of the saved games. True if it is chosen. */
static bool save_row(int id, Rect row, int number, const SaveInfo *info, const char *empty, bool can) {
    float hot = 0, press = 0;
    char text[SAVE_SAYS + 8], date[40];
    bool hit = can && ui_area(id, row, &hot, &press);
    const char *says = info->here ? info->says : empty;
    SDL_snprintf(text, sizeof text, "%d. %s", number, says);
    if (can) {
        ui_name(id, text);
    }
    draw_focus(row, hot);
    draw_shape(row, ui_style.radius, info->here ? ui_style.button : color_fade(ui_style.button, .45f));
    Rect in = rect_inset(row, 16), side = rect_left(&in, 44);
    text_draw(FONT_BOLD, ui_style.size * 1.4f, 0, side.x + 8, row.y + row.h / 2, ALIGN_LEFT,
        info->here ? ui_style.accent : ui_style.quiet, (SDL_snprintf(text, sizeof text, "%d", number), text));
    write_date(info->when, date, sizeof date);
    float middle = row.y + row.h / 2, up = date[0] ? 13 : 0;
    clip_begin(in.x, row.y, in.w, row.h);
    text_draw(FONT_BOLD, ui_style.size, 0, in.x, middle - up, ALIGN_LEFT,
        info->here ? ui_style.letters : ui_style.quiet, says);
    text_draw(FONT_REGULAR, SDL_max(ui_style.size * .8f, 16), 0, in.x, middle + up, ALIGN_LEFT,
        color_mix(ui_style.quiet, ui_style.letters, .4f), date);
    clip_end();
    return hit;
}

/** @brief The screen of the saved games. */
int ui_saves(int first_id, Rect area, int from, int count, bool with_empty) {
    static SaveInfo infos[SAVE_SLOTS];
    static float last_seen = -9; // they are files: they are only read when this comes out, and when one changes
    static int asks = -1; // the place that is going to be erased, if it is said again
    static int shown_from = -1, shown_count, changes; // which ones are in infos
    from = SDL_clamp(from, 0, SAVE_SLOTS - 1);
    count = SDL_clamp(count, 1, SAVE_SLOTS - from);
    if (SDL_fabsf(input.time - last_seen) > .3f || shown_from != from || shown_count != count ||
        changes != save_changes()) { // another page, or another screen: what was asked about is not there any more
        for (int i = 0; i < count; i++) {
            infos[i] = save_info(from + i);
        }
        asks = -1;
        shown_from = from;
        shown_count = count;
        changes = save_changes();
    }
    last_seen = input.time;
    int chosen = SAVES_NONE;
    ui_panel(area);
    Rect in = rect_inset(area, 24), top = rect_top(&in, 58), low = rect_bottom(&in, 56);
    text_draw(
        FONT_BOLD, ui_style.size * 1.5f, 0, top.x + 12, top.y + 22, ALIGN_LEFT, ui_style.letters, text_own(OWN_SAVES));
    rect_bottom(&in, 12);
    for (int i = 0; i < count; i++) {
        Rect row = rect_inset(rect_cell(in, 1, count, 10, i), 0);
        SaveInfo *info = &infos[i];
        if (info->here || info->broken) {
            Rect erase = rect_right(&row, 130);
            rect_right(&row, 10);
            if (ui_press(
                    first_id + 2 * i + 1, erase, text_own(asks == from + i ? OWN_SURE : OWN_ERASE), asks == from + i)) {
                if (asks == from + i && save_erase(from + i)) {
                    *info = save_info(from + i);
                    changes = save_changes();
                    ui_select(first_id + 2 * i);
                    input.ok = false; // this press was for erasing it, and not for choosing it too
                }
                asks = asks == from + i ? -1 : from + i;
            }
        }
        if (save_row(first_id + 2 * i, row, from ? from + i : i + 1, info,
                text_own(info->broken ? OWN_BROKEN : OWN_EMPTY), info->here || with_empty)) {
            chosen = from + i;
            last_seen = -9; // it may be going to be written
        }
    }
    if (asks >= 0 && ui_focus() != first_id + 2 * (asks - from) + 1) {
        asks = -1; // they have gone to something else
    }
    if (ui_press(first_id + 38, rect_right(&low, 160), text_own(OWN_BACK), false) || input.back) {
        input.back = false;
        last_seen = -9;
        return SAVES_CLOSED;
    }
    return chosen;
}

/** The first number of the screen of the controls when it is inside the one of the options. */
#define CONTROLS_ID 9000
/** How high each row of the controls is. */
#define CONTROL_ROW 48

/** @brief The key or the button of one of them, which is pressed to change it. */
static void control_place(int id, Rect area, int which, bool of_gamepad, const char *does, const char *wait) {
    int waiting;
    bool pad;
    bool now = control_waits(&waiting, &pad) && waiting == which && pad == of_gamepad;
    float hot, press;
    bool hit = ui_area(id, area, &hot, &press);
    char name[96];
    SDL_snprintf(name, sizeof name, "%s: %s", does, control_reads(which, of_gamepad));
    ui_name(id, name);
    draw_focus(area, hot);
    draw_shape(area, ui_style.radius, now ? ui_style.accent : ui_style.button);
    if (now) {
        text_draw(FONT_BOLD, ui_style.size * .85f, 0, rect_middle(area).x, rect_middle(area).y, ALIGN_CENTER,
            ui_style.on_accent, wait);
    } else {
        int before = prompts_forced; // each column is of its own, whatever is in the hands
        prompts_forced = !of_gamepad                                                         ? WITH_KEYBOARD
                         : prompts_with() == WITH_KEYBOARD || prompts_with() == WITH_FINGERS ? WITH_XBOX
                                                                                             : (int)prompts_with();
        float size = area.h * .92f,
              wide = control_draw(which, -9000, 0, size, ui_style.letters); // out of sight, to know how wide it is
        control_draw(which, rect_middle(area).x - wide / 2, rect_middle(area).y, size, ui_style.letters);
        prompts_forced = before;
    }
    if (hit && !now) {
        control_change(which, of_gamepad);
    }
}

/** @brief The screen where the controls are changed. */
bool ui_controls(int first_id, Rect area) {
    static int page;
    int waiting;
    bool pad, busy = control_waits(&waiting, &pad), changed = false;
    ui_panel(area);
    Rect in = rect_inset(area, 24), top = rect_top(&in, 58), low = rect_bottom(&in, 56), more = rect_bottom(&in, 104);
    text_draw(FONT_BOLD, ui_style.size * 1.5f, 0, top.x + 12, top.y + 22, ALIGN_LEFT, ui_style.letters,
        text_own(OWN_CONTROLS));
    float column = SDL_min(in.w * .27f, 170);
    text_draw(FONT_BOLD, ui_style.size * .85f, 0, in.x + in.w - column * 1.5f - 10, top.y + 26, ALIGN_CENTER,
        ui_style.quiet, text_own(OWN_KEYBOARD));
    text_draw(FONT_BOLD, ui_style.size * .85f, 0, in.x + in.w - column * .5f, top.y + 26, ALIGN_CENTER, ui_style.quiet,
        text_own(OWN_GAMEPAD));
    int all = controls_count() + 4, fit = SDL_max((int)(in.h / CONTROL_ROW), 1), pages = (all + fit - 1) / fit;
    page = SDL_clamp(page, 0, pages - 1);
    for (int i = page * fit; i < SDL_min(all, (page + 1) * fit); i++) {
        int which = i < controls_count() ? i : i - all; // first those of the game, and then those for moving
        Rect row = rect_top(&in, CONTROL_ROW), button = rect_inset(rect_right(&row, column), 3),
             key = rect_inset(rect_right(&row, column + 10), 3);
        const char *does = which < 0 ? text_own((OwnText)(OWN_UP + which + 4)) : text_get(control_name(which));
        text_draw(FONT_REGULAR, ui_style.size, 0, row.x + 12, row.y + row.h / 2, ALIGN_LEFT, ui_style.letters, does);
        control_place(first_id + 2 * i, key, which, false, does, text_own(OWN_PRESS_ONE));
        if (which >= 0) {
            control_place(first_id + 2 * i + 1, button, which, true, does, text_own(OWN_PRESS_ONE));
        }
    }
    changed |= ui_slider(first_id + 70, rect_top(&more, 48), text_own(OWN_VIBRATION), &settings.rumble, 0, 10);
    if (changed) {
        input_rumble(0, .6f, .6f, .15f); // so that it is felt how much it is
    }
    changed |= ui_switch(first_id + 71, rect_top(&more, 48), text_own(OWN_PRESS_ONCE), &settings.press_once);
    if (changed) {
        settings_save();
    }
    bool done = ui_press(first_id + 72, rect_right(&low, 160), text_own(OWN_DONE), true);
    rect_right(&low, 12);
    if (ui_press(first_id + 73, rect_right(&low, 180), text_own(OWN_AS_BEFORE), false)) {
        controls_reset();
    }
    if (pages > 1) {
        char text[16];
        SDL_snprintf(text, sizeof text, "%d/%d", page + 1, pages);
        rect_right(&low, 12);
        page = (page + ui_choice(first_id + 74, low, "", text) + pages) % pages;
    }
    if (input.back && !busy) {
        input.back = false;
        done = true;
    }
    if (done) {
        control_change(CONTROLS_MOST, false); // nobody is waiting any more
        page = 0;
    }
    return done;
}

/** @brief A whole screen of options. */
bool ui_options(int first_id, Rect area) {
    static bool in_controls;
    static Uint64 seen;
    if (!still_there(&seen) && in_controls) { // it was closed from there: it opens at its beginning
        in_controls = false;
        control_change(CONTROLS_MOST, false);
    }
    if (in_controls) {
        Rect whole = rect_place(area, SDL_max(area.w, 640), SDL_max(area.h, 560), .5f, .5f);
        if (ui_controls(CONTROLS_ID, whole)) {
            in_controls = false;
            ui_select(first_id + 7);
        }
        return false;
    }
    ui_panel(area);
    text_draw(FONT_BOLD, ui_style.size * 1.5f, 0, area.x + 42, area.y + 46, ALIGN_LEFT, ui_style.letters,
        text_own(OWN_OPTIONS));
    float high = (area.h - 88 - 84) / 7;
    Rect row = {area.x + 24, area.y + 84, area.w - 48, high - 6};
    bool changed = false, screen = false;
    changed |= ui_slider(first_id, row, text_own(OWN_EFFECTS), &settings.effects_volume, 0, 10);
    row.y += high;
    changed |= ui_slider(first_id + 1, row, text_own(OWN_MUSIC), &settings.music_volume, 0, 10);
    row.y += high;
    changed |= ui_switch(first_id + 8, row, text_own(OWN_MONO), &settings.mono);
    row.y += high;
    screen |= ui_switch(first_id + 2, row, text_own(OWN_FULL_SCREEN), &settings.fullscreen);
    row.y += high;
    changed |= ui_switch(first_id + 3, row, text_own(OWN_CALM), &settings.calm);
    row.y += high;
    screen |= ui_switch(first_id + 4, row, text_own(OWN_SMOOTH), &settings.vsync);
    row.y += high;
    int way = ui_choice(first_id + 5, row, text_own(OWN_LANGUAGE), language_name(settings.language));
    if (way) {
        language_set(language_next(way));
        changed = true;
    }
    if (screen) {
        window_apply();
    }
    if (changed || screen) {
        settings_apply();
        settings_save();
    }
    if (controls_count() &&
        ui_press(first_id + 7, (Rect){area.x + 24, area.y + area.h - 74, 180, 52}, text_own(OWN_CONTROLS), false)) {
        in_controls = true;
        ui_select(CONTROLS_ID);
    }
    bool done =
        ui_press(first_id + 6, (Rect){area.x + area.w - 204, area.y + area.h - 74, 180, 52}, text_own(OWN_DONE), true);
    if (input.back) {
        input.back = false; // it closes this, and not the game
        done = true;
    }
    return done;
}
