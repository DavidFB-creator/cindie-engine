/**
 * @file order_test.c
 * @brief Tests of the texts that go from right to left: in which order each letter is seen, with what it has in the middle. What is expected is
 * what the library of Unicode says, ICU.
 */
#include "check.h"
#include "graphics/order.h"
#include <SDL3/SDL.h>

/** @brief The letters of a text, as they are seen from left to right. */
static const char *seen(const char *text) {
    static char out[256];
    Uint32 letters[ORDER_MOST];
    Uint8 levels[ORDER_MOST];
    Uint16 place[ORDER_MOST];
    int count = order_find(text, letters, levels);
    order_turn(levels, count, place);
    char *end = out;
    for (int i = 0; i < count; i++) {
        end = SDL_UCS4ToUTF8(letters[place[i]], end);
    }
    *end = 0;
    return out;
}

/** @brief All the tests. */
int main(int argc, char **argv) {
    (void)argc, (void)argv;
    static const char *const SAID[][3] = {{"abc, 12!", "abc, 12!", "what goes from left to right stays as it is"},
        {"אבג", "גבא", "Hebrew is turned over"}, {"אב 125 גד", "דג 125 בא", "but its numbers are not"},
        {"אב 1,250.5$ גד", "דג 1,250.5$ בא", "with their commas and their money"},
        {"אב Level Up גד", "דג Level Up בא", "nor the names in other alphabets"},
        {"Level אב 3", "Level 3 בא", "nor a text in English with something in Hebrew"},
        {"אב (abc) ג!", "!ג )abc( בא", "brackets go together, and whoever draws them turns them over"},
        {"ab (אב) c", "ab (בא) c", "also the other way round"},
        {"בא 12-34", "12-34 אב", "a line between two numbers joins them"}};
    for (size_t i = 0; i < SDL_arraysize(SAID); i++) {
        bool good = !SDL_strcmp(seen(SAID[i][0]), SAID[i][1]);
        check(good, SAID[i][2]);
        if (!good) {
            printf("     %s\n", seen(SAID[i][0]));
        }
    }
    check(order_from_right("12 אב") && !order_from_right("a אב") && !order_from_right("12"),
        "a text starts where its first letter says");
    order_language("he");
    check(order_from_right("Steam אב") && !order_from_right("Steam"),
        "and in a game in Hebrew, from the right if it has any of its letters");
    order_language("en");
    char *long_one = SDL_malloc(ORDER_MOST * 2 + 3);
    for (int i = 0; i <= ORDER_MOST; i++) {
        SDL_memcpy(long_one + (size_t)i * 2, "א", 3);
    }
    Uint32 letters[ORDER_MOST];
    Uint8 levels[ORDER_MOST];
    check(!order_find(long_one, letters, levels), "one that is too long says so, and writes nothing out of its place");
    long_one[ORDER_MOST * 2] = 0;
    check(order_find(long_one, letters, levels) == ORDER_MOST, "and the longest one fits");
    SDL_free(long_one);
    return bad != 0;
}
