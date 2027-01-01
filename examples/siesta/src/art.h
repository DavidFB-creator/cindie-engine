/**
 * @file art.h
 * @brief The drawings of Siesta: an animated cartoon to play, and murals of blue tiles for what goes before and after.
 */
#pragma once
#include "rules.h"

enum {
    GROUND,
    GROUND_MARK,
    PATH,
    PATH_MARK,
    PATH_EDGE,
    WALL,
    WALL_SHADE,
    ROOF,
    ROOF_LINE,
    ROOF_SHADE,
    STRIPE,
    DARK,
    LEAF,
    LEAF_LIGHT,
    LEAF_DARK,
    TRUNK,
    RED,
    BLUE,
    YELLOW,
    SKIN,
    HAIR,
    WHITE,
    GREY,
    FRUIT,
    ROLES
};

/** @brief Each thing is drawn three times. */
/** @brief Each thing is drawn three times. */
typedef enum { PASS_SHADOW, PASS_LINE, PASS_FILL } ArtPass;

/** @brief Somebody who has just been made quiet: it lasts a moment, and it is where the joke is. */
typedef struct {
    bool here; ///< this one is in use
    bool bought; ///< he was paid to leave
    Noise kind; ///< who it was
    int which; ///< its number
    Vec2 at; ///< where
    float since; ///< seconds
} Gone;

enum { MOST_GONE = 48 };

extern Gone art_gone[MOST_GONE]; ///< those who have just been made quiet: main.c puts them here

Color art_color(int role); ///< the colour of something: GROUND, RED...
/** Gets ready a bit of what does not move, which is drawn once: call it while something else is seen. True when all of it is. */
bool art_ready(void);
void art_ground(void); ///< the floor and the streets
void art_people(float time, int hovered); ///< everything that stands, from the back to the front
void art_over(float time); ///< what goes over everybody: slippers, hearts, what is shouted
void art_guard_icon(Guard kind, int step, float x, float y, float grow, float time); ///< a guard, small, for the signs
void art_noise_icon(Noise kind, float x, float y, float grow, float time); ///< one who makes noise, small
void art_cat_icon(float x, float y, float grow, float time); ///< the cat, small
void art_bell(float x, float y, float grow, float swing); ///< a bell, turned by swing, in radians
void art_coin(float x, float y, float radius); ///< a coin
void art_mural(Stage stage, int stars, float since, float time); ///< in blue, to be painted on tiles
void art_words(float size, float x, float y, Align align, Color color, const char *text); ///< with an outline
extern float art_jolt; ///< how startled he has just been
