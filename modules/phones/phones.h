/**
 * @file phones.h
 * @brief Phones as gamepads: whoever is in the same house opens an address, and plays with their own phone. Nothing is installed.
 *
 * Or they point their camera at the code of phones_draw_code(), which is the same address.
 *
 * The game itself gives the page, so there is no server of anybody. Each phone shows only what is needed at each moment, which the game says
 * with phones_show(): a stick, some buttons, things to choose or a place to write in. What everybody looks at goes on the big screen.
 *
 * It only works in the same network, and it is not encrypted, so nothing secret should be asked for. If a phone sleeps or loses the
 * connection, it comes back on its own to the same place.
 */
#pragma once
#include "graphics/gfx.h"
#include <stdbool.h>
#include <stdint.h>

/** The most phones at once. */
#define PHONES_MOST 16
/** The most buttons beside the stick. */
#define PHONE_BUTTONS 4
/** The most things to choose from. */
#define PHONE_CHOICES 8
/** The door, if another one is not said. */
#define PHONES_PORT 27480

/** @brief How the game wants them. */
typedef struct {
    const char *title; ///< the name of the game, as it is seen on the phones
    int most; ///< how many can play; 8 if it is not said
    uint16_t port; ///< PHONES_PORT if it is not said
    bool only_here; ///< for tests: only for this computer
} PhonesSetup;

/** @brief What a phone shows. All of it can be left out. The texts are copied. */
typedef struct {
    const char *
        says; ///< a short sentence, such as "It is your turn"; it can change while they play, and they do not notice in their thumbs
    bool stick; ///< a stick for the left thumb, wherever it is put
    const char *buttons[PHONE_BUTTONS]; ///< what the buttons for the right thumb say; NULL for none
    const char *choices[PHONE_CHOICES]; ///< big buttons, to choose one; NULL for none
    bool writes; ///< a place to write in
    int question; ///< another number for each question, if what can be chosen is always the same, such as yes and no: an answer that comes late is not for the next one
} PhoneScreen;

/** @brief Somebody with a phone. */
typedef struct {
    bool here; ///< they are playing
    bool away; ///< the phone has been lost for a moment: their place is kept
    char name[25]; ///< what they are called; it can be empty
    Vec2 stick; ///< where they push: from -1 to 1 each way, and never longer than 1
    bool down[PHONE_BUTTONS]; ///< each button is held
    bool pressed[PHONE_BUTTONS]; ///< it has just been pressed
    int chosen; ///< which choice has just been pressed, or -1
    char wrote[121]; ///< what they have just written, or ""
} Phone;

/** @brief All of them. */
typedef struct Phones Phones;

Phones *phones_new(const PhonesSetup *setup); ///< from here on they can come; NULL if there is no network
void phones_free(Phones *phones); ///< they are told that it is over
void phones_update(Phones *phones, float dt); ///< once per picture, with input.dt, before looking at them
const char *phones_address(
    const Phones *phones); ///< what has to be opened on the phone, such as "http://192.168.1.20:27480/K7MPQ"
/**
 * @brief Draws the address as a code that the camera of a phone reads. Always dark over light, which is what all of them understand.
 * @param phones all of them
 * @param area where; it is square, and goes in the middle. From two metres away, 250 units are enough
 */
void phones_draw_code(const Phones *phones, Rect area);
const Phone *phones_player(
    const Phones *phones, int player); ///< one of them, from 0 to PHONES_MOST - 1; each one keeps their number
int phones_count(const Phones *phones); ///< how many are playing
void phones_show(Phones *phones, int player,
    const PhoneScreen *screen); ///< what one of them sees; it can be called in every picture
void phones_color(
    Phones *phones, int player, Color color); ///< of what colour their phone is, the same as theirs on the big screen
void phones_buzz(Phones *phones, int player, int ms); ///< shakes a phone for a moment; an iPhone does not do it
void phones_drop(Phones *phones, int player); ///< somebody does not play any more
