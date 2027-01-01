/**
 * @file own_texts.h
 * @brief What the screens of the engine say, such as the options, in the languages that it knows.
 *
 * A game can say any of them in its own way, or in another language, with its key in assets/lang: `own.options = Settings`.
 */
#pragma once

/** @brief Each of the texts. */
typedef enum {
    OWN_OPTIONS,
    OWN_EFFECTS,
    OWN_MUSIC,
    OWN_FULL_SCREEN,
    OWN_CALM,
    OWN_LANGUAGE,
    OWN_SMOOTH,
    OWN_DONE,
    OWN_CONTROLS,
    OWN_MONO,
    OWN_KEYBOARD,
    OWN_GAMEPAD,
    OWN_PRESS_ONE,
    OWN_VIBRATION,
    OWN_PRESS_ONCE,
    OWN_AS_BEFORE,
    OWN_UP,
    OWN_DOWN,
    OWN_LEFT,
    OWN_RIGHT,
    OWN_SAVES,
    OWN_EMPTY,
    OWN_BROKEN,
    OWN_ERASE,
    OWN_SURE,
    OWN_BACK,
    OWN_CARD_GONE,
    OWN_FILES_MISSING,
    OWN_COUNT
} OwnText;

const char *text_own(
    OwnText which); ///< what it says in the language of the player; in English if the engine does not know it
