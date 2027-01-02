/**
 * @file door.c
 * @brief The door for agents: an order in each line that arrives, and an answer, in JSON, in each line that leaves.
 *
 * tools/mcp.py talks to it. The orders are in the function obey().
 */
#include "run/door.h"
#include "draw/ui.h"
#include "graphics/gfx.h"
#include "run/engine.h"
#include "run/inside.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#define read_input(to, room) _read(0, to, room) ///< what has arrived, without waiting for more
#else
#include <unistd.h>
#define read_input(to, room) read(0, to, room) ///< the same
#endif

/** The most things that a game can show. */
#define MAX_SHOWN 256
/** The most texts of a picture that are remembered. */
#define MAX_TEXTS 200
/** The longest order. */
#define ORDER_LONG 1024
/** How many orders can wait. */
#define MAX_WAITING 64
/** The most steps in one order: ten minutes. */
#define MAX_STEPS 36000
/** The most steps that are measured in one order: ten seconds of game. */
#define MAX_MEASURED 600
/** Steps that are played before measuring: the first ones are slower, because nothing is ready yet. */
#define WARM_UP 20

/** @brief Something that the game shows. */
typedef struct {
    char name[48]; ///< what it is called
    float *number; ///< only one of these is not NULL
    int *whole; ///< see number
    bool *flag; ///< see number
    void (*action)(void); ///< see number
} Shown;

/** @brief A text that is on the screen. */
typedef struct {
    char says[96]; ///< what it says, or its beginning
    size_t long_one; ///< how many bytes all of it has
    DrawnText drawn; ///< how it is; what it says in there is not used
    bool under; ///< there is something over it, such as the options: it is not what has to be read now
} Text;

static Shown shown[MAX_SHOWN]; ///< what the game shows
static int shown_count; ///< how many
static Text texts[MAX_TEXTS]; ///< the texts of the last picture
static int text_count; ///< how many
static char waiting[MAX_WAITING][ORDER_LONG]; ///< orders that have arrived, round and round
static int waiting_first; ///< the next one to obey
static int waiting_count; ///< how many there are
static bool gone; ///< whoever gave the orders is not there any more
static SDL_Mutex *lock; ///< for all of the above, since they arrive in another thread
static SDL_Condition *arrived; ///< an order has arrived, or whoever gives them has gone
static char *answer; ///< the answer that is being written
static size_t answer_long; ///< how much there is of it
static size_t answer_room; ///< how much fits
static char notes[4096]; ///< what has been told since the last answer, one in each line
static float thinks_ms[MAX_MEASURED]; ///< of each step that has been measured, what the game takes
static float draws_ms[MAX_MEASURED]; ///< and its drawing
static float both_ms[MAX_MEASURED]; ///< and the two together, which is how long that picture took
static int measured; ///< how many there are
static const char *measure_wrong; ///< why it could not be measured, or NULL
static SDL_Mutex *notes_lock; ///< for the notes: what is said in the log comes from any thread
static bool running; ///< in a window, time goes by on its own

/** @brief Shows something. One with the same name takes the place of the one before. */
static void show(const char *name, Shown what) {
    SDL_utf8strlcpy(
        what.name, name, sizeof what.name); // a copy: names are often written in a loop, over the one before
    for (int i = 0; i < shown_count; i++) {
        if (!strcmp(shown[i].name, what.name)) {
            shown[i] = what;
            return;
        }
    }
    if (shown_count < MAX_SHOWN) {
        shown[shown_count++] = what;
    }
}

/** @brief Shows a number. */
void door_number(const char *name, float *value) {
    show(name, (Shown){.number = value});
}

/** @brief Shows a whole number. */
void door_whole(const char *name, int *value) {
    show(name, (Shown){.whole = value});
}

/** @brief Shows a yes or no. */
void door_flag(const char *name, bool *value) {
    show(name, (Shown){.flag = value});
}

/** @brief Something that can be asked for. */
void door_action(const char *name, void (*action)(void)) {
    show(name, (Shown){.action = action});
}

/** @brief Tells something. When there is too much, the last ones are lost. */
void door_note(const char *text) {
    SDL_LockMutex(notes_lock);
    size_t n = strlen(notes);
    if (n + strlen(text) + 2 < sizeof notes) {
        SDL_snprintf(notes + n, sizeof notes - n, "%s\n", text);
    }
    SDL_UnlockMutex(notes_lock);
}

// ---------- the answers

/** @brief Adds to the answer, as printf() would. */
static void say(const char *format, ...) {
    va_list args;
    va_start(args, format);
    char *more = NULL;
    int n = SDL_vasprintf(&more, format, args);
    va_end(args);
    if (n >= 0 && answer_long + (size_t)n + 1 > answer_room) {
        size_t room = (answer_long + (size_t)n + 1) * 2;
        char *bigger = SDL_realloc(answer, room);
        n = bigger ? n : -1;
        answer = bigger ? bigger : answer;
        answer_room = bigger ? room : answer_room;
    }
    if (n >= 0) {
        memcpy(answer + answer_long, more, (size_t)n + 1);
        answer_long += (size_t)n;
    }
    SDL_free(more);
}

/** @brief Adds a text between quotes, with whatever JSON does not take written in its way. */
static void say_text(const char *text, size_t most) {
    size_t n = SDL_strnlen(text, most);
    while (n == most && n && text[n] && ((unsigned char)text[n] & 0xC0) == 0x80) { // not in the middle of a letter
        most = --n;
    }
    say("\"");
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)text[i];
        if (c == '"' || c == '\\') {
            say("\\%c", c);
        } else if (c < 32) {
            say("\\u%04x", c);
        } else {
            say("%c", c);
        }
    }
    say("\"");
}

/** @brief Adds a value of the game. */
static void say_value(const Shown *s) {
    if (s->number) {
        float v = *s->number;
        say(SDL_isnanf(v) || SDL_isinff(v) ? "null" : "%g", (double)v);
    } else if (s->whole) {
        say("%d", *s->whole);
    } else {
        say(*s->flag ? "true" : "false");
    }
}

/** @brief Adds the notes, and forgets them. */
static void say_notes(void) {
    SDL_LockMutex(notes_lock);
    say(",\"notes\":[");
    char *rest;
    int n = 0;
    for (char *line = SDL_strtok_r(notes, "\n", &rest); line; line = SDL_strtok_r(NULL, "\n", &rest)) {
        say(n++ ? "," : "");
        say_text(line, 300);
    }
    say("]");
    notes[0] = 0;
    SDL_UnlockMutex(notes_lock);
}

/** @brief An area whose numbers are numbers: if not, it is said, because nothing of it is seen. */
static Rect real_area(Rect area, const char *says) {
    if (isfinite(area.x) && isfinite(area.y) && isfinite(area.w) && isfinite(area.h)) {
        return area;
    }
    if (says) {
        char note[160];
        SDL_snprintf(note, sizeof note, "\"%.90s\" is drawn in a place that is no number: it is not seen", says);
        door_note(note);
    }
    return (Rect){0};
}

/** @brief Adds all that can be known without looking at the picture. */
static void say_all(void) {
    UiButton buttons[128];
    int count = ui_buttons(buttons, SDL_arraysize(buttons));
    say(",\"time\":%.3f,\"running\":%s,\"buttons\":[", (double)input.time, running ? "true" : "false");
    for (int i = 0; i < count; i++) {
        const UiButton *b = &buttons[i];
        say("%s{\"id\":%d,\"says\":", i ? "," : "", b->id);
        say_text(b->says, sizeof b->says);
        Rect at = real_area(b->area, b->says);
        say(",\"x\":%.0f,\"y\":%.0f,\"w\":%.0f,\"h\":%.0f,\"selected\":%s}", (double)at.x, (double)at.y, (double)at.w,
            (double)at.h, b->id == ui_focus() ? "true" : "false");
    }
    say("],\"texts\":[");
    for (int i = 0; i < text_count; i++) {
        say("%s{\"says\":", i ? "," : "");
        say_text(texts[i].says, sizeof texts[i].says);
        Rect at = real_area(texts[i].drawn.area, texts[i].says);
        say(",\"x\":%.0f,\"y\":%.0f}", (double)at.x, (double)(at.y + at.h / 2));
    }
    say("],\"values\":{");
    int n = 0;
    for (int i = 0; i < shown_count; i++) {
        if (!shown[i].action) {
            say(n++ ? "," : "");
            say_text(shown[i].name, 100);
            say(":");
            say_value(&shown[i]);
        }
    }
    say("},\"actions\":[");
    n = 0;
    for (int i = 0; i < shown_count; i++) {
        if (shown[i].action) {
            say(n++ ? "," : "");
            say_text(shown[i].name, 100);
        }
    }
    say("],\"controls\":[");
    for (int i = 0; i < controls_count(); i++) {
        say(i ? "," : "");
        say_text(control_name(i), 100);
    }
    say("]");
}

/** @brief Adds an area. */
static void say_area(const char *name, Rect area) {
    area = real_area(area, NULL);
    say(",\"%s\":[%.1f,%.1f,%.1f,%.1f]", name, (double)area.x, (double)area.y, (double)area.w, (double)area.h);
}

/** @brief Adds what is needed to look for mistakes in the picture: how each text is, and how much can be seen. See tools/review.py. */
static void say_details(void) {
    say_area("view", view_area);
    say_area("safe", safe_area);
    say(",\"drawn\":[");
    for (int i = 0; i < text_count; i++) {
        const DrawnText *d = &texts[i].drawn;
        say("%s{\"says\":", i ? "," : "");
        say_text(texts[i].says, sizeof texts[i].says);
        say_area("area", d->area);
        say(",\"size\":%.1f,\"color\":[%d,%d,%d,%d],\"plain\":%s,\"under\":%s}", (double)d->size, d->color.r,
            d->color.g, d->color.b, d->color.a, d->plain ? "true" : "false", texts[i].under ? "true" : "false");
    }
    say("]");
}

// ---------- the orders

/** @brief Is it the same text again, moved a bit, as the one that is drawn first as a shadow? Two buttons can also say the same in two places. */
static bool is_shadow(const Text *before, const DrawnText *drawn) {
    const Rect *a = &before->drawn.area, *b = &drawn->area;
    float near_by = SDL_max(drawn->size * .3f, 3);
    return before->long_one == strlen(drawn->says) && !strncmp(before->says, drawn->says, strlen(before->says)) &&
           SDL_fabsf(a->x - b->x) <= near_by && SDL_fabsf(a->y - b->y) <= near_by &&
           SDL_fabsf(before->drawn.size - drawn->size) <= near_by;
}

/** @brief A text is being drawn. With its shadow, it is only noted once: the last one, which is on top. */
static void text_seen(const DrawnText *drawn) {
    if (text_count && is_shadow(&texts[text_count - 1], drawn)) {
        text_count--;
    }
    if (text_count < MAX_TEXTS) {
        SDL_utf8strlcpy(texts[text_count].says, drawn->says, sizeof texts[text_count].says);
        texts[text_count].long_one = strlen(drawn->says);
        texts[text_count].under = ui_blocked();
        texts[text_count++].drawn = *drawn;
    }
}

/** @brief What the game shows with this name, or NULL. */
static Shown *find(const char *name) {
    for (int i = 0; i < shown_count; i++) {
        if (!strcmp(shown[i].name, name)) {
            return &shown[i];
        }
    }
    return NULL;
}

/** @brief Some steps, one after the other. False if the game has closed. */
static bool steps(const DoorHost *host, int count) {
    for (int i = 0; i < count; i++) {
        text_count = 0;
        if (!host->step()) {
            return false;
        }
    }
    return true;
}

/** @brief Measures some steps. False if the game has closed. */
static bool measure(const DoorHost *host, int count) {
    measured = 0;
    measure_wrong = NULL;
    for (int i = -WARM_UP; i < count; i++) {
        text_count = 0;
        int k = SDL_max(i, 0);
        if (!host->measure(&thinks_ms[k], &draws_ms[k])) {
            return false;
        }
        if (draws_ms[k] < 0) {
            measure_wrong = "the graphics card has not drawn it, so it cannot be measured";
            return true;
        }
        both_ms[k] = thinks_ms[k] + draws_ms[k];
    }
    measured = count;
    return true;
}

/** @brief Adds how long something has taken: what is usual, which is the one in the middle, and the slowest of each hundred. */
static void say_times(const char *name, float *ms) {
    SDL_qsort(ms, (size_t)measured, sizeof *ms, floats_by_size);
    say(",\"%s\":%.3f,\"%s_at_worst\":%.3f", name, (double)ms[measured / 2], name,
        (double)ms[measured - 1 - measured / 100]);
}

/** @brief Changes a value: "NAME VALUE". What was wrong, or NULL. */
static const char *change(char *what) {
    char *value = strrchr(what, ' ');
    if (!value) {
        return "set needs a name and a value";
    }
    *value++ = 0;
    Shown *s = find(what);
    if (!s || s->action) {
        return "the game does not show that value";
    }
    char *end;
    double number = SDL_strtod(value, &end);
    bool yes = !strcmp(value, "true"), no = !strcmp(value, "false");
    if (!yes && !no && (end == value || *end || !isfinite(number) || SDL_fabs(number) > 2e9)) {
        return "that is not a value: it is a number, true or false";
    }
    number = yes ? 1 : no ? 0 : number;
    if (s->number) {
        *s->number = (float)number;
    } else if (s->whole) {
        *s->whole = (int)number;
    } else {
        *s->flag = number != 0;
    }
    return NULL;
}

/** @brief How well a button answers to a name: 3 for its number, 2 for all of its text, 1 for a long one of which only the beginning is known, or 0. */
static int answers_to(const UiButton *button, const char *which) {
    char number[16];
    SDL_snprintf(number, sizeof number, "%d", button->id);
    return !strcmp(number, which)                                                       ? 3
           : !button->cut && !SDL_strcasecmp(button->says, which)                       ? 2
           : button->cut && !SDL_strncasecmp(button->says, which, strlen(button->says)) ? 1
                                                                                        : 0;
}

/** @brief Presses a button by its number or by what it says. What was wrong, or NULL. */
static const char *press(const char *which) {
    UiButton buttons[128];
    int count = ui_buttons(buttons, SDL_arraysize(buttons)), best = 0, alike = 0;
    const UiButton *found = NULL;
    for (int i = 0; i < count; i++) {
        int much = answers_to(&buttons[i], which);
        if (much > best) {
            best = much;
            alike = 0;
            found = &buttons[i];
        }
        alike += much && much == best;
    }
    if (!found) {
        return "there is no button with that number or that text now";
    }
    if (best == 1 && alike > 1) {
        return "several buttons begin like that, and their texts are too long: use the number, which is their id";
    }
    if (alike > 1) {
        char note[120];
        SDL_snprintf(note, sizeof note,
            "%d buttons say that: the first one has been pressed, with id %d. The others can be, by their id", alike,
            found->id);
        door_note(note);
    }
    char act[64];
    Rect a = found->area;
    SDL_snprintf(act, sizeof act, "click=%.1f=%.1f", (double)(a.x + a.w / 2), (double)(a.y + a.h / 2));
    return input_act(act);
}

/** @brief Does what an order says, and writes the answer. False if the game has to close. */
static bool obey(const DoorHost *host, char *order) {
    char *rest = strchr(order, ' ');
    if (rest) {
        *rest++ = 0;
    } else {
        rest = order + strlen(order);
    }
    const char *wrong = NULL;
    bool goes_on = true;
    if (!strcmp(order, "step")) { // some sixtieths of a second
        goes_on = steps(host, SDL_clamp(SDL_atoi(rest), 1, MAX_STEPS));
    } else if (!strcmp(order, "act")) { // something that a player does: see input_act()
        const char *name = !strncmp(rest, "control=", 8) ? rest + 8 : !strncmp(rest, "drop=", 5) ? rest + 5 : NULL;
        if (name && strcmp(rest, "drop=ok") != 0 && control_find(name, strlen(name)) == CONTROLS_MOST) {
            wrong = "the game has no control with that name: they are in look, in controls";
        } else {
            wrong = input_act(rest);
        }
    } else if (!strcmp(order, "press")) { // a button, by its number or by what it says
        wrong = press(rest);
    } else if (!strcmp(order, "set")) {
        wrong = change(rest);
    } else if (!strcmp(order, "do")) {
        Shown *s = find(rest);
        if (s && s->action) {
            s->action();
        } else {
            wrong = "the game has no action with that name";
        }
    } else if (!strcmp(order, "shot") || !strcmp(order, "inspect")) {
        wrong = host->shot(rest) ? NULL : "the picture cannot be saved";
    } else if (!strcmp(order, "sound")) {
        wrong = host->sound(rest) >= 0 ? NULL : "the sound cannot be saved: it is only kept without a window";
    } else if (!strcmp(order, "measure")) { // how long some steps take
        wrong = host->shown ? "it is measured without a window" : NULL;
        goes_on = wrong || measure(host, SDL_clamp(SDL_atoi(rest), 1, MAX_MEASURED));
        wrong = wrong ? wrong : measure_wrong;
    } else if (!strcmp(order, "run") || !strcmp(order, "pause")) {
        running = order[0] == 'r' && host->shown;
        wrong = host->shown ? NULL : "without a window, time only goes by with step";
    } else if (!strcmp(order, "quit")) {
        goes_on = false;
    } else if (strcmp(order, "look") != 0) {
        wrong = "that order does not exist";
    }
    answer_long = 0;
    if (wrong) {
        say("{\"ok\":false,\"wrong\":");
        say_text(wrong, 300);
    } else {
        say("{\"ok\":true,\"open\":%s", goes_on ? "true" : "false");
    }
    if (!wrong && (!strcmp(order, "look") || !strcmp(order, "inspect"))) {
        say_all();
    }
    if (!strcmp(order, "measure") && !wrong && goes_on) {
        say(",\"vertices\":%d", gfx_vertices());
        say_times("thinks_ms", thinks_ms);
        say_times("draws_ms", draws_ms);
        say_times("both_ms",
            both_ms); // added before being put in order: the slowest of one and of the other may be two pictures
    }
    if (!wrong && !strcmp(order, "inspect")) {
        say_details();
    }
    say_notes();
    say("}\n");
    fputs(answer, stdout);
    fflush(stdout);
    return goes_on;
}

/** @brief An order has arrived whole. */
static void keep_order(const char *line) {
    SDL_LockMutex(lock);
    while (waiting_count == MAX_WAITING) { // whoever sends them waits, instead of losing one without a word
        SDL_UnlockMutex(lock);
        SDL_Delay(1);
        SDL_LockMutex(lock);
    }
    if (line[0]) {
        SDL_strlcpy(waiting[(waiting_first + waiting_count++) % MAX_WAITING], line, ORDER_LONG);
    }
    SDL_SignalCondition(arrived);
    SDL_UnlockMutex(lock);
}

/**
 * @brief Reads the orders as they arrive.
 *
 * Not with fgets(): it keeps stdin locked while it waits, and on Linux exit() waits for that lock, so the game would never close.
 */
static int SDLCALL listen(void *unused) {
    (void)unused;
    char some[ORDER_LONG], line[ORDER_LONG];
    size_t n = 0;
    int got;
    while ((got = (int)read_input(some, sizeof some)) > 0) {
        for (int i = 0; i < got; i++) {
            if (some[i] == '\n') {
                line[n] = 0;
                keep_order(line);
                n = 0;
            } else if (some[i] != '\r' && n + 1 < sizeof line) {
                line[n++] = some[i];
            }
        }
    }
    SDL_LockMutex(lock);
    gone = true;
    SDL_SignalCondition(arrived);
    SDL_UnlockMutex(lock);
    return 0;
}

/** @brief The next order. False if there is none; with wait, only when there will not be any more. */
static bool next_order(char *order, bool wait) {
    SDL_LockMutex(lock);
    while (wait && !waiting_count && !gone) {
        SDL_WaitConditionTimeout(arrived, lock, 100);
        if (wait) {
            SDL_PumpEvents(); // so that Windows does not think that the game has stopped answering
        }
    }
    bool there = waiting_count > 0;
    if (there) {
        SDL_strlcpy(order, waiting[waiting_first], ORDER_LONG);
        waiting_first = (waiting_first + 1) % MAX_WAITING;
        waiting_count--;
    }
    SDL_UnlockMutex(lock);
    return there;
}

/** @brief SDL says something: whoever is looking has to know. */
static void SDLCALL logged(void *unused, int category, SDL_LogPriority priority, const char *message) {
    (void)unused, (void)category, (void)priority;
    door_note(message);
}

/** @brief Also what is said while the game starts, such as a drawing that is missing. */
void door_hears(void) {
    notes_lock = SDL_CreateMutex();
    SDL_SetLogOutputFunction(logged, NULL);
}

/** @brief Does what it is told. */
void door_run(const DoorHost *host) {
    char order[ORDER_LONG];
    lock = SDL_CreateMutex();
    arrived = SDL_CreateCondition();
    text_drawn = text_seen;
    running = host->shown;
    SDL_DetachThread(SDL_CreateThread(listen, "door", NULL));
    bool open = steps(host, 1); // so that there is already something to look at
    puts("{\"ok\":true,\"open\":true,\"ready\":true}");
    fflush(stdout);
    while (open) {
        if (next_order(order, !running)) {
            open = obey(host, order);
        } else if (running) {
            text_count = 0;
            open = host->live() && !gone;
        } else {
            open = false; // nobody is there to give more orders
        }
    }
    text_drawn = NULL;
}
