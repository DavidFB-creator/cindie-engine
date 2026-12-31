/**
 * @file prompts.c
 * @brief The buttons, drawn.
 */
#include "draw/prompts.h"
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

/** @brief The left stick, with where it has to go. */
static float stick(bool left, bool right, bool up, bool down, Color around) {
    if (!only_measures) {
        round_button(around);
        draw_circle(.5f, 0, .17f, SIGN);
        const bool goes[4] = {right, down, left, up};
        for (int i = 0; i < 4; i++) {
            if (goes[i]) {
                float turn = (float)i * PI / 2;
                arrow(.5f + SDL_cosf(turn) * .32f, SDL_sinf(turn) * .32f, .085f, turn, SIGN);
            }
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

/** @brief The mouse, with its left button lit. */
static float mouse(Color around) {
    if (!only_measures) {
        draw_rect(.015f, -.5f, .7f, 1, .35f, around);
        draw_rect(.055f, -.46f, .62f, .92f, .31f, BODY);
        draw_round_polygon((Vec2[]){{.17f, -.2f}, {.17f, -.12f}, {.3f, -.12f}, {.3f, -.34f}}, 4, .1f, SIGN);
        draw_line(.365f, -.42f, .365f, -.05f, .035f, around);
        draw_line(.055f, -.05f, .675f, -.05f, .035f, around);
    }
    return .73f;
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

/** @brief One of the two upper buttons. */
static float shoulder(bool right, Color around) {
    static const char *const SAYS[WITH_COUNT][2] = {[WITH_XBOX] = {"LB", "RB"},
        [WITH_PLAYSTATION] = {"L1", "R1"},
        [WITH_NINTENDO] = {"L", "R"},
        [WITH_GAMEPAD] = {"L", "R"}};
    const char *says = SAYS[prompts_with()][right];
    if (!only_measures) {
        draw_rect(-.02f, -.36f, 1.24f, .72f, .24f, around);
        draw_rect(.02f, -.32f, 1.16f, .64f, .2f, BODY);
        letters(.6f, 0, .42f, SIGN, says);
    }
    return 1.2f;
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

/** @brief Any of them, for what they are playing with. */
static float draw_any(Prompt what, const char *key, Color around) {
    PromptWith with = prompts_with();
    bool keys = with == WITH_KEYBOARD, touch = with == WITH_FINGERS;
    float own = prompts_own ? prompts_own(what, with, key, !only_measures) : 0;
    if (own > 0) {
        return own;
    }
    switch (what) {
        case PROMPT_MOVE:
        case PROMPT_ACROSS:
        case PROMPT_UP:
        case PROMPT_DOWN: {
            bool all = what == PROMPT_MOVE, side = all || what == PROMPT_ACROSS, up = all || what == PROMPT_UP,
                 down = all || what == PROMPT_DOWN;
            return touch  ? finger(true, around)
                   : keys ? arrow_keys(side, side, up, down, around)
                          : stick(side, side, up, down, around);
        }
        case PROMPT_OK:
            return touch  ? finger(false, around)
                   : keys ? space_key(around)
                          : face_button(SDL_GAMEPAD_BUTTON_SOUTH, around);
        case PROMPT_BACK:
            return touch  ? finger(false, around)
                   : keys ? key_with("Esc", around)
                          : face_button(SDL_GAMEPAD_BUTTON_EAST, around);
        case PROMPT_LEFT:
            return touch  ? finger(false, around)
                   : keys ? key_with(key ? key : "X", around)
                          : face_button(SDL_GAMEPAD_BUTTON_WEST, around);
        case PROMPT_TOP:
            return touch  ? finger(false, around)
                   : keys ? key_with(key ? key : "C", around)
                          : face_button(SDL_GAMEPAD_BUTTON_NORTH, around);
        case PROMPT_PAUSE:
            return touch ? menu_button(around) : keys ? key_with("Esc", around) : menu_button(around);
        case PROMPT_SHOULDER_LEFT:
        case PROMPT_SHOULDER_RIGHT:
            return touch  ? finger(false, around)
                   : keys ? key_with(key                            ? key
                                     : what == PROMPT_SHOULDER_LEFT ? "Q"
                                                                    : "E",
                                around)
                          : shoulder(what == PROMPT_SHOULDER_RIGHT, around);
        default:
            return touch ? finger(false, around) : keys ? mouse(around) : face_button(SDL_GAMEPAD_BUTTON_SOUTH, around);
    }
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

/** @brief Which one is written between braces, and what its key says. PROMPT_COUNT if it is none of them. */
static Prompt read_prompt(const char *text, size_t length, char *key, size_t room) {
    static const char *const NAMES[PROMPT_COUNT] = {
        "move", "across", "up", "down", "ok", "back", "x", "y", "pause", "l", "r", "click"};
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
    return PROMPT_COUNT;
}

/** @brief Goes along the text, drawing it or only measuring it. How wide it is. */
static float go_along(Font font, float size, float x, float center_y, Color color, const char *text, bool measures) {
    float from = x, icon = size * 1.5f;
    while (*text) {
        const char *open = SDL_strchr(text, '{'), *close = open ? SDL_strchr(open, '}') : NULL;
        char part[256], key[16];
        Prompt what = close ? read_prompt(open + 1, (size_t)(close - open - 1), key, sizeof key) : PROMPT_COUNT;
        size_t n = what < PROMPT_COUNT ? (size_t)(open - text)
                   : close             ? (size_t)(close - text) + 1
                                       : SDL_strlen(text); // what is not a button stays as it is
        SDL_strlcpy(part, text, SDL_min(n + 1, sizeof part));
        if (part[0]) {
            if (!measures) {
                text_draw(font, size, 0, x, center_y, ALIGN_LEFT, color, part);
            }
            x += text_width(font, size, 0, part);
        }
        text += n;
        if (what < PROMPT_COUNT) {
            only_measures = measures;
            x += prompt_draw(what, key[0] ? key : NULL, x, center_y, icon, color);
            only_measures = false;
            text = close + 1;
        }
    }
    return x - from;
}

/** @brief Writes a text with buttons inside. */
float prompt_text(Font font, float size, float x, float center_y, Align align, Color color, const char *text) {
    float wide = go_along(font, size, 0, 0, color, text, true);
    x -= align == ALIGN_CENTER ? wide / 2 : align == ALIGN_RIGHT ? wide : 0;
    void (*told)(const char *text, Rect area) =
        text_drawn; // whoever cannot see it is told once, with the names of the buttons
    if (told) {
        told(text, (Rect){x, center_y, 0, size});
    }
    text_drawn = NULL;
    go_along(font, size, x, center_y, color, text, false);
    text_drawn = told;
    return wide;
}
