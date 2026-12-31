/**
 * @file udp.c
 * @brief Datagrams, on Windows and on Linux.
 */
#ifdef _WIN32
#define _CRT_RAND_S // for rand_s()
#else
#define _DEFAULT_SOURCE
#endif
#include "udp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef int socklen_t; ///< what Linux calls it
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#define closesocket close
#endif

/** @brief Before anything else. */
bool udp_start(void) {
#ifdef _WIN32
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
#else
    return true;
#endif
}

/** @brief At the end. */
void udp_stop(void) {
#ifdef _WIN32
    WSACleanup();
#endif
}

/** @brief An address, as the system wants it. */
static struct sockaddr_in to_system(UdpAddress a) {
    struct sockaddr_in s = {.sin_family = AF_INET, .sin_port = htons(a.port)};
    s.sin_addr.s_addr = htonl(a.ip);
    return s;
}

/** @brief The other way round. */
static UdpAddress from_system(const struct sockaddr_in *s) {
    return (UdpAddress){ntohl(s->sin_addr.s_addr), ntohs(s->sin_port)};
}

/** @brief Opens a door. */
int64_t udp_open(uint16_t port, bool only_here) {
    int64_t door = (int64_t)socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (door < 0) {
        return -1;
    }
    int yes = 1;
    setsockopt(door, SOL_SOCKET, SO_BROADCAST, (const char *)&yes, sizeof yes);
    struct sockaddr_in here = to_system((UdpAddress){only_here ? 0x7F000001 : 0, port});
    bool ok = bind(door, (struct sockaddr *)&here, sizeof here) == 0;
#ifdef _WIN32
    u_long now = 1;
    ok = ok && ioctlsocket(door, FIONBIO, &now) == 0;
    // without this, Windows closes the door when one of those we write to is not there
    DWORD out = 0;
    BOOL no = FALSE;
    WSAIoctl(door, _WSAIOW(IOC_VENDOR, 12), &no, sizeof no, NULL, 0, &out, NULL, NULL);
#else
    ok = ok && fcntl((int)door, F_SETFL, O_NONBLOCK) == 0;
#endif
    if (!ok) {
        closesocket(door);
        return -1;
    }
    return door;
}

/** @brief Closes it. */
void udp_close(int64_t door) {
    if (door >= 0) {
        closesocket(door);
    }
}

/** @brief Which door it is. */
uint16_t udp_port(int64_t door) {
    struct sockaddr_in s;
    socklen_t size = sizeof s;
    return getsockname(door, (struct sockaddr *)&s, &size) == 0 ? ntohs(s.sin_port) : 0;
}

/** @brief Sends it. */
bool udp_send(int64_t door, UdpAddress to, const void *data, int size) {
    struct sockaddr_in s = to_system(to);
    return size > 0 && size <= UDP_MOST && sendto(door, data, (size_t)size, 0, (struct sockaddr *)&s, sizeof s) == size;
}

/** @brief The next one that has arrived. What was too long, or somebody that is not there any more, is not for us: the next one. */
int udp_receive(int64_t door, UdpAddress *from, void *data, int room) {
    for (int tries = 0; tries < 64; tries++) {
        struct sockaddr_in s;
        socklen_t size = sizeof s;
        int got = (int)recvfrom(door, data, (size_t)room, 0, (struct sockaddr *)&s, &size);
        if (got > 0) {
            *from = from_system(&s);
            return got;
        }
#ifdef _WIN32
        int why = WSAGetLastError();
        if (got < 0 && why != WSAECONNRESET && why != WSAEMSGSIZE && why != WSAENETRESET) {
            return 0;
        }
#else
        if (got < 0) {
            return 0;
        }
#endif
    }
    return 0;
}

/** @brief Waits until something arrives. */
bool udp_wait(int64_t door, int ms) {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(door, &set);
    struct timeval time = {ms / 1000, (ms % 1000) * 1000};
    return select((int)door + 1, &set, NULL, NULL, &time) > 0;
}

/** @brief Which address of this computer is used to get to another one. Nothing is sent: the system only looks at which way it would go. */
UdpAddress udp_here(UdpAddress to) {
    UdpAddress here = {0, 0};
    int64_t door = (int64_t)socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    struct sockaddr_in there = to_system(to), s;
    socklen_t size = sizeof s;
    if (door >= 0 && connect(door, (struct sockaddr *)&there, sizeof there) == 0 &&
        getsockname(door, (struct sockaddr *)&s, &size) == 0) {
        here = from_system(&s);
    }
    udp_close(door);
    return here;
}

/** @brief A number that nobody can guess. */
bool udp_secret(uint64_t *out) {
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

/** @brief Are they the same? */
bool udp_same(UdpAddress a, UdpAddress b) {
    return a.ip == b.ip && a.port == b.port;
}

/** @brief Cuts "name:port" in two. False if the port is not one. */
static bool cut_port(const char *text, char *name, size_t room, uint16_t *port) {
    const char *colon = strrchr(text, ':');
    size_t n = colon ? (size_t)(colon - text) : strlen(text);
    if (!n || n >= room) {
        return false;
    }
    memcpy(name, text, n);
    name[n] = 0;
    if (colon) {
        char *end;
        long p = strtol(colon + 1, &end, 10);
        if (*end || end == colon + 1 || p < 1 || p > 65535) {
            return false;
        }
        *port = (uint16_t)p;
    }
    return true;
}

/** @brief Reads an address. */
bool udp_read(const char *text, uint16_t port, UdpAddress *out) {
    char name[64];
    struct in_addr ip;
    if (!cut_port(text, name, sizeof name, &port) || inet_pton(AF_INET, name, &ip) != 1) {
        return false;
    }
    *out = (UdpAddress){ntohl(ip.s_addr), port};
    return true;
}

/** @brief Writes an address. */
void udp_write(UdpAddress a, char *out, int room) {
    snprintf(
        out, (size_t)room, "%u.%u.%u.%u:%u", a.ip >> 24, (a.ip >> 16) & 255, (a.ip >> 8) & 255, a.ip & 255, a.port);
}

/** @brief Finds where a name is. */
bool udp_find(const char *text, uint16_t port, UdpAddress *out) {
    char name[256];
    struct addrinfo want = {.ai_family = AF_INET, .ai_socktype = SOCK_DGRAM}, *found = NULL;
    if (udp_read(text, port, out)) {
        return true;
    }
    if (!cut_port(text, name, sizeof name, &port) || getaddrinfo(name, NULL, &want, &found) != 0 || !found) {
        return false;
    }
    *out = from_system((struct sockaddr_in *)found->ai_addr);
    out->port = port;
    freeaddrinfo(found);
    return true;
}
