/**
 * @file save.c
 * @brief Saved games.
 *
 * The first line has a number that comes out of all the rest: if the power went off halfway, or a disk is failing, it does not match, and
 * its copy is read instead.
 */
#include "base/save.h"
#include "base/settings.h"
#include "graphics/gfx.h"
#include <math.h>
#include <string.h>

/** What each file starts with. */
#define FIRST "cindie-save 1 "
/** How long the first line is, with its end: FIRST, eight letters and the end. */
#define FIRST_LONG (sizeof FIRST - 1 + 8 + 1)

static int changes; ///< see save_changes()
static char *in_test[SAVE_SLOTS][2]; ///< in a test nothing is written: they are here, with their copies

/** @brief A text that grows. */
typedef struct {
    char *text; ///< what there is, or NULL if there is no memory
    size_t size; ///< how long it is
    size_t room; ///< how much fits
} Page;

/** @brief Adds something to a text. */
static void add(Page *page, const char *what) {
    size_t n = strlen(what);
    if (page->text && page->size + n + 1 > page->room) {
        page->room = 2 * (page->size + n + 1);
        char *more = SDL_realloc(page->text, page->room);
        if (!more) {
            SDL_free(page->text);
        }
        page->text = more;
    }
    if (page->text) {
        memcpy(page->text + page->size, what, n + 1);
        page->size += n;
    }
}

/**
 * @brief How many bytes of a text fit without cutting a letter in two: in UTF-8, one can take up to four.
 * @param text the text
 * @param most the bytes that there are for it, without counting its end
 */
static size_t whole_letters(const char *text, size_t most) {
    size_t n = SDL_strnlen(text, most + 1);
    if (n <= most) {
        return n;
    }
    n = most;
    while (n && ((unsigned char)text[n] & 0xC0) == 0x80) { // what follows is the middle of a letter
        n--;
    }
    return n;
}

/** @brief A text in a single line: its ends of line and its bars are written as two letters. */
static void add_text(Page *page, const char *text, size_t room) {
    size_t n = whole_letters(text, room);
    for (size_t i = 0; i < n; i++) {
        char one[3] = {text[i]};
        if (text[i] == '\n' || text[i] == '\r' || text[i] == '\\') {
            one[0] = '\\';
            one[1] = text[i] == '\n' ? 'n' : text[i] == '\r' ? 'r' : '\\';
        }
        add(page, one);
    }
}

/** @brief The other way round. */
static void read_text(char *to, int room, const char *from) {
    int n = 0;
    for (; *from && n < room; from++) { // one more than what fits, to know if the last letter is whole
        char c = *from;
        if (c == '\\' && from[1]) {
            from++;
            c = *from == 'n' ? '\n' : *from == 'r' ? '\r' : *from;
        }
        to[n++] = c;
    }
    if (n < room) {
        to[n] = 0;
        return;
    }
    while (--n > 0 && ((unsigned char)to[n] & 0xC0) == 0x80) {
    }
    to[n] = 0;
}

/** @brief The file of a place, or that of its copy. */
static void name_of(int slot, bool copy, char *name, size_t room) {
    SDL_snprintf(name, room, "save%d%s.txt", slot, copy ? ".old" : "");
}

/** @brief The number that comes out of what a file says. */
static Uint32 number_of(const char *text) {
    return SDL_crc32(0, text, strlen(text));
}

/** @brief Is it whole? */
static bool is_whole(const char *text) {
    return text && strlen(text) > FIRST_LONG && !strncmp(text, FIRST, sizeof FIRST - 1) &&
           text[FIRST_LONG - 1] == '\n' &&
           SDL_strtoul(text + sizeof FIRST - 1, NULL, 16) == number_of(text + FIRST_LONG);
}

/** @brief One of the two files of a place, if it is whole; or NULL. there: output, there is something in it. */
static char *read_one(int slot, bool copy, bool *there) {
    char name[32];
    name_of(slot, copy, name, sizeof name);
    char *text = !game_testing ? player_file_read(name) : in_test[slot][copy] ? SDL_strdup(in_test[slot][copy]) : NULL;
    *there = *there || text;
    if (!is_whole(text)) {
        SDL_free(text);
        return NULL;
    }
    return text;
}

/** @brief What there is in a place: the last one that was saved, or the one before if that one is broken. */
static char *read_slot(int slot, bool *there) {
    if (slot < 0 || slot >= SAVE_SLOTS) {
        return NULL;
    }
    char *text = read_one(slot, false, there);
    return text ? text : read_one(slot, true, there);
}

/** @brief Writes one. */
static bool write_one(int slot, const char *text) {
    char name[32];
    name_of(slot, false, name, sizeof name);
    if (!game_testing) {
        return player_file_write(name, text);
    }
    SDL_free(in_test[slot][0]);
    in_test[slot][0] = SDL_strdup(text);
    return in_test[slot][0];
}

/**
 * @brief The one that there is becomes the copy, or the copy goes back to its place. It is not written again: it has been on the disk for a while,
 * and so there is always one that is whole, also if the power goes off now.
 */
static bool move_one(int slot, bool to_copy) {
    char from[32], to[32];
    name_of(slot, !to_copy, from, sizeof from);
    name_of(slot, to_copy, to, sizeof to);
    if (!game_testing) {
        return player_file_rename(from, to);
    }
    SDL_free(in_test[slot][to_copy]);
    in_test[slot][to_copy] = in_test[slot][!to_copy];
    in_test[slot][!to_copy] = NULL;
    return true;
}

/** @brief Adds a line with something that is kept. */
static void add_field(Page *page, const SaveField *f) {
    char number[40];
    add(page, f->name);
    if (f->kind == SAVES_TEXT) {
        add(page, " ");
        add_text(page, f->at, (size_t)f->count);
    }
    for (int i = 0; i < f->count && f->kind != SAVES_TEXT; i++) {
        if (f->kind == SAVES_NUMBER) {
            SDL_snprintf(number, sizeof number, " %.9g", (double)((const float *)f->at)[i]);
        } else {
            SDL_snprintf(number, sizeof number, " %d",
                f->kind == SAVES_FLAG ? ((const bool *)f->at)[i] : ((const int *)f->at)[i]);
        }
        add(page, number);
    }
    add(page, "\n");
}

/**
 * @brief What time it is. In a test, one that only depends on what has been played, so that playing the same again gives the same: a second for each
 * sixty pictures, from the noon of a day that is always the same.
 */
static void now_is(SDL_Time *now) {
    if (game_testing) {
        *now = SDL_SECONDS_TO_NS(SAVE_TEST_DAY + gfx_pictures() / 60);
    } else {
        SDL_GetCurrentTime(now);
    }
}

int save_changes(void) {
    return changes;
}

/** @brief Saves the game. */
bool save_write(int slot, const char *says, const SaveField *fields, int count) {
    if (slot < 0 || slot >= SAVE_SLOTS) {
        return false;
    }
    char line[64];
    SDL_Time now = 0;
    now_is(&now);
    Page page = {.text = SDL_malloc(1024), .room = 1024};
    SDL_snprintf(line, sizeof line, FIRST "00000000\n@when %" SDL_PRIs64 "\n@says ", now);
    add(&page, line);
    add_text(&page, says, SAVE_SAYS - 1);
    add(&page, "\n");
    for (int i = 0; i < count; i++) {
        add_field(&page, &fields[i]);
    }
    if (!page.text) {
        return false;
    }
    SDL_snprintf(line, sizeof line, "%08x", (unsigned)number_of(page.text + FIRST_LONG));
    memcpy(page.text + sizeof FIRST - 1, line, 8);
    bool there = false;
    char *before =
        read_one(slot, false, &there); // only if it is whole: a broken one does not take the place of its copy
    bool moved = before && move_one(slot, true);
    bool ok = (moved || !before) && write_one(slot, page.text); // if there can be no copy, the good one is not touched
    if (moved && !ok) {
        move_one(slot, false); // such as with a full disk. If not even this can be done, it is read from its copy
    }
    changes += ok;
    SDL_free(before);
    SDL_free(page.text);
    return ok;
}

/** @brief A number of a line, or NAN if what there is is not one. False if there are no more. */
static bool next_number(char **at, double *out) {
    *at += strspn(*at, " ");
    size_t n = strcspn(*at, " ");
    char *end;
    *out = SDL_strtod(*at, &end);
    *out =
        end == *at + n ? *out : (double)NAN; // what is not a number is skipped, and the ones that come after are read
    *at += n;
    return n > 0;
}

/** @brief Reads a line into where it goes. */
static void read_field(const SaveField *f, char *value) {
    if (f->kind == SAVES_TEXT) {
        read_text(f->at, f->count, value);
        return;
    }
    double n;
    for (int i = 0; i < f->count && next_number(&value, &n); i++) {
        if (!isfinite(n)) {
            continue;
        }
        n = SDL_clamp(n, f->low, f->high);
        if (f->kind == SAVES_NUMBER) {
            ((float *)f->at)[i] = (float)n;
        } else if (f->kind == SAVES_FLAG) {
            ((bool *)f->at)[i] = n != 0;
        } else {
            ((int *)f->at)[i] = (int)n;
        }
    }
}

/** @brief Calls read_field() for each line whose name is known. */
static void read_lines(char *text, const SaveField *fields, int count) {
    char *rest;
    for (char *line = SDL_strtok_r(text + FIRST_LONG, "\r\n", &rest); line; line = SDL_strtok_r(NULL, "\r\n", &rest)) {
        size_t n = strcspn(line, " ");
        for (int i = 0; i < count; i++) {
            if (strlen(fields[i].name) == n && !strncmp(fields[i].name, line, n)) {
                read_field(&fields[i], line[n] ? line + n + 1 : line + n);
                break;
            }
        }
    }
}

/** @brief Reads a saved game. */
bool save_read(int slot, const SaveField *fields, int count) {
    bool there = false;
    char *text = read_slot(slot, &there);
    if (text) {
        read_lines(text, fields, count);
    }
    SDL_free(text);
    return text != NULL;
}

/** @brief What there is in a place. */
SaveInfo save_info(int slot) {
    SaveInfo info = {0};
    char when[32] = "";
    bool there = false;
    char *text = read_slot(slot, &there);
    if (text) {
        const SaveField OURS[] = {SAVE_TEXT("@says", info.says), SAVE_TEXT("@when", when)};
        read_lines(text, OURS, SDL_arraysize(OURS));
        info.when = SDL_strtoll(when, NULL, 10);
    }
    info.here = text != NULL;
    info.broken = there && !text;
    SDL_free(text);
    return info;
}

/** @brief A saved game goes. */
bool save_erase(int slot) {
    bool ok = slot >= 0 && slot < SAVE_SLOTS;
    for (int copy = 1; ok && copy >= 0;
        copy--) { // first its copy: if something fails, an older game does not come back
        char name[32];
        name_of(slot, copy, name, sizeof name);
        SDL_free(in_test[slot][copy]);
        in_test[slot][copy] = NULL;
        ok = game_testing || player_file_erase(name);
    }
    changes += ok;
    return ok;
}
