/**
 * @file online.h
 * @brief To play with others. One of the players is the host, and the others connect to them: there is no need of any server.
 *
 * To get in there is: an address, the rooms of the same network and, if the game says where a server is (see server/), a code, a list of
 * open rooms and a quick match. No server comes with the engine: OnlineSetup.server is empty until a game puts its own.
 *
 * What the players say to each other goes closed, with keys that are new each time: whoever is on the way, also the server, only sees that
 * something goes by. The names of the rooms and their codes do not. And what arrives has been sent by somebody else's computer: look at it
 * before believing it.
 */
#pragma once
#include "meet.h"
#include "udp.h"
#include <stdbool.h>

/** The most players that there can be in a room, with the host. */
#define ONLINE_MOST 16
/** To send something to all the others. */
#define ONLINE_ALL (-1)
/** The longest message, in bytes, if it is for sure. It goes in pieces of 1000, and up to 256 pieces can be waiting for each player. */
#define ONLINE_LONG 32000
/** The longest one if it is not. */
#define ONLINE_SHORT 990
/** The door of the host, if another one is not said. */
#define ONLINE_PORT 27440

/** @brief How the game wants it. Only game and version are needed. */
typedef struct {
    const char *game; ///< the same as Game.id: only those of the same game see each other
    const char *version; ///< the same as Game.version: two that are different do not get in together
    const char *name; ///< what the player is called
    int most; ///< how many fit in a room, with the host; 2 if it is not said
    uint16_t port; ///< the door of the host; ONLINE_PORT if it is not said
    const char *server; ///< where the server of this game is, such as "meet.example.org"; NULL if it has none
    bool
        hides; ///< the others are not told where the player is: all goes through the server, which is slower. It is good with strangers
    bool only_here; ///< for tests: only with games of this same computer
    float loses; ///< for tests: how many packets get lost on purpose, from 0 to 1
} OnlineSetup;

/** @brief What is going on. */
typedef enum {
    ONLINE_OFF, ///< nothing: neither in a room nor going to one
    ONLINE_JOINING, ///< on the way to a room
    ONLINE_IN, ///< in a room
} OnlineState;

/** @brief Why one is not in a room any more, or could not get in. */
typedef enum {
    ONLINE_FINE, ///< nothing has gone wrong
    ONLINE_NO_ANSWER, ///< nobody is there, or something does not let them through
    ONLINE_NO_ROOM, ///< there is no room with that code, or none that is open
    ONLINE_FULL, ///< nobody else fits
    ONLINE_OTHER_VERSION, ///< they have another version of the game
    ONLINE_NO_SERVER, ///< the server does not answer, or the game has none
    ONLINE_HOST_LEFT, ///< the host has closed the room
    ONLINE_KICKED, ///< the host has put them out
    ONLINE_CUT, ///< nothing has arrived for a while
} OnlineWhy;

/** @brief One of those who play. */
typedef struct {
    bool here; ///< somebody is in this place
    char name[NAME_LONG + 1]; ///< what they are called
    float
        ping; ///< seconds to go to them and come back: the host knows that of all, and the others only that of the host
} OnlinePlayer;

/** @brief A room that can be entered. */
typedef struct {
    char name[NAME_LONG + 1]; ///< what it is called
    char code[CODE_LONG + 1]; ///< its code, if it has one
    UdpAddress address; ///< where it is, if it is in the same network
    bool near; ///< it is in the same network
    int count; ///< how many there are
    int most; ///< how many fit
    float seen; ///< seconds since it was heard of
} OnlineRoom;

/** @brief All of it. */
typedef struct Online Online;

Online *online_new(const OnlineSetup *setup); ///< gets ready; NULL if there is no network
void online_free(Online *online); ///< leaves, and gives its memory back
void online_name(Online *online, const char *name); ///< what the player is called, from the next room that they go to
void online_update(Online *online, float dt); ///< once per picture, with input.dt, before online_receive()

bool online_host(Online *online, const char *name,
    bool open); ///< opens a room; if it is open it is seen in the lists, and if not, one needs its code or its address
void online_join(
    Online *online, const char *address); ///< goes to an address, such as "192.168.1.20" or "play.example.org:27440"
void online_join_code(Online *online, const char *code); ///< goes to the room with that code; it needs a server
void online_join_room(Online *online, const OnlineRoom *room); ///< goes to one of online_rooms()
void online_quick(Online *
        online); ///< goes to any open room with a free place; it needs a server. With ONLINE_NO_ROOM, the usual is to open one
void online_look(
    Online *online, bool looks); ///< starts to look for rooms, in the same network and in the server, or stops
int online_rooms(const Online *online, const OnlineRoom **rooms); ///< how many have been found, and which
void online_leave(Online *online); ///< leaves; if it is the host, the room is closed
void online_kick(Online *online, int player); ///< the host puts somebody out

OnlineState online_state(const Online *online); ///< what is going on
OnlineWhy online_why(const Online *online); ///< why it is ONLINE_OFF
bool online_is_host(const Online *online); ///< is this one the host?
int online_me(const Online *online); ///< which player this one is: 0 is always the host
const OnlinePlayer *online_player(const Online *online, int player); ///< one of them, from 0 to ONLINE_MOST - 1
int online_count(const Online *online); ///< how many there are
const char *online_code(
    const Online *online); ///< the code of the room, or "" if there is no server or it has not answered yet
void online_address(const Online *online, char *out,
    int room); ///< where the others of the same network can join, to show it; with only_here, those of this computer

/**
 * @brief Sends a message.
 * @param online all of it
 * @param to a player, or ONLINE_ALL
 * @param data what it says
 * @param size how long it is, in bytes: up to ONLINE_LONG, or ONLINE_SHORT if it is not sure
 * @param sure true if it has to arrive always and in order; false for what is only good for a moment, such as where somebody is
 * @return false if it could not be sent. For all of them and sure, one that does not keep up is cut, and the others get it. What is said and has not
 *   arrived when the room is left can get lost: to be sure, wait for an answer
 */
bool online_send(Online *online, int to, const void *data, int size, bool sure);
/**
 * The next message that has arrived: how long it is, or 0 if there is none. `from` is the player that has sent it, which cannot be faked.
 * What is given has to be as big as the longest message of the game: one that does not fit is thrown away.
 */
int online_receive(Online *online, int *from, void *data, int room);
