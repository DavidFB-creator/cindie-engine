/**
 * @file order.c
 * @brief The algorithm of Unicode for texts with two directions. The names of its rules, such as W1, are those of its document, UAX 9.
 */
#include "graphics/order.h"

/** @brief What a letter is, for its direction. */
typedef enum {
    IS_LEFT, ///< it goes from left to right: L
    IS_RIGHT, ///< from right to left: R
    IS_ARABIC, ///< the same, and the numbers after it are of its own: AL
    IS_NUMBER, ///< 0 to 9: EN
    IS_ARABIC_NUMBER, ///< those of Arabic: AN
    IS_SIGN, ///< plus and minus: ES
    IS_AROUND_NUMBER, ///< money, per cent, degrees: ET
    IS_INSIDE_NUMBER, ///< a comma, a point: CS
    IS_MARK, ///< what goes over the letter before: NSM
    IS_NEUTRAL, ///< all the rest, which goes as what it has around: ON, WS
    IS_SPACE ///< the same, and at the end of a line it goes as all of it
} Kind;

/** @brief Some letters in a row that are of the same kind. */
typedef struct {
    Uint32 from; ///< the first one
    Uint32 to; ///< the last one
    Kind kind; ///< what they are
} Range;

/** Those that are not IS_LEFT, in order. */
static const Range RANGES[] = {{0x09, 0x0D, IS_SPACE}, {0x20, 0x20, IS_SPACE}, {0x21, 0x22, IS_NEUTRAL},
    {0x23, 0x25, IS_AROUND_NUMBER}, {0x26, 0x2A, IS_NEUTRAL}, {0x2B, 0x2B, IS_SIGN}, {0x2C, 0x2C, IS_INSIDE_NUMBER},
    {0x2D, 0x2D, IS_SIGN}, {0x2E, 0x2F, IS_INSIDE_NUMBER}, {0x30, 0x39, IS_NUMBER}, {0x3A, 0x3A, IS_INSIDE_NUMBER},
    {0x3B, 0x40, IS_NEUTRAL}, {0x5B, 0x60, IS_NEUTRAL}, {0x7B, 0x7E, IS_NEUTRAL}, {0xA0, 0xA0, IS_INSIDE_NUMBER},
    {0xA1, 0xA1, IS_NEUTRAL}, {0xA2, 0xA5, IS_AROUND_NUMBER}, {0xA6, 0xA9, IS_NEUTRAL}, {0xAB, 0xAC, IS_NEUTRAL},
    {0xAE, 0xAF, IS_NEUTRAL}, {0xB0, 0xB1, IS_AROUND_NUMBER}, {0xB2, 0xB3, IS_NUMBER}, {0xB4, 0xB4, IS_NEUTRAL},
    {0xB6, 0xB8, IS_NEUTRAL}, {0xB9, 0xB9, IS_NUMBER}, {0xBB, 0xBF, IS_NEUTRAL}, {0xD7, 0xD7, IS_NEUTRAL},
    {0xF7, 0xF7, IS_NEUTRAL}, {0x2B9, 0x2BA, IS_NEUTRAL}, {0x2C2, 0x2CF, IS_NEUTRAL}, {0x2D2, 0x2DF, IS_NEUTRAL},
    {0x300, 0x36F, IS_MARK}, {0x483, 0x489, IS_MARK}, {0x590, 0x590, IS_RIGHT}, {0x591, 0x5BD, IS_MARK},
    {0x5BE, 0x5BE, IS_RIGHT}, {0x5BF, 0x5BF, IS_MARK}, {0x5C0, 0x5C0, IS_RIGHT}, {0x5C1, 0x5C2, IS_MARK},
    {0x5C3, 0x5C3, IS_RIGHT}, {0x5C4, 0x5C5, IS_MARK}, {0x5C6, 0x5C6, IS_RIGHT}, {0x5C7, 0x5C7, IS_MARK},
    {0x5C8, 0x5FF, IS_RIGHT}, {0x600, 0x605, IS_ARABIC_NUMBER}, {0x606, 0x607, IS_NEUTRAL}, {0x608, 0x608, IS_ARABIC},
    {0x609, 0x60A, IS_AROUND_NUMBER}, {0x60B, 0x60B, IS_ARABIC}, {0x60C, 0x60C, IS_INSIDE_NUMBER},
    {0x60D, 0x60D, IS_ARABIC}, {0x60E, 0x60F, IS_NEUTRAL}, {0x610, 0x61A, IS_MARK}, {0x61B, 0x64A, IS_ARABIC},
    {0x64B, 0x65F, IS_MARK}, {0x660, 0x669, IS_ARABIC_NUMBER}, {0x66A, 0x66A, IS_AROUND_NUMBER},
    {0x66B, 0x66C, IS_ARABIC_NUMBER}, {0x66D, 0x66F, IS_ARABIC}, {0x670, 0x670, IS_MARK}, {0x671, 0x6D5, IS_ARABIC},
    {0x6D6, 0x6DC, IS_MARK}, {0x6DD, 0x6DD, IS_ARABIC_NUMBER}, {0x6DE, 0x6DE, IS_NEUTRAL}, {0x6DF, 0x6E4, IS_MARK},
    {0x6E5, 0x6E6, IS_ARABIC}, {0x6E7, 0x6E8, IS_MARK}, {0x6E9, 0x6E9, IS_NEUTRAL}, {0x6EA, 0x6ED, IS_MARK},
    {0x6EE, 0x6EF, IS_ARABIC}, {0x6F0, 0x6F9, IS_NUMBER}, {0x6FA, 0x710, IS_ARABIC}, {0x711, 0x711, IS_MARK},
    {0x712, 0x72F, IS_ARABIC}, {0x730, 0x74A, IS_MARK}, {0x74B, 0x7BF, IS_ARABIC}, {0x7C0, 0x7EA, IS_RIGHT},
    {0x8A0, 0x8C9, IS_ARABIC}, {0x2000, 0x200A, IS_SPACE}, {0x2010, 0x2027, IS_NEUTRAL}, {0x2028, 0x2028, IS_SPACE},
    {0x202F, 0x202F, IS_INSIDE_NUMBER}, {0x2030, 0x2034, IS_AROUND_NUMBER}, {0x2035, 0x2043, IS_NEUTRAL},
    {0x2044, 0x2044, IS_INSIDE_NUMBER}, {0x2045, 0x205E, IS_NEUTRAL}, {0x205F, 0x205F, IS_SPACE},
    {0x2070, 0x2070, IS_NUMBER}, {0x2074, 0x2079, IS_NUMBER}, {0x207A, 0x207B, IS_SIGN}, {0x207C, 0x207E, IS_NEUTRAL},
    {0x2080, 0x2089, IS_NUMBER}, {0x208A, 0x208B, IS_SIGN}, {0x208C, 0x208E, IS_NEUTRAL},
    {0x20A0, 0x20CF, IS_AROUND_NUMBER}, {0x20D0, 0x20F0, IS_MARK}, {0x2190, 0x2211, IS_NEUTRAL},
    {0x2212, 0x2212, IS_SIGN}, {0x2213, 0x2213, IS_AROUND_NUMBER}, {0x2214, 0x2335, IS_NEUTRAL},
    {0x237B, 0x2394, IS_NEUTRAL}, {0x2396, 0x2487, IS_NEUTRAL}, {0x2500, 0x26AB, IS_NEUTRAL},
    {0x26AD, 0x27FF, IS_NEUTRAL}, {0x2900, 0x2BFF, IS_NEUTRAL}, {0x3000, 0x3000, IS_SPACE},
    {0x3001, 0x3004, IS_NEUTRAL}, {0x3008, 0x3020, IS_NEUTRAL}, {0xFB1D, 0xFB1D, IS_RIGHT}, {0xFB1E, 0xFB1E, IS_MARK},
    {0xFB1F, 0xFB28, IS_RIGHT}, {0xFB29, 0xFB29, IS_SIGN}, {0xFB2A, 0xFB4F, IS_RIGHT}, {0xFB50, 0xFD3D, IS_ARABIC},
    {0xFD3E, 0xFD4F, IS_NEUTRAL}, {0xFD50, 0xFDFC, IS_ARABIC}, {0xFE00, 0xFE0F, IS_MARK}, {0xFE70, 0xFEFC, IS_ARABIC},
    {0x1F300, 0x1F64F, IS_NEUTRAL}, {0x1F680, 0x1F6FF, IS_NEUTRAL}, {0x1F900, 0x1FAFF, IS_NEUTRAL}};

/** Each bracket, and the one that closes it. */
static const Uint32 BRACKETS[][2] = {{'(', ')'}, {'[', ']'}, {'{', '}'}, {0x2045, 0x2046}, {0x3008, 0x3009},
    {0x300A, 0x300B}, {0x300C, 0x300D}, {0x300E, 0x300F}, {0x3010, 0x3011}};

static bool language_from_right; ///< see order_language()

/** @brief All that is known of a text while it is put in order. */
typedef struct {
    Uint32 *letter; ///< its letters, as they are read
    Kind first[ORDER_MOST]; ///< what each one is
    Kind now[ORDER_MOST]; ///< and as what it goes, after each rule
    Uint8 *level; ///< an odd one goes from right to left
    int count; ///< how many there are
    Kind all; ///< of the text: IS_LEFT or IS_RIGHT
} Line;

/** @brief What a letter is. */
static Kind kind_of(Uint32 letter) {
    int low = 0, high = SDL_arraysize(RANGES) - 1;
    while (low <= high) {
        int middle = (low + high) / 2;
        if (letter < RANGES[middle].from) {
            high = middle - 1;
        } else if (letter > RANGES[middle].to) {
            low = middle + 1;
        } else {
            return RANGES[middle].kind;
        }
    }
    return IS_LEFT;
}

/** @brief What a letter is, also those that are not seen and only say a direction. */
static Kind kind_in_text(Uint32 letter) {
    return letter == 0x200F ? IS_RIGHT : letter == 0x200E ? IS_LEFT : kind_of(letter);
}

/** @brief The language of the game. */
void order_language(const char *code) {
    static const char *const FROM_RIGHT[] = {"ar", "he", "iw", "fa", "ur"};
    language_from_right = false;
    for (size_t i = 0; i < SDL_arraysize(FROM_RIGHT); i++) {
        language_from_right = language_from_right || !SDL_strcmp(code, FROM_RIGHT[i]);
    }
}

/** @brief Does it start from the right? It is said by its first letter or, in a language that goes that way, by any of them. */
bool order_from_right(const char *text) {
    Uint32 letter;
    while ((letter = SDL_StepUTF8(&text, NULL))) {
        Kind kind = kind_in_text(letter);
        if (kind == IS_RIGHT || kind == IS_ARABIC) {
            return true;
        }
        if (kind == IS_LEFT && !language_from_right) {
            return false;
        }
    }
    return false;
}

/** @brief The rules of what is weak: marks, numbers, and what goes with them. */
static void settle_weak(Line *l) {
    Kind strong = l->all, before = l->all;
    for (int i = 0; i < l->count; i++) { // W1 and W2
        Kind *k = &l->now[i];
        *k = *k == IS_MARK ? before : *k;
        before = *k;
        strong = *k == IS_LEFT || *k == IS_RIGHT || *k == IS_ARABIC ? *k : strong;
        *k = *k == IS_NUMBER && strong == IS_ARABIC ? IS_ARABIC_NUMBER : *k;
    }
    for (int i = 0; i < l->count; i++) { // W3
        l->now[i] = l->now[i] == IS_ARABIC ? IS_RIGHT : l->now[i];
    }
    for (int i = 1; i + 1 < l->count; i++) { // W4: a comma between two numbers is of both
        Kind a = l->now[i - 1], b = l->now[i + 1], *k = &l->now[i];
        bool joins = a == b && ((a == IS_NUMBER && (*k == IS_SIGN || *k == IS_INSIDE_NUMBER)) ||
                                   (a == IS_ARABIC_NUMBER && *k == IS_INSIDE_NUMBER));
        *k = joins ? a : *k;
    }
    for (int i = 0; i < l->count; i++) { // W5: and what is next to one, such as its money
        int end = i;
        while (end < l->count && l->now[end] == IS_AROUND_NUMBER) {
            end++;
        }
        bool touches = (i > 0 && l->now[i - 1] == IS_NUMBER) || (end < l->count && l->now[end] == IS_NUMBER);
        for (; i < end; i++) {
            l->now[i] = touches ? IS_NUMBER : IS_NEUTRAL;
        }
    }
    strong = l->all;
    for (int i = 0; i < l->count; i++) { // W6 and W7
        Kind *k = &l->now[i];
        *k = *k == IS_SIGN || *k == IS_INSIDE_NUMBER || *k == IS_SPACE ? IS_NEUTRAL : *k;
        strong = *k == IS_LEFT || *k == IS_RIGHT ? *k : strong;
        *k = *k == IS_NUMBER && strong == IS_LEFT ? IS_LEFT : *k;
    }
}

/** @brief As what a letter counts for what it has next to it: numbers, as if they were from right to left. */
static Kind side_of(Kind kind) {
    return kind == IS_NUMBER || kind == IS_ARABIC_NUMBER ? IS_RIGHT : kind;
}

/** @brief Which way two brackets go: as what is inside or, if it is not of the text, as what comes before. N0. */
static void settle_pair(Line *l, int open, int close) {
    Kind other = l->all == IS_LEFT ? IS_RIGHT : IS_LEFT, way = IS_NEUTRAL;
    for (int i = open + 1; i < close && way != l->all; i++) {
        Kind k = side_of(l->now[i]);
        way = k == l->all || k == other ? k : way;
    }
    if (way == other) {
        Kind before = l->all;
        for (int i = open - 1; i >= 0; i--) {
            if (side_of(l->now[i]) != IS_NEUTRAL) {
                before = side_of(l->now[i]);
                break;
            }
        }
        way = before;
    }
    if (way == IS_NEUTRAL) {
        return;
    }
    const int BOTH[2] = {open, close};
    for (int k = 0; k < 2; k++) {
        l->now[BOTH[k]] = way;
        for (int i = BOTH[k] + 1; i < l->count && l->first[i] == IS_MARK; i++) {
            l->now[i] = way;
        }
    }
}

/** @brief Finds the brackets that go together, and settles them from the first that opens. */
static void settle_brackets(Line *l) {
    int opened[64], waiting = 0;
    Sint16 closes[ORDER_MOST];
    for (int i = 0; i < l->count; i++) {
        closes[i] = -1;
    }
    for (int i = 0; i < l->count; i++) {
        for (size_t k = 0; k < SDL_arraysize(BRACKETS) && l->now[i] == IS_NEUTRAL; k++) {
            if (l->letter[i] == BRACKETS[k][0]) {
                if (waiting == (int)SDL_arraysize(opened)) {
                    return; // as the document says: too many, and none counts
                }
                opened[waiting++] = i;
            } else if (l->letter[i] == BRACKETS[k][1]) {
                for (int w = waiting - 1; w >= 0; w--) {
                    if (l->letter[opened[w]] == BRACKETS[k][0]) {
                        closes[opened[w]] = (Sint16)i;
                        waiting = w;
                        break;
                    }
                }
            }
        }
    }
    for (int i = 0; i < l->count; i++) {
        if (closes[i] >= 0) {
            settle_pair(l, i, closes[i]);
        }
    }
}

/** @brief What is neutral goes as what it has at both sides if they agree, and if not, as the text. N1 and N2. */
static void settle_neutral(Line *l) {
    for (int i = 0; i < l->count; i++) {
        int end = i;
        while (end < l->count && l->now[end] == IS_NEUTRAL) {
            end++;
        }
        Kind before = i > 0 ? side_of(l->now[i - 1]) : l->all, after = end < l->count ? side_of(l->now[end]) : l->all;
        for (; i < end; i++) {
            l->now[i] = before == after ? before : l->all;
        }
    }
}

/** @brief The level of each one. I1, I2 and L1. */
static void find_levels(Line *l) {
    const int own = l->all == IS_RIGHT;
    for (int i = 0; i < l->count; i++) {
        bool right = l->now[i] == IS_RIGHT, number = l->now[i] == IS_NUMBER || l->now[i] == IS_ARABIC_NUMBER;
        l->level[i] = (Uint8)(own ? (right ? 1 : 2) : right ? 1 : number ? 2 : 0);
    }
    for (int i = l->count - 1; i >= 0 && l->first[i] == IS_SPACE; i--) {
        l->level[i] = (Uint8)own;
    }
}

/** @brief All that is of a level or over it is turned over, from the highest one. L2. */
void order_turn(const Uint8 *levels, int count, Uint16 *place) {
    int highest = 0;
    for (int i = 0; i < count; i++) {
        place[i] = (Uint16)i;
        highest = SDL_max(highest, levels[i]);
    }
    for (int level = highest; level > 0; level--) {
        for (int i = 0; i < count; i++) {
            int end = i;
            while (end < count && levels[end] >= level) {
                end++;
            }
            for (int a = i, b = end - 1; a < b; a++, b--) {
                Uint16 kept = place[a];
                place[a] = place[b];
                place[b] = kept;
            }
            i = SDL_max(end, i);
        }
    }
}

/** @brief Says which way each letter goes. */
int order_find(const char *text, Uint32 *letters, Uint8 *levels) {
    Line l = {.letter = letters, .level = levels, .all = order_from_right(text) ? IS_RIGHT : IS_LEFT};
    Uint32 letter;
    while ((letter = SDL_StepUTF8(&text, NULL))) {
        if (l.count == ORDER_MOST) {
            return 0;
        }
        letters[l.count] = letter;
        l.first[l.count] = l.now[l.count] = kind_in_text(letter);
        l.count++;
    }
    settle_weak(&l);
    settle_brackets(&l);
    settle_neutral(&l);
    find_levels(&l);
    return l.count;
}
