/**
 * @file save.h
 * @brief Saved games: several of them, each one with a copy of the one before in case it gets broken.
 *
 * A game says once what has to be kept, in a list:
 *
 *     static const SaveField KEPT[] = {SAVE_WHOLE("coins", &coins, 0, 9999), SAVE_NUMBER("hero.x", &hero.x, 0, 9000),
 *         SAVE_FLAG("has_key", &has_key), SAVE_TEXT("name", name), SAVE_WHOLES("bag", bag, 0, THING_COUNT - 1)};
 *
 *     save_write(1, "Cave 3", KEPT, SDL_arraysize(KEPT));
 *     save_read(1, KEPT, SDL_arraysize(KEPT));
 *
 * It is a text, with a line for each thing, next to the settings: save1.txt. In another version of the game there can be more things, or
 * fewer: what is missing stays as it was, and what is not known any more is left out. What is read never goes out of its limits.
 */
#pragma once
#include <SDL3/SDL.h>
#include <stdbool.h>

/** The most saved games: from 0 to this, without counting it. A game can keep the 0 for what it saves on its own. */
#define SAVE_SLOTS 16
/** The longest thing that a saved game can say of itself, with its end. */
#define SAVE_SAYS 80

/** In a test the clock is not that of the computer: it starts here, in seconds, on 1 January 2027 at 12:00, and goes on with the pictures. */
#define SAVE_TEST_DAY 1798804800ll

/** @brief What a thing that is kept is. */
typedef enum { SAVES_WHOLE, SAVES_NUMBER, SAVES_FLAG, SAVES_TEXT } SaveKind;

/** @brief Something that is kept: it is made with one of the SAVE_ below. */
typedef struct {
    const char *name; ///< in the file, without spaces
    SaveKind kind; ///< what it is
    void *at; ///< where it is
    int count; ///< how many there are in a row; for a text, its bytes
    double low; ///< the least
    double high; ///< the most
} SaveField;

/** An int, between two. */
#define SAVE_WHOLE(name, at, low, high) {name, SAVES_WHOLE, at, 1, low, high}
/** An array of int. */
#define SAVE_WHOLES(name, array, low, high) {name, SAVES_WHOLE, array, (int)SDL_arraysize(array), low, high}
/** A float, between two. */
#define SAVE_NUMBER(name, at, low, high) {name, SAVES_NUMBER, at, 1, low, high}
/** An array of float. */
#define SAVE_NUMBERS(name, array, low, high) {name, SAVES_NUMBER, array, (int)SDL_arraysize(array), low, high}
/** A bool. */
#define SAVE_FLAG(name, at) {name, SAVES_FLAG, at, 1, 0, 1}
/** An array of bool, such as which doors are open. */
#define SAVE_FLAGS(name, array) {name, SAVES_FLAG, array, (int)SDL_arraysize(array), 0, 1}
/** A text, in an array of char. */
#define SAVE_TEXT(name, array) {name, SAVES_TEXT, array, (int)sizeof(array), 0, 0}

/** @brief What is known of a saved game without reading it whole. */
typedef struct {
    bool here; ///< there is one, and it can be read
    bool broken; ///< there is one, but neither it nor its copy can be read
    char says[SAVE_SAYS]; ///< what the game wrote about it
    SDL_Time when; ///< when it was saved; in a test, see SAVE_TEST_DAY
} SaveInfo;

/**
 * @brief Saves the game. The one that there was in that place stays as its copy.
 * @param slot in which place, from 0 to SAVE_SLOTS - 1
 * @param says what whoever plays will see to know which one it is, such as "Cave 3, 24 coins"
 * @param fields what is kept
 * @param count how many
 * @return false if it cannot be written, for example because the disk is full: then the one that there was is still good. It has to be said
 */
bool save_write(int slot, const char *says, const SaveField *fields, int count);
/** Reads it, or its copy if it is broken. False if there is none, and then nothing changes. */
bool save_read(int slot, const SaveField *fields, int count);
SaveInfo save_info(int slot); ///< what there is in a place
int save_changes(
    void); ///< how many times something has been saved or erased: for a screen that shows them, to know when to look again
bool save_erase(int slot); ///< it goes, and its copy too: ask before
