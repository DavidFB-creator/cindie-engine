/**
 * @file udp.h
 * @brief Datagrams: small letters that are sent to an address, and that can get lost, arrive twice or in another order. link.h puts it right.
 *
 * It uses nothing of the engine, so that the server can use it too. For now, only with IPv4.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/** The longest datagram that gets through nearly all networks without being cut, in bytes. */
#define UDP_MOST 1200

/** @brief Where somebody is. */
typedef struct {
    uint32_t ip; ///< as a number: 127.0.0.1 is 0x7F000001; 0 is nobody
    uint16_t port; ///< the door
} UdpAddress;

bool udp_start(void); ///< before anything else; false if the system has no network
void udp_stop(void); ///< at the end
/** Opens a door to listen at, and to send from; with 0, any that is free. With only_here, nobody outside this computer can get to it. -1 if it cannot. */
int64_t udp_open(uint16_t port, bool only_here);
void udp_close(int64_t door); ///< closes it
uint16_t udp_port(int64_t door); ///< which one it is, for those that were opened with 0
bool udp_send(
    int64_t door, UdpAddress to, const void *data, int size); ///< sends it; true does not mean that it arrives
/** The next one that has arrived, without waiting. How long it is, or 0 if there is none. */
int udp_receive(int64_t door, UdpAddress *from, void *data, int room);
bool udp_wait(
    int64_t door, int ms); ///< waits until something arrives, or that much time goes by; true if something has

/** Which address of this computer is used to get to another one: the one that the others of the same house see. Only its ip. */
UdpAddress udp_here(UdpAddress to);
/** A number that nobody can guess, from the system. False if it has none to give. */
bool udp_secret(uint64_t *out);
bool udp_same(UdpAddress a, UdpAddress b); ///< are they the same?
/** Reads "192.168.1.20:27440"; without a port, the one that is given. False if it is not an address. */
bool udp_read(const char *text, uint16_t port, UdpAddress *out);
void udp_write(UdpAddress address, char *out, int room); ///< the other way round; 22 letters are enough
/** The same with a name, such as "meet.example.org:27440". It asks somebody else, so it can take seconds: in a thread of its own. */
bool udp_find(const char *name, uint16_t port, UdpAddress *out);
