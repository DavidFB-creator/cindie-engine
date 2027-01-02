/**
 * @file prompts.c
 * @brief The buttons, drawn.
 */
#include "draw/prompts.h"
#include "base/controls.h"
#include "base/settings.h"
#include "draw/ui.h"

/** The body of all of them: dark, so that its symbol is seen whatever is behind. */
#define BODY color_hex(0x22252F)
/** Its symbol, when it has no colour of its own. */
#define SIGN color_hex(0xF4F6FC)

int prompts_forced = -1;
float (*prompts_own)(Prompt what, PromptWith with, const char *key, bool draws);
static bool only_measures; ///< nothing is drawn: it is only wanted how wide it is

/** @brief What kind of gamepad it is. */
static PromptWith kind_of(SDL_GamepadType type) {
    switch (type) {
        case SDL_GAMEPAD_TYPE_XBOX360:
        case SDL_GAMEPAD_TYPE_XBOXONE:
        case SDL_GAMEPAD_TYPE_STEAM:
            return WITH_XBOX;
        case SDL_GAMEPAD_TYPE_PS3:
        case SDL_GAMEPAD_TYPE_PS4:
        case SDL_GAMEPAD_TYPE_PS5:
            return WITH_PLAYSTATION;
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
            return WITH_NINTENDO;
        default:
            return WITH_GAMEPAD;
    }
}

/** @brief What they are playing with now. */
PromptWith prompts_with(void) {
    if (prompts_forced >= 0 && prompts_forced < WITH_COUNT) {
        return (PromptWith)prompts_forced;
    }
    SDL_Gamepad *pad = input.pad ? SDL_GetGamepadFromID((SDL_JoystickID)input.pad) : NULL;
    if (pad) {
        return kind_of(SDL_GetGamepadType(pad));
    }
    return input.using_finger ? WITH_FINGERS : WITH_KEYBOARD;
}

// ---------- the pieces. All of them are drawn in a square with sides of 1, with its middle at 0, 0

/** @brief An arrow head that points somewhere, in radians. */
static void arrow(float x, float y, float size, float turn, Color c) {
    float a = SDL_cosf(turn) * size, b = SDL_sinf(turn) * size;
    draw_round_polygon((Vec2[]){{x + a, y + b}, {x - a * .5f - b * .8f, y - b * .5f + a * .8f},
                           {x - a * .5f + b * .8f, y - b * .5f - a * .8f}},
        3, size * .3f, c);
}

/** @brief Something written, with its middle at a place. Letters are made for their size, so they are not asked for so small. */
static void letters(float x, float y, float size, Color c, const char *says) {
    const float times = 100;
    transform_push();
    transform_move(x, y);
    transform_scale(1 / times, 1 / times);
    text_draw(FONT_BOLD, size * times, 0, 0, 0, ALIGN_CENTER, c, says);
    transform_pop();
}

/** @brief A key, as wide as it is asked for. */
static void key_cap(float x, float y, float w, float h, Color around) {
    draw_rect(x - w / 2 - .035f, y - h / 2 - .035f, w + .07f, h + .07f, .2f * h + .035f, around);
    draw_rect(x - w / 2, y - h / 2, w, h, .2f * h, BODY);
    draw_rect(x - w / 2 + .05f, y - h / 2 + .03f, w - .1f, h - .16f, .16f * h, color_mix(BODY, SIGN, .16f));
}

/** @brief A key with something written. How wide it is. */
static float key_with(const char *says, Color around) {
    float w = SDL_max(text_width(FONT_BOLD, 44, 0, says) / 100 + .42f, .92f);
    if (!only_measures) {
        key_cap(w / 2, 0, w, .92f, around);
        letters(w / 2, -.045f, .44f, SIGN, says);
    }
    return w;
}

/** @brief A round button. */
static void round_button(Color around) {
    draw_circle(.5f, 0, .5f, around);
    draw_circle(.5f, 0, .455f, BODY);
}

/** @brief The symbol of one of the four buttons, as the gamepad has it written. */
static void draw_label(SDL_GamepadButtonLabel label) {
    static const struct {
        const char *letter;
        Uint32 color;
    } LETTERS[] = {[SDL_GAMEPAD_BUTTON_LABEL_A] = {"A", 0x7ED957},
        [SDL_GAMEPAD_BUTTON_LABEL_B] = {"B", 0xFF6B5E},
        [SDL_GAMEPAD_BUTTON_LABEL_X] = {"X", 0x5AA9FF},
        [SDL_GAMEPAD_BUTTON_LABEL_Y] = {"Y", 0xFFCF40}};

    const float r = .21f, thick = .085f;
    if (label == SDL_GAMEPAD_BUTTON_LABEL_CROSS) {
        draw_line(.5f - r, -r, .5f + r, r, thick, color_hex(0x8FB4FF));
        draw_line(.5f + r, -r, .5f - r, r, thick, color_hex(0x8FB4FF));
    } else if (label == SDL_GAMEPAD_BUTTON_LABEL_CIRCLE) {
        draw_ring(.5f, 0, r * 1.12f, thick, color_hex(0xFF7A7A));
    } else if (label == SDL_GAMEPAD_BUTTON_LABEL_SQUARE) {
        draw_stroke((Vec2[]){{.5f - r, -r}, {.5f + r, -r}, {.5f + r, r}, {.5f - r, r}, {.5f - r, -r}}, 5, thick,
            color_hex(0xF29BD4));
    } else if (label == SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE) {
        draw_stroke(
            (Vec2[]){{.5f, -r * 1.25f}, {.5f + r * 1.15f, r * .75f}, {.5f - r * 1.15f, r * .75f}, {.5f, -r * 1.25f}}, 4,
            thick, color_hex(0x5FD9B8));
    } else if (label > SDL_GAMEPAD_BUTTON_LABEL_UNKNOWN && label <= SDL_GAMEPAD_BUTTON_LABEL_Y) {
        Color c = prompts_with() == WITH_XBOX ? color_hex(LETTERS[label].color) : SIGN;
        letters(.5f, 0, .56f, c, LETTERS[label].letter);
    }
}

/** @brief One of the four buttons of a gamepad: below, on the right, on the left or at the top. */
static float face_button(SDL_GamepadButton button, Color around) {
    static const SDL_GamepadType TYPES[WITH_COUNT] = {[WITH_XBOX] = SDL_GAMEPAD_TYPE_XBOXONE,
        [WITH_PLAYSTATION] = SDL_GAMEPAD_TYPE_PS5,
        [WITH_NINTENDO] = SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO};
    if (only_measures) {
        return 1;
    }
    round_button(around);
    PromptWith with = prompts_with();
    if (with != WITH_GAMEPAD) {
        draw_label(SDL_GetGamepadButtonLabelForType(TYPES[with], button));
        return 1;
    }
    static const Vec2 PLACES[4] = {[SDL_GAMEPAD_BUTTON_SOUTH] = {0, .22f},
        [SDL_GAMEPAD_BUTTON_EAST] = {.22f, 0},
        [SDL_GAMEPAD_BUTTON_WEST] = {-.22f, 0},
        [SDL_GAMEPAD_BUTTON_NORTH] = {0, -.22f}};
    for (int i = 0; i < 4; i++) {
        bool me = i == (int)button;
        draw_circle(.5f + PLACES[i].x, PLACES[i].y, me ? .125f : .075f, me ? SIGN : color_fade(SIGN, .38f));
    }
    return 1;
}

/** How big the base of a stick is, and what is on it, where the thumb goes. */
#define BASE .47f
/** The same. */
#define CAP .3f

/** @brief How far something that shows a movement has gone now, from -1 to 1. Quiet, it is in the middle. */
static float sways(void) {
    return settings.calm ? 0 : SDL_sinf(input.time * 4.5f);
}

/** @brief The base of a stick, and its cap where it is now, with the letter of its side. */
static void draw_stick(Vec2 at, Vec2 moved, float size, const char *says, Color around) {
    float base = BASE * size, cap = CAP * size;
    draw_circle(at.x, at.y, base, around);
    draw_circle(at.x, at.y, base - .045f, BODY);
    draw_circle(at.x + moved.x, at.y + moved.y + .04f, cap, color_mix(BODY, SIGN, .3f));
    draw_circle(at.x + moved.x, at.y + moved.y, cap, SIGN);
    letters(at.x + moved.x, at.y + moved.y, (says[1] ? .3f : .42f) * size, BODY, says);
}

/** @brief A stick that has to be moved: it goes where it has to, and the arrows are outside, where the thumb does not hide them. */
static float stick(bool right_one, bool left, bool right, bool up, bool down, Color around) {
    const float w = left || right ? 1.3f : .98f;
    if (only_measures) {
        return w;
    }
    const bool goes[4] = {right, down, left, up};
    bool all = left && right && up && down;
    float far = .1f * sways();
    Vec2 moved = left && right ? (Vec2){far, 0} : (Vec2){0, (up ? -1.f : 1.f) * SDL_fabsf(far)};
    if (all) { // round and round
        moved = settings.calm ? (Vec2){0, 0}
                              : (Vec2){.085f * SDL_cosf(input.time * 4.5f), .085f * SDL_sinf(input.time * 4.5f)};
    }
    draw_stick((Vec2){w / 2, 0}, moved, all ? .9f : 1, right_one ? "R" : "L", around);
    for (int i = 0; i < 4; i++) {
        if (goes[i]) {
            float turn = (float)i * PI / 2, out = all ? .53f : .575f;
            arrow(w / 2 + SDL_cosf(turn) * out, SDL_sinf(turn) * out, .085f, turn, around);
        }
    }
    return w;
}

/** @brief A stick that has to be pushed in: something presses it from above, and it sinks. */
static float push_stick(bool right_one, Color around) {
    const float w = .98f;
    if (!only_measures) {
        static const char *const SAYS[2][2] = {{"L", "R"}, {"L3", "R3"}};
        float down = settings.calm ? .5f : .5f + .5f * sways();
        draw_stick((Vec2){w / 2, .13f}, (Vec2){0, .03f * down}, .92f - .04f * down,
            SAYS[prompts_with() == WITH_PLAYSTATION][right_one], around);
        float y = -.5f + .1f * down;
        draw_line(w / 2, y - .08f, w / 2, y + .04f, .13f, around);
        arrow(w / 2, y + .11f, .15f, PI / 2, around);
    }
    return w;
}

/** @brief The cross. */
static float dpad(Color around) {
    if (!only_measures) {
        for (int pass = 0; pass < 2; pass++) {
            float grow = pass ? 0 : .045f, a = .43f + grow, b = .15f + grow;
            Color c = pass ? BODY : around;
            draw_rect(.5f - a, -b, 2 * a, 2 * b, .06f + grow, c);
            draw_rect(.5f - b, -a, 2 * b, 2 * a, .06f + grow, c);
        }
        for (int i = 0; i < 4; i++) {
            float turn = (float)i * PI / 2;
            arrow(.5f + SDL_cosf(turn) * .29f, SDL_sinf(turn) * .29f, .075f, turn, SIGN);
        }
    }
    return 1;
}

/** @brief The arrows of the keyboard: only those that are used, each one where it is. */
static float arrow_keys(bool left, bool right, bool up, bool down, Color around) {
    const float k = left && right && !up ? .8f : .47f, gap = .06f;
    bool all = up && down && left && right;
    float w = all ? 3 * k + 2 * gap : left && right ? 2 * k + gap : .92f;
    if (only_measures) {
        return w;
    }
    if (all) {
        const struct {
            float x, y, turn;
        } KEYS[4] = {{w / 2, -(k + gap) / 2, -PI / 2}, {k / 2, (k + gap) / 2, PI}, {w / 2, (k + gap) / 2, PI / 2},
            {w - k / 2, (k + gap) / 2, 0}};

        for (int i = 0; i < 4; i++) {
            key_cap(KEYS[i].x, KEYS[i].y, k, k, around);
            arrow(KEYS[i].x, KEYS[i].y - .02f, .09f, KEYS[i].turn, SIGN);
        }
    } else if (left && right) {
        for (int i = 0; i < 2; i++) {
            float x = i ? w - k / 2 : k / 2;
            key_cap(x, 0, k, k, around);
            arrow(x, -.035f, .15f, i ? 0 : PI, SIGN);
        }
    } else {
        key_cap(w / 2, 0, .92f, .92f, around);
        arrow(w / 2, -.045f, .17f, up ? -PI / 2 : PI / 2, SIGN);
    }
    return w;
}

/** @brief The long key at the bottom, with the mark that it has in all languages. */
static float space_key(Color around) {
    const float w = 1.7f;
    if (!only_measures) {
        key_cap(w / 2, 0, w, .92f, around);
        draw_stroke((Vec2[]){{w / 2 - .36f, -.06f}, {w / 2 - .36f, .1f}, {w / 2 + .36f, .1f}, {w / 2 + .36f, -.06f}}, 4,
            .08f, SIGN);
    }
    return w;
}

/** @brief The mouse: to press its left button, or to move it. */
static float mouse(bool moves, Color around) {
    const float w = moves ? 1.1f : .73f;
    if (only_measures) {
        return w;
    }
    float x = w / 2 + (moves ? .05f * sways() : 0), high = moves ? .36f : .5f, wide = high * .7f;
    draw_rect(x - wide, -high, 2 * wide, 2 * high, wide, around);
    draw_rect(x - wide + .04f, -high + .04f, 2 * wide - .08f, 2 * high - .08f, wide - .04f, BODY);
    if (moves) {
        draw_line(x, -high * .5f, x, -high * .2f, .06f, SIGN); // its wheel
        arrow(.07f, 0, .075f, PI, around);
        arrow(w - .07f, 0, .075f, 0, around);
    } else {
        draw_round_polygon(
            (Vec2[]){{x - .195f, -.2f}, {x - .195f, -.12f}, {x - .065f, -.12f}, {x - .065f, -.34f}}, 4, .1f, SIGN);
        draw_line(x, -.42f, x, -.05f, .035f, around);
        draw_line(x - .31f, -.05f, x + .31f, -.05f, .035f, around);
    }
    return w;
}

/** @brief A finger that touches, or that is dragged. */
static float finger(bool drags, Color around) {
    if (!only_measures) {
        round_button(around);
        draw_ring(.5f, -.1f, .2f, .05f, color_fade(SIGN, .6f));
        draw_line(.5f, -.08f, .5f, .2f, .15f, SIGN);
        draw_round_polygon((Vec2[]){{.44f, .16f}, {.63f, .2f}, {.6f, .34f}, {.46f, .34f}}, 4, .1f, SIGN);
        draw_line(.38f, .19f, .46f, .31f, .1f, SIGN);
        if (drags) {
            arrow(.17f, -.1f, .075f, PI, SIGN);
            arrow(.83f, -.1f, .075f, 0, SIGN);
        }
    }
    return 1;
}

/** @brief One of the upper buttons, wide and low, or of the triggers that are under them, high and with a slope. */
static float upper_button(bool trigger, bool right, Color around) {
    static const char *const SAYS[WITH_COUNT][2][2] = {[WITH_XBOX] = {{"LB", "RB"}, {"LT", "RT"}},
        [WITH_PLAYSTATION] = {{"L1", "R1"}, {"L2", "R2"}},
        [WITH_NINTENDO] = {{"L", "R"}, {"ZL", "ZR"}},
        [WITH_GAMEPAD] = {{"L1", "R1"}, {"L2", "R2"}}};
    const float w = trigger ? 1 : 1.2f;
    if (only_measures) {
        return w;
    }
    const char *says = SAYS[prompts_with()][trigger][right];
    if (trigger) {
        for (int pass = 0; pass < 2; pass++) {
            float r = pass ? .1f : .145f;
            Vec2 shape[4] = {{.3f, -.36f}, {.84f, -.36f}, {.84f, .36f}, {.16f, .36f}};
            for (int i = 0; i < 4; i++) {
                shape[i].x = right ? 1 - shape[i].x : shape[i].x;
            }
            draw_round_polygon(shape, 4, 2 * r, pass ? BODY : around);
        }
        letters(right ? .48f : .52f, .06f, .36f, SIGN, says);
    } else {
        draw_rect(-.02f, -.33f, w + .04f, .66f, .27f, around);
        draw_rect(.025f, -.285f, w - .05f, .57f, .23f, BODY);
        letters(w / 2, 0, .38f, SIGN, says);
    }
    return w;
}

/** @brief The button in the middle that stops the game. */
static float menu_button(Color around) {
    if (!only_measures) {
        round_button(around);
        for (int i = -1; i <= 1; i++) {
            draw_line(.33f, .14f * (float)i, .67f, .14f * (float)i, .065f, SIGN);
        }
    }
    return 1;
}

/** @brief One that is a key of the game with the keyboard. If the game has not said which, there is one that is usual. */
static float game_key(const char *key, Prompt what, Color around) {
    static const char *const USUAL[PROMPT_COUNT] = {[PROMPT_BACK] = "Esc",
        [PROMPT_PAUSE] = "Esc",
        [PROMPT_LEFT] = "X",
        [PROMPT_TOP] = "C",
        [PROMPT_SHOULDER_LEFT] = "Q",
        [PROMPT_SHOULDER_RIGHT] = "E",
        [PROMPT_PUSH_LEFT] = "Shift",
        [PROMPT_PUSH_RIGHT] = "F",
        [PROMPT_TRIGGER_LEFT] = "Z",
        [PROMPT_TRIGGER_RIGHT] = "X"};
    return key_with(key ? key : USUAL[what] ? USUAL[what] : "?", around);
}

/** @brief With the keyboard and the mouse. */
static float draw_with_keys(Prompt what, const char *key, Color around) {
    switch (what) {
        case PROMPT_MOVE:
        case PROMPT_DPAD:
            return arrow_keys(true, true, true, true, around);
        case PROMPT_ACROSS:
            return arrow_keys(true, true, false, false, around);
        case PROMPT_UP:
        case PROMPT_DOWN:
            return arrow_keys(false, false, what == PROMPT_UP, what == PROMPT_DOWN, around);
        case PROMPT_OK:
            return space_key(around);
        case PROMPT_CLICK:
        case PROMPT_AIM:
            return mouse(what == PROMPT_AIM, around);
        default:
            return game_key(key, what, around);
    }
}

/** @brief With a gamepad, of any brand. */
static float draw_with_pad(Prompt what, Color around) {
    switch (what) {
        case PROMPT_MOVE:
        case PROMPT_AIM:
            return stick(what == PROMPT_AIM, true, true, true, true, around);
        case PROMPT_ACROSS:
            return stick(false, true, true, false, false, around);
        case PROMPT_UP:
        case PROMPT_DOWN:
            return stick(false, false, false, what == PROMPT_UP, what == PROMPT_DOWN, around);
        case PROMPT_PUSH_LEFT:
        case PROMPT_PUSH_RIGHT:
            return push_stick(what == PROMPT_PUSH_RIGHT, around);
        case PROMPT_DPAD:
            return dpad(around);
        case PROMPT_BACK:
            return face_button(SDL_GAMEPAD_BUTTON_EAST, around);
        case PROMPT_LEFT:
            return face_button(SDL_GAMEPAD_BUTTON_WEST, around);
        case PROMPT_TOP:
            return face_button(SDL_GAMEPAD_BUTTON_NORTH, around);
        case PROMPT_PAUSE:
            return menu_button(around);
        case PROMPT_SHOULDER_LEFT:
        case PROMPT_SHOULDER_RIGHT:
            return upper_button(false, what == PROMPT_SHOULDER_RIGHT, around);
        case PROMPT_TRIGGER_LEFT:
        case PROMPT_TRIGGER_RIGHT:
            return upper_button(true, what == PROMPT_TRIGGER_RIGHT, around);
        default:
            return face_button(SDL_GAMEPAD_BUTTON_SOUTH, around);
    }
}

/** @brief Any of them, for what they are playing with. */
static float draw_any(Prompt what, const char *key, Color around) {
    PromptWith with = prompts_with();
    float own = prompts_own ? prompts_own(what, with, key, !only_measures) : 0;
    if (own > 0) {
        return own;
    }
    if (with == WITH_KEYBOARD) {
        return draw_with_keys(what, key, around);
    }
    if (with != WITH_FINGERS) {
        return draw_with_pad(what, around);
    }
    bool drags = what <= PROMPT_DOWN || what == PROMPT_AIM || what == PROMPT_DPAD;
    return what == PROMPT_PAUSE ? menu_button(around) : finger(drags, around);
}

/** @brief Draws one. While it is held it sinks, so that it is known that it has been noticed. */
float prompt_draw(Prompt what, const char *key, float x, float center_y, float size, Color around) {
    bool held = what == PROMPT_OK && input.ok_down && !only_measures;
    transform_push();
    transform_move(x, center_y);
    transform_scale(size, size);
    if (held) {
        only_measures = true;
        float middle = draw_any(what, key, around) / 2;
        only_measures = false;
        transform_move(middle, .03f);
        transform_scale(.9f, .9f);
        transform_move(-middle, 0);
    }
    float wide = draw_any(what, key, around) * size;
    transform_pop();
    return wide;
}

/** @brief Which of the drawings is a button of a gamepad; PROMPT_MOVE, which is not of any, if it has none. */
static Prompt prompt_of(int button) {
    static const Prompt OF[SDL_GAMEPAD_BUTTON_COUNT] = {[SDL_GAMEPAD_BUTTON_SOUTH] = PROMPT_OK,
        [SDL_GAMEPAD_BUTTON_EAST] = PROMPT_BACK,
        [SDL_GAMEPAD_BUTTON_WEST] = PROMPT_LEFT,
        [SDL_GAMEPAD_BUTTON_NORTH] = PROMPT_TOP,
        [SDL_GAMEPAD_BUTTON_BACK] = PROMPT_PAUSE,
        [SDL_GAMEPAD_BUTTON_START] = PROMPT_PAUSE,
        [SDL_GAMEPAD_BUTTON_LEFT_STICK] = PROMPT_PUSH_LEFT,
        [SDL_GAMEPAD_BUTTON_RIGHT_STICK] = PROMPT_PUSH_RIGHT,
        [SDL_GAMEPAD_BUTTON_LEFT_SHOULDER] = PROMPT_SHOULDER_LEFT,
        [SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER] = PROMPT_SHOULDER_RIGHT,
        [SDL_GAMEPAD_BUTTON_DPAD_UP] = PROMPT_DPAD,
        [SDL_GAMEPAD_BUTTON_DPAD_DOWN] = PROMPT_DPAD,
        [SDL_GAMEPAD_BUTTON_DPAD_LEFT] = PROMPT_DPAD,
        [SDL_GAMEPAD_BUTTON_DPAD_RIGHT] = PROMPT_DPAD};
    if (button >= CONTROL_TRIGGER_LEFT) {
        return button == CONTROL_TRIGGER_LEFT ? PROMPT_TRIGGER_LEFT : PROMPT_TRIGGER_RIGHT;
    }
    return button >= 0 && button < SDL_GAMEPAD_BUTTON_COUNT ? OF[button] : PROMPT_PAUSE;
}

/** @brief Draws the key or the button that something is done with now. */
float control_draw(int which, float x, float center_y, float size, Color around) {
    PromptWith with = prompts_with();
    if (with == WITH_FINGERS) {
        return prompt_draw(PROMPT_OK, NULL, x, center_y, size, around);
    }
    if (with != WITH_KEYBOARD) {
        Prompt what = prompt_of(control_button(which));
        if (what != PROMPT_MOVE) {
            return prompt_draw(what, NULL, x, center_y, size, around);
        }
        int before = prompts_forced; // such as a paddle: each gamepad has its own, and it is said by its name
        prompts_forced = WITH_KEYBOARD;
        float wide = prompt_draw(PROMPT_LEFT, control_reads(which, true), x, center_y, size, around);
        prompts_forced = before;
        return wide;
    }
    int key = control_key(which);
    if (key == SDL_SCANCODE_SPACE || key == CONTROL_MOUSE_LEFT) {
        return prompt_draw(key == SDL_SCANCODE_SPACE ? PROMPT_OK : PROMPT_CLICK, NULL, x, center_y, size, around);
    }
    const char *says = key == CONTROL_MOUSE_RIGHT    ? "Mouse 2"
                       : key == CONTROL_MOUSE_MIDDLE ? "Mouse 3"
                                                     : control_says(which);
    return prompt_draw(PROMPT_LEFT, says, x, center_y, size, around);
}

/** @brief Which one is written between braces, and what its key says. PROMPT_COUNT if it is none of them. */
static Prompt read_prompt(const char *text, size_t length, char *key, size_t room, int *control) {
    static const char *const NAMES[PROMPT_COUNT] = {"move", "across", "up", "down", "ok", "back", "x", "y", "pause",
        "l", "r", "click", "aim", "l3", "r3", "lt", "rt", "pad"};
    const char *bar = memchr(text, '|', length);
    size_t name = bar ? (size_t)(bar - text) : length;
    key[0] = 0;
    if (bar) {
        SDL_strlcpy(key, bar + 1, SDL_min(length - name, room));
    }
    for (int i = 0; i < PROMPT_COUNT; i++) {
        if (SDL_strlen(NAMES[i]) == name && !SDL_strncmp(NAMES[i], text, name)) {
            return (Prompt)i;
        }
    }
    *control = control_find(text, name);
    if (*control < 0) { // those for moving are drawn all together
        *control = CONTROLS_MOST;
    }
    return *control < CONTROLS_MOST ? PROMPT_OK : PROMPT_COUNT;
}

/** @brief Draws the button that is written between braces. How wide it is. */
static float one_button(Prompt what, const char *key, int control, float x, float center_y, float icon, Color color) {
    return control < CONTROLS_MOST ? control_draw(control, x, center_y, icon, color)
                                   : prompt_draw(what, key[0] ? key : NULL, x, center_y, icon, color);
}

/** @brief Goes along the text, drawing it or only measuring it. How wide it is. */
static float go_along(Font font, float size, float x, float center_y, Color color, const char *text, bool measures) {
    float icon = size * 1.5f;
    bool right =
        text_from_right(text) && !measures; // then the first thing goes at the end, and each one before the last
    x += right ? go_along(font, size, 0, 0, color, text, true) : 0;
    const float from = x;
    while (*text) {
        const char *open = SDL_strchr(text, '{'), *close = open ? SDL_strchr(open, '}') : NULL;
        char few[256], key[16];
        int control = CONTROLS_MOST;
        Prompt what =
            close ? read_prompt(open + 1, (size_t)(close - open - 1), key, sizeof key, &control) : PROMPT_COUNT;
        size_t n = what < PROMPT_COUNT ? (size_t)(open - text)
                   : close             ? (size_t)(close - text) + 1
                                       : SDL_strlen(text); // what is not a button stays as it is
        char *part = n < sizeof few ? few : SDL_malloc(n + 1); // a long one goes whole, or its letters would not join
        if (part && n) {
            SDL_strlcpy(part, text, n + 1);
            if (!measures) {
                text_draw(font, size, 0, x, center_y, right ? ALIGN_RIGHT : ALIGN_LEFT, color, part);
            }
            x += text_width(font, size, 0, part) * (right ? -1 : 1);
        }
        if (part != few) {
            SDL_free(part);
        }
        text += n;
        if (what < PROMPT_COUNT) {
            only_measures = measures || right;
            float wide = one_button(what, key, control, x, center_y, icon, color);
            only_measures = false;
            if (right) {
                x -= wide;
                one_button(what, key, control, x, center_y, icon, color);
            } else {
                x += wide;
            }
            text = close + 1;
        }
    }
    return right ? from - x : x - from;
}

/** @brief Writes a text with buttons inside. */
float prompt_text(Font font, float size, float x, float center_y, Align align, Color color, const char *text) {
    float wide = go_along(font, size, 0, 0, color, text, true);
    x -= align == ALIGN_CENTER ? wide / 2 : align == ALIGN_RIGHT ? wide : 0;
    void (*told)(const DrawnText *text) =
        text_drawn; // whoever cannot see it is told once, with the names of the buttons
    if (told) {
        Vec2 low = transform_point((Vec2){x, center_y - size * .6f}),
             high = transform_point((Vec2){x + wide, center_y + size * .6f});
        float unit = 1 / pixels_per_unit;
        told(&(DrawnText){.says = text,
            .area = {low.x * unit + view_area.x, low.y * unit + view_area.y, (high.x - low.x) * unit,
                (high.y - low.y) * unit},
            .size = size,
            .color = color});
    }
    text_drawn = NULL;
    go_along(font, size, x, center_y, color, text, false);
    text_drawn = told;
    return wide;
}
