/**
 * @file input.c
 * @brief Mouse, keyboard, gamepads and fingers. The same buttons can be used with any of them.
 */
#include "run/input.h"
#include "run/inside.h"
#include "base/controls.h"
#include "base/settings.h"
#include "base/window.h"
#include "draw/prompts.h"
#include "draw/ui.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** @brief The stick of a gamepad, which gives steps while it is held. */
typedef struct {
    int dev; ///< which gamepad, or 0 if this place is free
    int x; ///< where it is held: -1, 0 or 1
    int y; ///< the same, downwards
    float t; ///< seconds until the next step
} Hold;

static Hold holds[8]; ///< each gamepad has its own
static const Game *game; ///< the one that is running
static bool finger_gone; ///< the finger that works as a mouse has just been lifted

void input_game(const Game *g) {
    controls_back(&input.back);
    game = g;
}

/** @brief The place of a gamepad among those that are held; the first one if there are too many. */
static Hold *hold_of(int dev) {
    Hold *free_ = NULL;
    for (size_t i = 0; i < SDL_arraysize(holds); i++) {
        if (holds[i].dev == dev) {
            return &holds[i];
        }
        free_ = !free_ && !holds[i].x && !holds[i].y ? &holds[i] : free_;
    }
    free_ = free_ ? free_ : holds;
    *free_ = (Hold){.dev = dev};
    return free_;
}

/**
 * @brief A step: the game can use it, and otherwise it moves the selection.
 * @param dev the gamepad, or 0 for the keyboard
 * @param x -1, 0 or 1
 * @param y -1, 0 or 1
 */
static void step(int dev, int x, int y) {
    if (game->on_step && game->on_step(dev, x, y)) {
        return;
    }
    input.step_x = x ? x : input.step_x;
    input.step_y = y ? y : input.step_y;
}

void input_clear(void) {
    input.ok = input.back = input.pause = input.click = input.right_click = input.mouse_up = input.mouse_moved = false;
    input.wheel = 0;
    input.step_x = input.step_y = 0;
    input.typed[0] = 0;
    input.erased = 0;
    controls_clear();
}

/** @brief A letter back: of what has just been typed in this same picture or, if there is nothing, of what there was. */
static void erase_one(void) {
    const char *end = input.typed + strlen(input.typed);
    if (input.typed[0]) {
        SDL_StepBackUTF8(input.typed, &end);
        input.typed[end - input.typed] = 0;
    } else {
        input.erased++;
    }
}

/** @brief The keys that do something in a text. True if this was one of them. */
static bool on_text_key(const SDL_KeyboardEvent *key) {
    if (key->key == SDLK_BACKSPACE) {
        erase_one();
    } else if (key->key == SDLK_V && (key->mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI))) {
        char *text = SDL_GetClipboardText();
        SDL_utf8strlcpy(input.typed, text ? text : "", sizeof input.typed);
        SDL_free(text);
    } else { // Enter, Esc and the arrows do what they always do
        return key->key == SDLK_SPACE || (key->key < SDLK_SCANCODE_MASK && key->key > 32 && key->key < 127);
    }
    return true;
}

/** @brief A key goes down. */
static void on_key(const SDL_KeyboardEvent *key) {
    input.pad = 0;
    input.using_finger = false;
    SDL_Keycode k = key->key;
    if (k == SDLK_F11 || (k == SDLK_RETURN && (key->mod & SDL_KMOD_ALT))) {
        if (!key->repeat) {
            settings.fullscreen = !settings.fullscreen;
            window_apply();
            settings_save();
        }
        return;
    }
    if (input.typing ? on_text_key(key) : game->on_key && game->on_key(key)) {
        return;
    }
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
        step(0, k == SDLK_LEFT ? -1 : 1, 0);
    } else if (k == SDLK_UP || k == SDLK_DOWN) {
        step(0, 0, k == SDLK_UP ? -1 : 1);
    } else if (key->repeat) {
        return;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
        input.ok = input.ok_down = true;
    } else if (k == SDLK_ESCAPE || k == SDLK_AC_BACK) {
        input.back = true;
    }
}

/** @brief A button of a gamepad goes down. */
static void on_button(int dev, int button) {
    input.pad = dev;
    input.using_finger = false;
    if (game->on_pad_button && game->on_pad_button(dev, button)) {
        return;
    }
    switch (button) {
        case SDL_GAMEPAD_BUTTON_SOUTH:
            input.ok = input.ok_down = true;
            break;
        case SDL_GAMEPAD_BUTTON_EAST:
            input.back = true;
            break;
        case SDL_GAMEPAD_BUTTON_START:
            input.pause = true;
            break;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
            step(dev, -1, 0);
            break;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            step(dev, 1, 0);
            break;
        case SDL_GAMEPAD_BUTTON_DPAD_UP:
            step(dev, 0, -1);
            break;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
            step(dev, 0, 1);
            break;
        default:
            break;
    }
}

/** @brief The left stick, which works as a d-pad. */
static void on_axis(const SDL_GamepadAxisEvent *a) {
    if (a->axis != SDL_GAMEPAD_AXIS_LEFTX && a->axis != SDL_GAMEPAD_AXIS_LEFTY) {
        return;
    }
    int v = a->value > 18000 ? 1 : a->value < -18000 ? -1 : 0;
    bool across = a->axis == SDL_GAMEPAD_AXIS_LEFTX;
    Hold *h = hold_of((int)a->which);
    int *held = across ? &h->x : &h->y;
    if (v == *held) {
        return;
    }
    *held = v;
    h->t = .38f;
    if (v) { // a stick that is not quite still does not count
        input.pad = (int)a->which;
        input.using_finger = false;
        step(h->dev, across ? v : 0, across ? 0 : v);
    }
}

void input_repeat(float dt) {
    for (size_t i = 0; i < SDL_arraysize(holds); i++) {
        Hold *h = &holds[i];
        if ((h->x || h->y) && (h->t -= dt) < 0) {
            h->t = SDL_max(h->t + .13f,
                0); // what has gone by counts for the next one: so many a second, with any number of pictures
            step(h->dev, h->x, h->y);
        }
    }
}

/** @brief A finger while playing: the stick on the left and the button on the right, both at the same time. */
static void on_finger(Uint32 type, const SDL_TouchFingerEvent *f) {
    Vec2 at = gfx_from_part(f->x, f->y);
    float x = at.x, y = at.y;
    TouchResult did = {0};
    if (type == SDL_EVENT_FINGER_DOWN) {
        bool free_ = touch_plays != TOUCH_NOTHING && !ui_at(x, y);
        if (free_ && (touch_plays == TOUCH_PLAYS || input_moves())) {
            did = touch_down(&touch_pad, (long long)f->fingerID, x, y);
        } else {
            did.press =
                free_ && !ui_buttons(&(UiButton){0}, 1); // with only one thing to do, all the screen is the button
        }
    } else if (type == SDL_EVENT_FINGER_MOTION) {
        did = touch_move(&touch_pad, (long long)f->fingerID, x, y);
    } else {
        did = touch_up(&touch_pad, (long long)f->fingerID);
    }
    if (did.step_x || did.step_y) {
        step(0, did.step_x, did.step_y);
    }
    static SDL_FingerID holds_ok; // which finger is on the button
    if (did.press && type != SDL_EVENT_FINGER_CANCELED) {
        input.ok = true;
    }
    if (did.press && type == SDL_EVENT_FINGER_UP) { // a quick tap on the side of the stick: it is over already
        controls_ok(true);
        controls_ok(false);
    }
    if (did.press && type == SDL_EVENT_FINGER_DOWN) {
        controls_ok(true);
        input.ok_down = true;
        holds_ok = f->fingerID;
    } else if (f->fingerID == holds_ok && (type == SDL_EVENT_FINGER_UP || type == SDL_EVENT_FINGER_CANCELED)) {
        controls_ok(false);
        input.ok_down = false;
    }
}

/** @brief A button of the mouse, or the first finger, which works as one. */
static void on_mouse(const SDL_MouseButtonEvent *b, bool down) {
    if (b->button == SDL_BUTTON_RIGHT) {
        input.right_click = input.right_click || down;
    }
    if (b->button != SDL_BUTTON_LEFT) {
        return;
    }
    input.mouse_down = down;
    if (down) { // to move the mouse without meaning it is not to play with it
        input.pad = 0;
        input.click = true;
        finger_gone = false; // another one comes in the same picture
        input.using_finger = b->which == SDL_TOUCH_MOUSEID;
    } else {
        input.mouse_up = true;
        finger_gone = b->which == SDL_TOUCH_MOUSEID;
    }
}

bool input_event(const SDL_Event *e) {
    input.now_ms = (double)e->common.timestamp / 1e6;
    if (controls_event(e, input.typing)) {
        return true;
    }
    switch (e->type) {
        case SDL_EVENT_QUIT:
            return false;
        case SDL_EVENT_MOUSE_MOTION: {
            float d = SDL_GetWindowPixelDensity(main_window);
            input.mouse = gfx_from_window(e->motion.x * d, e->motion.y * d);
            input.mouse_moved = true;
            input.using_finger = e->motion.which == SDL_TOUCH_MOUSEID;
            if (!input.using_finger) {
                SDL_ShowCursor();
            }
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            on_mouse(&e->button, e->type == SDL_EVENT_MOUSE_BUTTON_DOWN);
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            input.wheel += e->wheel.y;
            break;
        case SDL_EVENT_FINGER_DOWN:
        case SDL_EVENT_FINGER_MOTION:
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED:
            on_finger(e->type, &e->tfinger);
            break;
        case SDL_EVENT_KEY_DOWN:
            on_key(&e->key);
            break;
        case SDL_EVENT_TEXT_INPUT:
            if (input.typing) {
                size_t there = strlen(input.typed); // what does not fit is cut between two letters
                SDL_utf8strlcpy(input.typed + there, e->text.text, sizeof input.typed - there);
            }
            break;
        case SDL_EVENT_KEY_UP:
            if (e->key.key == SDLK_RETURN || e->key.key == SDLK_KP_ENTER || e->key.key == SDLK_SPACE) {
                input.ok_down = false;
            }
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST: // whoever lets go in another window is not heard here
            input.ok_down = false;
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_UP:
            if (e->gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) {
                input.ok_down = false;
            }
            break;
        case SDL_EVENT_AUDIO_DEVICE_ADDED: // such as the television, when the game was already open
            audio_plugged();
            break;
        case SDL_EVENT_GAMEPAD_ADDED:
            SDL_OpenGamepad(e->gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            input.ok_down = false;
            input.pad = input.pad == (int)e->gdevice.which ? 0 : input.pad;
            *hold_of((int)e->gdevice.which) = (Hold){0}; // if it was held, it does not go on for ever
            SDL_CloseGamepad(SDL_GetGamepadFromID(e->gdevice.which));
            if (game->on_pad_removed) {
                game->on_pad_removed((int)e->gdevice.which);
            }
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            on_button((int)e->gbutton.which, e->gbutton.button);
            SDL_HideCursor();
            break;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            on_axis(&e->gaxis);
            break;
        default:
            break;
    }
    return true;
}

void input_before(void) {
    touch_time(&touch_pad, input.dt);
    if (input.typing != SDL_TextInputActive(main_window)) { // on a telephone, this is what brings the keyboard out
        input.typing ? SDL_StartTextInput(main_window) : SDL_StopTextInput(main_window);
    }
    if (finger_gone) { // nothing is left under it, so nothing is left lit up
        finger_gone = false;
        input.mouse = (Vec2){-999, -999};
    }
}

static char pending[16][64]; ///< what input_act() has asked for
static int pending_count; ///< how many

/** @brief Does one thing of a script in the next picture. What is wrong with it, or NULL. */
const char *input_act(const char *what) {
    static const char *const KNOWN[] = {"ok", "let_go", "back", "pause", "left", "right", "up", "down", "erase",
        "move=", "click=", "grab=", "stick", "type=", "language=", "setting=", "control=", "drop=", "with="};
    bool known = false;
    for (size_t i = 0; i < SDL_arraysize(KNOWN); i++) {
        size_t n = strlen(KNOWN[i]);
        bool begins = KNOWN[i][n - 1] == '=' || !strcmp(KNOWN[i], "stick");
        known = known || (begins ? !strncmp(what, KNOWN[i], n) : !strcmp(what, KNOWN[i]));
    }
    if (!known) {
        return "nobody can do that: see the options of --keys in the guide";
    }
    if (strlen(what) >= sizeof pending[0]) {
        return "that is too long for a single picture: say it in several";
    }
    if (pending_count == (int)SDL_arraysize(pending)) {
        return "too many things in a single picture: let a step go by";
    }
    SDL_strlcpy(pending[pending_count++], what, sizeof pending[0]);
    return NULL;
}

/**
 * @brief One thing of a test: ok, let_go, back, pause, left, right, up, down, move=X=Y, click=X=Y, grab=X=Y, stickN=X=Y, type=TEXT, erase, language=CODE, setting=NAME=VALUE, control=NAME, which goes on until drop=NAME; drop=ok lets go only of ok.
 * @param what it, which goes on until a comma
 * @param n how many letters
 */
static void act(const char *what, size_t n) {
    static const struct {
        const char *name;
        int x, y;
    } WAY[] = {{"left", -1, 0}, {"right", 1, 0}, {"up", 0, -1}, {"down", 0, 1}};

    float x = 0, y = 0;
    const char *at = memchr(what, '=', n);
    if (at) {
        char *e;
        x = strtof(at + 1, &e);
        y = *e == '=' ? strtof(e + 1, NULL) : 0;
        x = isfinite(x) ? x : 0;
        y = isfinite(y) ? y : 0;
    }
    if (n == 2 && !strncmp(what, "ok", 2)) {
        input.ok = input.ok_down = true; // as if it were held, until let_go
        controls_ok(true);
    } else if (n == 6 && !strncmp(what, "let_go", 6)) {
        controls_let_go(); // what was held with control= as well
        input.mouse_up = input.mouse_up || input.mouse_down;
        input.mouse_down = false;
        input.ok_down = false;
    } else if (n == 4 && !strncmp(what, "back", 4)) {
        input.back = true;
    } else if (n == 5 && !strncmp(what, "pause", 5)) {
        input.pause = true;
    } else if (n > 8 && !strncmp(what, "control=", 8)) {
        char name[40];
        SDL_strlcpy(name, what + 8, SDL_min(n - 8 + 1, sizeof name));
        control_act(name, true);
    } else if (n > 5 && !strncmp(what, "drop=", 5)) {
        char name[40];
        SDL_strlcpy(name, what + 5, SDL_min(n - 5 + 1, sizeof name));
        if (!strcmp(name, "ok")) {
            controls_ok(false);
            input.ok_down = false;
        }
        control_act(name, false);
    } else if (n > 5 && !strncmp(what, "type=", 5)) {
        char text[sizeof input.typed];
        SDL_strlcpy(text, what + 5, SDL_min(n - 5 + 1, sizeof text));
        size_t there = strlen(input.typed);
        SDL_utf8strlcpy(input.typed + there, text, sizeof input.typed - there);
    } else if (n == 5 && !strncmp(what, "erase", 5)) {
        erase_one();
    } else if (n > 5 && !strncmp(what, "with=", 5)) {
        static const char *const NAMES[WITH_COUNT] = {
            "keyboard", "xbox", "playstation", "nintendo", "gamepad", "fingers"};
        for (int i = 0; i < WITH_COUNT; i++) {
            prompts_forced = strlen(NAMES[i]) == n - 5 && !strncmp(what + 5, NAMES[i], n - 5) ? i : prompts_forced;
        }
    } else if (n > 9 && !strncmp(what, "language=", 9)) {
        int lang = 0;
        while (lang < LANG_COUNT &&
               (strlen(language_code(lang)) != n - 9 || strncmp(what + 9, language_code(lang), n - 9))) {
            lang++;
        }
        if (language_there(lang)) {
            language_set(lang);
        } else {
            SDL_Log("the game is not in that language: it has those of assets/lang");
        }
    } else if (n > 8 && !strncmp(what, "setting=", 8)) { // setting=calm=1
        char name[40];
        const char *value = memchr(what + 8, '=', n - 8);
        SDL_strlcpy(name, what + 8, SDL_min((value ? (size_t)(value - what) : n) - 8 + 1, sizeof name));
        if (!value || !settings_change(name, SDL_atoi(value + 1))) {
            SDL_Log("there is no setting called %s, or its value is missing", name);
        } else {
            settings_apply();
            if (input_by_person) {
                window_apply();
            }
        }
    } else if (at && !strncmp(what, "stick", 5)) {
        test_stick[SDL_atoi(what + 5) & 15] = (Vec2){x, y};
    } else if (at && (!strncmp(what, "move=", 5) || !strncmp(what, "click=", 6))) {
        input.mouse = (Vec2){x, y};
        input.mouse_moved = true;
        if (*what == 'c') {
            input.click = input.mouse_up = true;
        }
    } else if (at && !strncmp(what, "grab=", 5)) { // held until let_go: to carry things, or to move a slider
        input.mouse = (Vec2){x, y};
        input.mouse_moved = input.click = input.mouse_down = true;
    }
    for (size_t i = 0; i < SDL_arraysize(WAY); i++) {
        if (strlen(WAY[i].name) == n && !strncmp(what, WAY[i].name, n)) {
            step(0, WAY[i].x, WAY[i].y);
        }
    }
}

/** @brief Does what input_act() has asked for. */
void input_pending(void) {
    for (int i = 0; i < pending_count; i++) {
        act(pending[i], strlen(pending[i]));
    }
    pending_count = 0;
}

void input_script(const char *s, float t0, float t1) {
    while (s && *s) {
        char *e;
        float t = strtof(s, &e);
        if (*e != ':') {
            return;
        }
        const char *what = e + 1, *next = strchr(what, ',');
        if (t >= t0 && t < t1) {
            act(what, next ? (size_t)(next - what) : strlen(what));
        }
        s = next ? next + 1 : NULL;
    }
}
