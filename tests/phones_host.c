/**
 * @file phones_host.c
 * @brief A game that does only what tests/phones_test.py tells it in its input: "go N" lets N pictures go by and says what each phone has
 * done since the last time, "says TEXT", "stick 1", "buttons A,B", "choices A,B", "writes 1" and "question N" change what they see. The first line is the title.
 */
#include "phones/phones.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

/** How many phones there can be. */
#define MOST 3

/** @brief Cuts a text by its commas. */
static void cut(char *text, const char **list, int most) {
    for (int i = 0; i < most; i++) {
        char *comma = text ? strchr(text, ',') : NULL;
        list[i] = text && *text ? text : NULL;
        if (comma) {
            *comma++ = 0;
        }
        text = comma;
    }
}

/** @brief Lets some pictures go by, and says in a line what has happened. */
static void go(Phones *phones, const PhoneScreen *screen, int pictures) {
    int chosen[MOST] = {-1, -1, -1}, pressed[MOST] = {0};
    char wrote[MOST][121] = {""};
    for (int k = 0; k < pictures; k++) {
        phones_update(phones, 1 / 60.f);
        for (int i = 0; i < MOST; i++) {
            const Phone *p = phones_player(phones, i);
            chosen[i] = p->chosen >= 0 ? p->chosen : chosen[i];
            pressed[i] += p->pressed[0];
            if (p->wrote[0]) {
                SDL_strlcpy(wrote[i], p->wrote, sizeof wrote[i]);
            }
            phones_show(phones, i, screen);
        }
        SDL_Delay(1);
    }
    for (int i = 0; i < MOST; i++) {
        const Phone *p = phones_player(phones, i);
        printf("%d|%d|%.2f|%d|%d|%d|%s|%s\t", p->here, p->away, (double)p->stick.x, p->down[0], pressed[i], chosen[i],
            wrote[i], p->name);
    }
    printf("\n");
    fflush(stdout);
}

/** @brief It listens until there is nothing else to do. */
int main(void) {
    static char line[4000], says[3000], buttons[200], choices[200];
    if (!fgets(line, sizeof line, stdin)) { // not as an argument, which Windows gives without all its letters
        return 1;
    }
    line[strcspn(line, "\r\n")] = 0;
    Phones *phones = phones_new(&(PhonesSetup){.title = line, .most = MOST, .port = 27490, .only_here = true});
    if (!phones) {
        return 1;
    }
    PhoneScreen screen = {.says = says};
    printf("%s\n", phones_address(phones));
    fflush(stdout);
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\r\n")] = 0;
        char *rest = strchr(line, ' ');
        rest = rest ? rest + 1 : line + strlen(line);
        if (!strncmp(line, "go", 2)) {
            go(phones, &screen, SDL_atoi(rest));
        } else if (!strncmp(line, "says", 4)) {
            SDL_strlcpy(says, rest, sizeof says);
        } else if (!strncmp(line, "stick", 5)) {
            screen.stick = *rest == '1';
        } else if (!strncmp(line, "writes", 6)) {
            screen.writes = *rest == '1';
        } else if (!strncmp(line, "question", 8)) {
            screen.question = SDL_atoi(rest);
        } else if (!strncmp(line, "buttons", 7)) {
            SDL_strlcpy(buttons, rest, sizeof buttons);
            cut(buttons, screen.buttons, PHONE_BUTTONS);
        } else if (!strncmp(line, "choices", 7)) {
            SDL_strlcpy(choices, rest, sizeof choices);
            cut(choices, screen.choices, PHONE_CHOICES);
        }
    }
    phones_free(phones);
    return 0;
}
