/**
 * @file link.h
 * @brief A connection between two, over datagrams that get lost: what is sent for sure arrives always, once and in order.
 *
 * It sends nothing on its own: it gives the packets, and is given those that arrive. So it can be tested without a network, losing as many
 * as one wants.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/** The longest message that can be sent for sure, in bytes. It is cut in pieces, and put together again. */
#define LINK_LONG 32768
/** The longest one that can be sent without being sure. */
#define LINK_SHORT 1000

/** @brief A connection. */
typedef struct Link Link;

Link *link_new(void); ///< a new one, or NULL if there is no memory
void link_free(Link *link); ///< gives its memory back
/**
 * @brief Leaves a message to be sent.
 * @param link the connection
 * @param data what it says
 * @param size how long it is, in bytes
 * @param sure true if it has to arrive always and in order, such as a move or a chat; false for what is only good for a moment, such as
 *   where somebody is: if it gets lost, the next one is better than sending it again
 * @return false if it is too long, or there are so many waiting that the other one must be gone
 */
bool link_send(Link *link, const void *data, int size, bool sure);
/** The next message that has arrived: how long it is, or 0 if there is none. `sure` says how it was sent, and can be NULL. */
int link_receive(Link *link, void *data, int room, bool *sure);
/** The next packet that has to go now, or 0 if there is none. Call it until there are no more, in every picture. */
int link_pack(Link *link, uint8_t *packet, int room);
bool link_unpack(Link *link, const uint8_t *packet, int size); ///< a packet has arrived; false if it makes no sense
void link_time(Link *link, float dt); ///< time goes by, in seconds
float link_ping(const Link *link); ///< seconds that it takes to go and come back
float link_quiet(const Link *link); ///< seconds since anything has arrived
int link_waiting(
    const Link *link); ///< pieces that have been sent for sure and nobody has said yet that they have arrived
