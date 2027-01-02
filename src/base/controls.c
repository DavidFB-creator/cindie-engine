/**
 * @file controls.c
 * @brief What the player can do, and with which key or button.
 */
#include "base/controls.h"
#include "base/settings.h"
#include <string.h>

/** Those for moving, which go before those of the game. */
#define MOVES 4
/** How far a trigger has to go to count, of 32767. */
#define TRIGGER 12000

/** @brief How each one is now. */
typedef struct {
    int key; ///< the key of now
    int button; ///< the button of now
    char key_name[40]; ///< how each of them is kept in the settings
    char button_name[40]; ///< the same
    bool key_down; ///< it is held with the keyboard or the mouse
    Uint16 held_by; ///< and with which gamepads: a bit for each one, in the order of pads
    bool by_button; ///< it has been pressed with a gamepad in this picture, though it may have been let go already
    bool pressed; ///< it has just been pressed
    bool on; ///< for those that hold, when it is only pressed once
} State;

/** Those for moving, in the order of CONTROL_UP and the others. */
static const Control MOVE[MOVES] = {{"move_up", SDL_SCANCODE_W, -1}, {"move_down", SDL_SCANCODE_S, -1},
    {"move_left", SDL_SCANCODE_A, -1}, {"move_right", SDL_SCANCODE_D, -1}};
static const Control *of_game; ///< those of the game
static int count; ///< how many of them
static State states[MOVES + CONTROLS_MOST]; ///< all: first, those for moving
/** The most gamepads that are told apart. */
#define PADS 16

/** @brief A gamepad. Its triggers are not buttons, but have to look like them. */
typedef struct {
    SDL_JoystickID id; ///< which one it is
    bool used; ///< there is one in this place
    bool pulled[2]; ///< each trigger, if it is pulled
} Pad;

static Pad pads[PADS]; ///< those that have been used
static bool
    back_by_key; ///< the key for going back has been pressed in this picture: it goes back, whatever the gamepad does
static bool *going_back; ///< input.back, which is of a folder that is over this one
static int waits = -1; ///< the one that is being chosen, in states, or -1
static bool waits_button; ///< and it is its button

/** @brief What one of them is, by its place in states. */
static const Control *control_at(int i) {
    return i < MOVES ? &MOVE[i] : &of_game[i - MOVES];
}

/** @brief The state of one of them, or NULL if it does not exist. */
static State *state_of(int which) {
    return which >= -MOVES && which < count ? &states[which + MOVES] : NULL;
}

/** @brief What the game has. */
void controls_setup(const Control *controls, int how_many) {
    of_game = controls;
    count = SDL_clamp(how_many, 0, CONTROLS_MOST);
    for (int i = 0; i < MOVES + count; i++) {
        State *s = &states[i];
        const Control *c = control_at(i);
        *s = (State){.key = c->key, .button = c->button};
        SDL_snprintf(s->key_name, sizeof s->key_name, "key.%s", c->name);
        SDL_snprintf(s->button_name, sizeof s->button_name, "button.%s", c->name);
        settings_add(s->key_name, &s->key, 0, CONTROL_MOUSE_RIGHT);
        if (i >= MOVES) {
            settings_add(s->button_name, &s->button, -1, CONTROL_TRIGGER_RIGHT);
        }
    }
}

/** @brief Where it is said that the player goes back. */
void controls_back(bool *back) {
    going_back = back;
}

/** @brief How many the game has. */
int controls_count(void) {
    return count;
}

/** @brief The name of one of them. */
const char *control_name(int which) {
    return state_of(which) ? control_at(which + MOVES)->name : "";
}

/** @brief Which one is called like this. */
int control_find(const char *name, size_t length) {
    for (int i = -MOVES; i < count; i++) {
        if (strlen(control_name(i)) == length && !strncmp(control_name(i), name, length)) {
            return i;
        }
    }
    return CONTROLS_MOST;
}

/** @brief Its key. */
int control_key(int which) {
    const State *s = state_of(which);
    return s ? s->key : 0;
}

/** @brief Its button. */
int control_button(int which) {
    const State *s = state_of(which);
    return s ? s->button : -1;
}

/** @brief What its key says. */
const char *control_says(int which) {
    int key = control_key(which);
    if (key >= CONTROL_MOUSE_LEFT) {
        return ""; // the mouse is drawn
    }
    const char *says = SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)key, SDL_KMOD_NONE, false));
    return *says ? says : SDL_GetScancodeName((SDL_Scancode)key);
}

/** @brief The key or the button, in words. */
const char *control_reads(int which, bool of_gamepad) {
    static const char *const MOUSE[] = {"Mouse 1", "Mouse 3", "Mouse 2"};
    int key = control_key(which), button = control_button(which);
    if (!of_gamepad) {
        return key >= CONTROL_MOUSE_LEFT ? MOUSE[SDL_min(key - CONTROL_MOUSE_LEFT, 2)] : control_says(which);
    }
    if (button >= CONTROL_TRIGGER_LEFT) {
        return button == CONTROL_TRIGGER_LEFT ? "lefttrigger" : "righttrigger";
    }
    const char *says = SDL_GetGamepadStringForButton((SDL_GamepadButton)button);
    return says ? says : "";
}

/** @brief The button for going back has been given to something of the game, which has just asked for it: it does not go back as well. */
static void keep_back(const State *s) {
    if (s && (s->by_button || s->held_by) && !back_by_key && s->button == SDL_GAMEPAD_BUTTON_EAST && going_back) {
        *going_back = false;
    }
}

/** @brief It has just been pressed. */
bool control_pressed(int which) {
    const State *s = state_of(which);
    keep_back(s);
    return s && s->pressed;
}

/** @brief It is held. */
bool control_down(int which) {
    const State *s = state_of(which);
    if (!s) {
        return false;
    }
    keep_back(s);
    return settings.press_once && control_at(which + MOVES)->holds ? s->on : s->key_down || s->held_by;
}

/** @brief The next one that is pressed will be of this one. */
void control_change(int which, bool of_gamepad) {
    waits = state_of(which) ? which + MOVES : -1;
    waits_button = of_gamepad;
}

/** @brief Is one of them being chosen? */
bool control_waits(int *which, bool *of_gamepad) {
    *which = waits - MOVES;
    *of_gamepad = waits_button;
    return waits >= 0;
}

/** @brief All of them as the first time. */
void controls_reset(void) {
    for (int i = 0; i < MOVES + count; i++) {
        states[i].key = control_at(i)->key;
        states[i].button = control_at(i)->button;
    }
    controls_let_go(); // what was held was with another key, whose release nobody would be waiting for
    waits = -1;
    settings_save();
}

/** @brief One has been chosen. If another one had it, it takes the one that this one leaves: none is ever left without. */
static void choose(int code) {
    int *mine = waits_button ? &states[waits].button : &states[waits].key;
    for (int i = 0; i < MOVES + count; i++) {
        int *other = waits_button ? &states[i].button : &states[i].key;
        if (*other == code) {
            *other = *mine;
        }
    }
    *mine = code;
    controls_let_go();
    waits = -1;
    settings_save();
}

/** @brief The place of a gamepad in pads. */
static int place_of(SDL_JoystickID id) {
    int free_one = PADS - 1;
    for (int i = PADS - 1; i >= 0; i--) {
        if (pads[i].used && pads[i].id == id) {
            return i;
        }
        free_one = pads[i].used ? free_one : i;
    }
    pads[free_one] = (Pad){.id = id, .used = true};
    return free_one;
}

/** @brief A gamepad has gone: nothing is held with it, but what is held with the others goes on. */
static void pad_goes(SDL_JoystickID id) {
    int place = place_of(id);
    pads[place] = (Pad){0};
    for (int i = 0; i < MOVES + count; i++) {
        State *s = &states[i];
        s->on = s->on && (s->held_by & ~(1 << place) || !(s->held_by >> place & 1));
        s->held_by &= (Uint16) ~(1 << place);
    }
}

/** @brief A key goes down or up, or a button of a gamepad, which is said by its place in pads: -1 if it is not of any. */
static void feel(int code, int place, bool down) {
    bool of_gamepad = place >= 0;
    for (int i = 0; i < MOVES + count; i++) {
        State *s = &states[i];
        if ((of_gamepad ? s->button : s->key) != code) {
            continue;
        }
        Uint16 bit = of_gamepad ? (Uint16)(1 << place) : 0;
        if (down && !(of_gamepad ? (s->held_by & bit) != 0 : s->key_down)) {
            s->pressed = true;
            s->by_button = s->by_button || of_gamepad;
            s->on = settings.press_once && !s->on; // if not, it would already be on when that is chosen
        }
        if (of_gamepad) {
            s->held_by = (Uint16)(down ? s->held_by | bit : s->held_by & ~bit);
        } else {
            s->key_down = down;
        }
    }
}

/** @brief A key or a button that has been used: to choose it, if somebody is doing that. True if it was for that. */
static bool use(int code, int place, bool down) {
    bool of_gamepad = place >= 0;
    if (waits >= 0 && down) {
        bool other_way =
            waits_button && code == CONTROL_MOUSE_LEFT; // with the mouse, elsewhere: they have thought better of it
        if (of_gamepad ? code == SDL_GAMEPAD_BUTTON_START : code == SDL_SCANCODE_ESCAPE || other_way) {
            waits = -1;
            return true;
        }
        if (of_gamepad == waits_button) {
            choose(code);
            return true;
        }
        return !of_gamepad; // a key does nothing else while a button is waited for
    }
    feel(code, place, down);
    return false;
}

/** @brief Something has happened. */
bool controls_event(const SDL_Event *e, bool typing) {
    switch (e->type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            back_by_key = back_by_key || (e->key.down && (e->key.key == SDLK_ESCAPE || e->key.key == SDLK_AC_BACK));
            return !e->key.repeat && (!typing || !e->key.down) && use((int)e->key.scancode, -1, e->key.down);
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            return e->button.which != SDL_TOUCH_MOUSEID && e->button.button <= 3 &&
                   use(CONTROL_MOUSE_LEFT + e->button.button - 1, -1, e->button.down);
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP:
            return use(e->gbutton.button, place_of(e->gbutton.which), e->gbutton.down);
        case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
            int side = e->gaxis.axis - SDL_GAMEPAD_AXIS_LEFT_TRIGGER;
            if (side < 0 || side > 1) {
                return false;
            }
            int place = place_of(e->gaxis.which);
            bool *pulled = &pads[place].pulled[side];
            if (*pulled == (e->gaxis.value > TRIGGER)) {
                return false;
            }
            *pulled = !*pulled;
            return use(CONTROL_TRIGGER_LEFT + side, place, *pulled);
        }
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            controls_let_go();
            return false;
        case SDL_EVENT_GAMEPAD_REMOVED:
            pad_goes(e->gdevice.which);
            return false;
        default:
            return false;
    }
}

/** @brief Nothing has just been pressed. */
void controls_clear(void) {
    for (int i = 0; i < MOVES + count; i++) {
        states[i].pressed = states[i].by_button = false;
    }
    back_by_key = false;
}

/** @brief Nothing is held. */
void controls_let_go(void) {
    for (int i = 0; i < MOVES + count; i++) {
        states[i].key_down = states[i].on = false;
        states[i].held_by = 0;
    }
}

/** @brief The main button, when there is only one, such as for the fingers. */
void controls_ok(bool down) {
    for (int i = 0; i < count; i++) {
        if (of_game[i].button == SDL_GAMEPAD_BUTTON_SOUTH) {
            control_act(of_game[i].name, down);
            return;
        }
    }
    if (count) {
        control_act(of_game[0].name, down);
    }
}

/** @brief Does one of them, in a test. */
bool control_act(const char *name, bool down) {
    int which = control_find(name, strlen(name));
    if (which == CONTROLS_MOST) {
        return false;
    }
    State *s = &states[which + MOVES];
    s->pressed = s->pressed || (down && !s->key_down);
    s->on = down && !s->key_down ? settings.press_once && !s->on : s->on;
    s->key_down = down;
    return true;
}
