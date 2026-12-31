/**
 * @file net.h
 * @brief What all the modules that use the network need from the system, on Windows and on Linux. It goes first in a .c, before anything else.
 *
 * It uses nothing of the engine: the server of the online module is built with it, alone.
 */
#pragma once
#ifdef _WIN32
#ifndef _CRT_RAND_S
#define _CRT_RAND_S // for rand_s(), which has to be asked for before stdlib.h
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
typedef int socklen_t; ///< what Linux calls it
#undef near // from the Windows of thirty years ago: they would not let anything be called like this
#undef far
#else
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
/** What Windows calls it. */
#define closesocket close
#endif
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** @brief Before anything else; false if the system has no network. Each one needs its net_stop(). */
static inline bool net_start(void) {
#ifdef _WIN32
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
#else
    return true;
#endif
}

/** @brief At the end. */
static inline void net_stop(void) {
#ifdef _WIN32
    WSACleanup();
#endif
}

/** @brief From here on, this socket never makes anybody wait. False if it cannot be. */
static inline bool net_never_waits(int64_t door) {
#ifdef _WIN32
    u_long now = 1;
    return ioctlsocket((SOCKET)door, FIONBIO, &now) == 0;
#else
    return fcntl((int)door, F_SETFL, O_NONBLOCK) == 0;
#endif
}

/** @brief Has the last thing not been done only because it would have had to wait? */
static inline bool net_would_wait(void) {
#ifdef _WIN32
    return WSAGetLastError() == WSAEWOULDBLOCK;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
#endif
}

/** @brief A number that nobody can guess, from the system. False if it has none to give. */
static inline bool net_secret(uint64_t *out) {
#ifdef _WIN32
    unsigned int high, low;
    if (rand_s(&high) || rand_s(&low)) {
        return false;
    }
    *out = (uint64_t)high << 32 | low;
    return true;
#else
    FILE *f = fopen("/dev/urandom", "rb");
    bool ok = f && fread(out, sizeof *out, 1, f) == 1;
    if (f) {
        fclose(f);
    }
    return ok;
#endif
}

/** @brief Which ip of this computer is used to get to another one, as a number; 0 if there is no way. Nothing is sent: it is only looked up. */
static inline uint32_t net_here(uint32_t to) {
    uint32_t here = 0;
    int64_t door = (int64_t)socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    struct sockaddr_in there = {.sin_family = AF_INET, .sin_port = htons(9)}, mine;
    there.sin_addr.s_addr = htonl(to);
    socklen_t size = sizeof mine;
    if (door >= 0 && connect(door, (struct sockaddr *)&there, sizeof there) == 0 &&
        getsockname(door, (struct sockaddr *)&mine, &size) == 0) {
        here = ntohl(mine.sin_addr.s_addr);
    }
    if (door >= 0) {
        closesocket(door);
    }
    return here;
}
