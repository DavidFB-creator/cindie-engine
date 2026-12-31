/**
 * @file meet.h
 * @brief What a game and the server where people meet say to each other. The server only introduces them: they play directly, or through it
 *   if there is no other way.
 *
 * Each packet is MEET_MARK and a text, with its fields separated by tabs. The first thing is to ask for a cookie, which proves that whoever
 * writes is where they say; it goes in all that comes after.
 *
 *   HI                                                  -> COOKIE c
 *   OPEN c game version name count most open local      -> ROOM code         (again every MEET_BEAT_S, or it is forgotten)
 *   SHUT c
 *   FIND c game version code local                      -> HOST address local route | NONE        and to the host: COMES address local route
 *   QUICK c game version local                          -> the same, with any that is open and has room
 *   LIST c game version                                 -> ROOMS, and a line for each one: code name count most
 *
 * If local is "-", that one hides: neither of the two is told where the other is, and all goes through the server.
 *
 * A packet that goes through the server is RELAY_MARK, the eight bytes of the route, and what it was going to say.
 */
#pragma once

/** What the packets with a text start with. */
#define MEET_MARK 'M'
/** What starts those that go through the server. */
#define RELAY_MARK 'R'
/** The door of the server, if another one is not said. */
#define MEET_PORT 27450
/** Seconds between two times that a host says that it is still there. */
#define MEET_BEAT_S 5
/** Letters of the code of a room. */
#define CODE_LONG 5
/** The letters that there can be: without those that look like others. */
#define CODE_LETTERS "ABCDEFGHJKMNPQRSTUVWXYZ23456789"
/** The shortest that a question can be: so that nobody can make the server shout at somebody else. */
#define MEET_LEAST 64
/** Letters of the name of a room or of a player. */
#define NAME_LONG 24
