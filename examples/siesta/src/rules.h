/**
 * @file rules.h
 * @brief What happens in Siesta: who makes noise, who stops it, the coins and the sleep of grandpa. Nothing is drawn here.
 */
#pragma once
#include "graphics/gfx.h"
#include <stdbool.h>

enum { PLACES = 10, WAVES = 12, MOST = 96, MOST_SLIPPERS = 40, MOST_CATS = 4, WAY_POINTS = 76, MUSICIANS = 5 };

/** @brief Who stops the noise. */
typedef enum { GRANNY, FAN, SPRINKLER, CHAIRS, GUARDS } Guard;

/** @brief Each of them learns one of two trades: 0 is what it was, and then one or the other. */
typedef enum { PLAIN, FIRST, SECOND } Trade;

/** @brief Who makes it. */
typedef enum { KID, POT, MOSQUITO, SCOOTER, MELONS, GRINDER, MUSICIAN, NOISES } Noise;

/** @brief What the game is doing: the first screen, playing, and its three endings. */
typedef enum { ON_TITLE, ON_PLAY, ON_WOKEN, ON_FIVE, ON_COOL } Stage;

/** @brief What a guard is like, in each of its steps: new, better, and each of its two trades. */
typedef struct {
    int price; ///< in coins
    float reach; ///< how far it gets, in units
    float does; ///< damage, part of the speed that is taken away, or seconds that they chat
    float rests; ///< seconds between one time and the next
} Step;

/** @brief What each of those who make noise is like. */
typedef struct {
    float health; ///< how much has to be done to them to keep them quiet
    float speed; ///< units a second
    int wakes; ///< how much of the 100 of his sleep they take away if they get there
    int coins; ///< what they pay
    bool flies; ///< over the houses, and not along the street
    bool walks; ///< on foot, and so it stops to chat and to stroke a cat
} NoiseKind;

/** @brief A place where somebody can be put. */
typedef struct {
    bool here; ///< there is somebody
    Guard kind; ///< who
    int step; ///< 0, 1, and 2 or 3 for its trades
    float since; ///< seconds since it last did something
    float aim; ///< where it looks, in radians
    float born; ///< seconds since it came, or since it got better
    int spent; ///< all that has been paid for it
    int way; ///< of the chairs: which street they are in
    float far; ///< of the chairs: how far along it
} Place;

/** @brief Somebody who makes noise. */
typedef struct {
    bool here; ///< this one is in use
    Noise kind; ///< who
    int way; ///< from the left, 0, or from the right, 1
    int which; ///< its number in its wave: what it wears, or what it plays
    Vec2 at; ///< where
    float far; ///< how much of the street is behind, in units
    float side; ///< how far from the middle of the street, so that they do not go in a line
    float health; ///< what is left
    float full; ///< what it had
    bool potted; ///< it still has the pot on its head
    float held; ///< seconds that it is still stopped
    float chatted; ///< seconds until it wants to chat again
    float slow; ///< the part of its speed that is left
    float wet; ///< seconds since it was last wet
    float hit; ///< seconds since it was last hit
    float born; ///< seconds since it came
    float cold; ///< seconds that everything still hurts it more
    float pushed; ///< seconds that the wind still takes it back
} Someone;

/** @brief A slipper in the air. */
typedef struct {
    bool here; ///< this one is in use
    bool back; ///< it has already turned round
    Vec2 at; ///< where
    Vec2 from; ///< from where it was thrown
    Vec2 to; ///< where it turns round
    int goes_to; ///< whom it follows
    int step; ///< that of the granny who threw it
    float damage; ///< what it does
    float turned; ///< how much it has turned, in radians
    Uint64 touched[2]; ///< whom it has already hit
} Slipper;

/** @brief A cat that has been left in the street. */
typedef struct {
    bool here; ///< this one is in use
    Vec2 at; ///< where
    float since; ///< seconds since it was left
    int strokes; ///< how many more can stop
} Cat;

/** @brief All that changes in a game. */
typedef struct {
    Stage stage; ///< what is being done
    Place places[PLACES]; ///< who is in each place
    Someone noises[MOST]; ///< those who make noise
    Slipper slippers[MOST_SLIPPERS]; ///< what is in the air
    Cat cats[MOST_CATS]; ///< the cats
    int wave; ///< how many have begun
    int out; ///< how many letters of this one have been read
    float until_next; ///< seconds until the next one begins on its own, or -1
    float since_out; ///< seconds since the last one came out
    int coins; ///< what there is to spend
    int sleep; ///< his sleep, from 100 to 0
    int stopped; ///< how many have been made quiet
    int stars; ///< at the end, from 0 to 3
    float cat_in; ///< seconds until a cat can be left again
    float bells_in; ///< seconds until the bells can ring again
    float bells; ///< seconds that they are still ringing
    float played; ///< seconds
    float since_stage; ///< seconds since the stage changed
    float since_woken; ///< seconds since somebody last got there
} Siesta;

/** @brief Something that has just happened, so that it can be heard and seen. */
typedef enum {
    DID_THROW,
    DID_HIT,
    DID_POT,
    DID_STOP,
    DID_WET,
    DID_CHAT,
    DID_STROKE,
    DID_EAT,
    DID_WAKE,
    DID_HUSH,
    DID_WAVE,
    DID_CAT,
    DID_BELLS,
    DID_GUST,
    DID_BUY,
    DID_END
} Did;

extern Siesta now; ///< the game that is being played
extern const Step STEPS[GUARDS][4]; ///< the numbers of each guard
extern const NoiseKind NOISE_KINDS[NOISES]; ///< the numbers of each noise
extern const Vec2 SPOTS[PLACES]; ///< where each place is
extern const Vec2 BED; ///< where he sleeps
/** Who wants to know what happens: what, where, who and something more, that depends on what it is. */
extern void (*rules_tell)(Did what, Vec2 where, int which, int more);

/** What the air conditioning costs, in coins. */
#define COOL_PRICE 700
/** What a melon costs. */
#define MELON_PRICE 35
/** Seconds between one cat and the next. */
#define CAT_RESTS_S 14.f
/** Seconds until the bells can ring again. */
#define BELLS_REST_S 70.f
/** Seconds from when the last one of a wave comes out until the next wave. */
#define WAIT_S 20.f

void siesta_begin(void); ///< a new game
void siesta_step(float dt); ///< what happens in this time, in seconds: 1 / 30 at most
bool siesta_build(int place, Guard kind); ///< puts somebody in a place; false if it is taken, or if it cannot be paid
bool siesta_improve(int place, int trade); ///< trade is 1 or 2 when it has to be chosen
int siesta_cost(int place, int trade); ///< of the next step, or 0 if there is none
int siesta_back(int place); ///< what is given back for it: all of it before the first wave
void siesta_sell(int place); ///< takes it away, and gives that back
float siesta_crowd(Guard kind); ///< how much slower these are for being too many: 1 is as usual
bool siesta_can_call(void); ///< have all of this wave come out, and is there another one?
void siesta_call(void); ///< the next wave, now: each second that was left is a coin
bool siesta_cat(Vec2 where); ///< leaves a cat in the street, as near as it can; false if it is too soon
bool siesta_bells(void); ///< rings the bells; false if it is too soon
bool siesta_melon(int which); ///< buys a melon from whoever sells them, and he leaves
bool siesta_cool(void); ///< buys the air conditioning, and wins
Vec2 way_at(int way, float far); ///< a point of a street, from how far along it is
float way_length(int way); ///< how long a street is, in units
float way_nearest(Vec2 from, int *way, float *off); ///< how far along, on which one, and how far from it
int wave_count(int wave, Noise kind, int way); ///< how many of these come in a wave, from a side, or from both with -1
int wave_size(int wave); ///< how many letters a wave has
