/**
 * @file meet.c
 * @brief The server where people meet, for whoever wants to have one: rooms with a code, a list of the open ones, and quick matches.
 *
 * It introduces two players so that they talk directly. If their routers do not let them, what they say goes through here. It does not play,
 * it does not know what they say, and it keeps nothing: if it is closed, only the rooms are lost.
 *
 *   meet [PORT] [here]
 *
 * With "here" it is only for this computer, to try it.
 */
#include "../meet.h"
#include "../udp.h"
#ifdef _WIN32
#include <windows.h>
#endif
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/** Packets that are answered before looking at whether it has to close. */
#define AT_ONCE 1000
/** The most rooms at once. */
#define MAX_ROOMS 4096
/** The most pairs that talk through here. */
#define MAX_ROUTES 8192
/** The most rooms from the same address, which can be a house or a whole school. */
#define HOUSE_ROOMS 40
/** Seconds that a room is waited for. */
#define ROOM_S 16
/** Seconds that a pair is, with nobody saying anything. */
#define ROUTE_S 40
/** Bytes a second that a pair can send through here. */
#define ROUTE_BYTES 128000
/** Questions a second from the same address. */
#define HOUSE_ASKS 60
/** How many addresses are looked at. */
#define HOUSES 4096
/** Fields of a question, at most. */
#define FIELDS 10

/** @brief Seconds, of a clock that only goes forwards: that of the wall can be put back, and then the rooms that are gone would stay. */
static time_t seconds_now(void) {
#ifdef _WIN32
    return (time_t)(GetTickCount64() / 1000) + 1000;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + 1000;
#endif
}

/** @brief A room. */
typedef struct {
    bool here; ///< this place is taken
    bool open; ///< it is seen in the list
    char code[CODE_LONG + 1]; ///< what is told to the friends
    char game[40]; ///< of which game
    char version[24]; ///< and which version: two that are different do not understand each other
    char name[NAME_LONG + 1]; ///< what it is called
    int count; ///< how many there are
    int most; ///< how many fit
    UdpAddress host; ///< where it is seen from outside
    UdpAddress local; ///< where it is seen from its own house
    bool hides; ///< it does not want anybody to know where it is
    time_t seen; ///< the last time that it has said that it is there
} Room;

/** @brief Two that talk through here. */
typedef struct {
    uint64_t number; ///< which one; 0 if this place is free
    UdpAddress a; ///< one of them
    UdpAddress b; ///< the other
    time_t seen; ///< the last time that they said something
    time_t second; ///< which second the bytes are of
    int bytes; ///< how many in it
} Route;

/** @brief How many questions have come from an address. */
typedef struct {
    uint32_t ip; ///< which one
    time_t second; ///< in which second
    int asks; ///< how many
} House;

static Room rooms[MAX_ROOMS]; ///< all of them
static Route routes[MAX_ROUTES]; ///< the same
static House houses[HOUSES]; ///< the same
static int64_t door; ///< where it listens
static uint64_t secret[2]; ///< what only this server knows: the cookies are made with it
static uint64_t given; ///< how many numbers it has given
static volatile sig_atomic_t closes; ///< it has been asked to close

/** @brief Turns the bits of a number round. */
static uint64_t turned(uint64_t x, int by) {
    return x << by | x >> (64 - by);
}

/** @brief One turn of SipHash. */
static void sip_turn(uint64_t v[4]) {
    v[0] += v[1], v[2] += v[3];
    v[1] = turned(v[1], 13) ^ v[0], v[3] = turned(v[3], 16) ^ v[2];
    v[0] = turned(v[0], 32);
    v[2] += v[1], v[0] += v[3];
    v[1] = turned(v[1], 17) ^ v[2], v[3] = turned(v[3], 21) ^ v[0];
    v[2] = turned(v[2], 32);
}

/** @brief SipHash-2-4 of two numbers: without the secret, seeing many of its answers does not help to know the next one. */
static uint64_t signed_with_secret(uint64_t a, uint64_t b) {
    uint64_t v[4] = {secret[0] ^ 0x736F6D6570736575ull, secret[1] ^ 0x646F72616E646F6Dull,
        secret[0] ^ 0x6C7967656E657261ull, secret[1] ^ 0x7465646279746573ull};
    const uint64_t words[3] = {a, b, 16ull << 56};
    for (int i = 0; i < 3; i++) {
        v[3] ^= words[i];
        sip_turn(v), sip_turn(v);
        v[0] ^= words[i];
    }
    v[2] ^= 0xFF;
    sip_turn(v), sip_turn(v), sip_turn(v), sip_turn(v);
    return v[0] ^ v[1] ^ v[2] ^ v[3];
}

/** @brief A number that cannot be guessed. */
static uint64_t any_number(void) {
    uint64_t v = signed_with_secret(++given, 1);
    return v ? v : 1;
}

/** @brief The cookie of an address, in this minute or in the one before. */
static uint64_t cookie_of(UdpAddress who, time_t now, int before) {
    return signed_with_secret((uint64_t)who.ip << 16 | who.port, (uint64_t)(now / 60 - before) << 8 | 2);
}

/** @brief Answers. */
static void say(UdpAddress to, const char *text) {
    char packet[UDP_MOST];
    int n = snprintf(packet, sizeof packet, "%c%s", MEET_MARK, text);
    udp_send(door, to, packet, n < (int)sizeof packet ? n : (int)sizeof packet - 1);
}

/** @brief Has this address asked too much in this second? */
static bool too_much(UdpAddress who, time_t now) {
    House *h = &houses[signed_with_secret(who.ip, 3) % HOUSES];
    if (h->ip != who.ip || h->second != now) {
        *h = (House){who.ip, now, 0};
    }
    return ++h->asks > HOUSE_ASKS;
}

/** @brief Is the room still there? */
static bool alive(const Room *r, time_t now) {
    return r->here && now - r->seen <= ROOM_S;
}

/** @brief A code that nobody has. */
static void new_code(char *code, time_t now) {
    for (bool taken = true; taken;) {
        uint64_t v = any_number();
        for (int i = 0; i < CODE_LONG; i++) {
            code[i] = CODE_LETTERS[v % (sizeof CODE_LETTERS - 1)];
            v /= sizeof CODE_LETTERS - 1;
        }
        code[CODE_LONG] = 0;
        taken = false;
        for (int i = 0; i < MAX_ROOMS; i++) {
            taken = taken || (alive(&rooms[i], now) && !strcmp(rooms[i].code, code));
        }
    }
}

/** @brief Copies a text, without what could break the list. */
static void copy(char *to, size_t room, const char *from) {
    size_t n = 0;
    for (; from[n] && n + 1 < room; n++) {
        to[n] = (unsigned char)from[n] < 32 ? ' ' : from[n];
    }
    to[n] = 0;
}

/** @brief Can this address only be of somebody's house, or of the net of their company? */
static bool of_a_house(uint32_t ip) {
    return ip >> 24 == 10 || ip >> 20 == 0xAC1 || ip >> 16 == 0xC0A8 || ip >> 16 == 0xA9FE || ip >> 22 == 0x191;
}

/** @brief Where somebody says that they are inside their house. It is told to others, who send there: if it could be anywhere, it would be
 * a way to make them bother whoever one wants. */
static UdpAddress local_of(const char *text, UdpAddress who) {
    UdpAddress local;
    return udp_read(text, who.port, &local) &&
                   (of_a_house(local.ip) || local.ip == who.ip || (local.ip >> 24 == 127 && who.ip >> 24 == 127))
               ? local
               : who;
}

/** @brief Somebody opens a room, or says that it is still there. */
static void open_room(UdpAddress who, char **f, time_t now) {
    Room *mine = NULL, *free_one = NULL;
    int house = 0;
    for (int i = 0; i < MAX_ROOMS; i++) {
        Room *r = &rooms[i];
        if (!alive(r, now)) {
            r->here = false;
            free_one = free_one ? free_one : r;
        } else if (udp_same(r->host, who)) {
            mine = r;
        } else {
            house += r->host.ip == who.ip;
        }
    }
    if (!mine) {
        if (!free_one || house >= HOUSE_ROOMS) {
            say(who, "FULL");
            return;
        }
        mine = free_one;
        *mine = (Room){.here = true, .host = who};
        new_code(mine->code, now);
    }
    copy(mine->game, sizeof mine->game, f[2]);
    copy(mine->version, sizeof mine->version, f[3]);
    copy(mine->name, sizeof mine->name, f[4]);
    mine->count = atoi(f[5]) & 63;
    mine->most = atoi(f[6]) & 63;
    mine->open = f[7][0] == '1';
    mine->hides = f[8][0] == '-';
    mine->local = local_of(f[8], who);
    mine->seen = now;
    char text[32];
    snprintf(text, sizeof text, "ROOM\t%s", mine->code);
    say(who, text);
}

/** @brief A way through here for two. The one that nobody has used for the longest time leaves its place. */
static uint64_t new_route(UdpAddress a, UdpAddress b, time_t now) {
    uint64_t number = any_number();
    Route *best = &routes[0];
    for (int i = 0; i < MAX_ROUTES; i++) {
        Route *r = &routes[i];
        if (r->number && udp_same(r->a, a) && udp_same(r->b, b)) { // they had one
            r->seen = now;
            return r->number;
        }
        if (!r->number || now - r->seen > ROUTE_S) {
            best = r;
            best->number = 0;
            break;
        }
        best = r->seen < best->seen ? r : best;
    }
    *best = (Route){.number = number, .a = a, .b = b, .seen = now};
    return number;
}

/** @brief Tells one of them where the other one is, or only the way through here if any of the two hides. */
static void tell_where(
    UdpAddress to, const char *word, UdpAddress outside, UdpAddress local, uint64_t route, bool hides) {
    char a[24] = "-", b[24] = "-", text[128];
    if (!hides) {
        udp_write(outside, a, sizeof a);
        udp_write(local, b, sizeof b);
    }
    snprintf(text, sizeof text, "%s\t%s\t%s\t%016llx", word, a, b, (unsigned long long)route);
    say(to, text);
}

/** @brief Tells two of them where the other one is. */
static void introduce(UdpAddress who, const char *local, const Room *r, time_t now) {
    UdpAddress mine = local_of(local, who);
    uint64_t route = new_route(r->host, who, now);
    bool hides = r->hides || local[0] == '-';
    tell_where(who, "HOST", r->host, r->local, route, hides);
    tell_where(r->host, "COMES", who, mine, route, hides);
}

/** @brief Somebody looks for a room by its code or, without one, for any that is open. */
static void find_room(
    UdpAddress who, const char *game, const char *version, const char *code, const char *local, time_t now) {
    const Room *found = NULL;
    int seen = 0;
    for (int i = 0; i < MAX_ROOMS; i++) {
        const Room *r = &rooms[i];
        if (!alive(r, now) || udp_same(r->host, who) || strcmp(r->game, game) || strcmp(r->version, version)) {
            continue;
        }
        if (code ? !strcmp(r->code, code) : r->open && r->count < r->most && any_number() % (uint64_t)++seen == 0) {
            found = r;
        }
    }
    if (found) {
        introduce(who, local, found, now);
    } else {
        say(who, "NONE");
    }
}

/** @brief The rooms that are open, as many as fit. */
static void list_rooms(UdpAddress who, const char *game, const char *version, time_t now) {
    char text[UDP_MOST - 100];
    int n = snprintf(text, sizeof text, "ROOMS"), from = (int)(any_number() % MAX_ROOMS);
    for (int k = 0; k < MAX_ROOMS; k++) { // from any of them, so that all have their turn when they do not fit
        const Room *r = &rooms[(from + k) % MAX_ROOMS];
        if (alive(r, now) && r->open && !strcmp(r->game, game) && !strcmp(r->version, version) &&
            n + NAME_LONG + 24 < (int)sizeof text) {
            n += snprintf(text + n, sizeof text - (size_t)n, "\n%s\t%s\t%d\t%d", r->code, r->name, r->count, r->most);
        }
    }
    say(who, text);
}

/** @brief Cuts a question by its tabs. How many fields there are. */
static int cut(char *text, char **fields) {
    int n = 0;
    for (char *at = text; at && n < FIELDS; n++) {
        fields[n] = at;
        at = strchr(at, '\t');
        if (at) {
            *at++ = 0;
        }
    }
    return n;
}

/** @brief A question. */
static void answer(UdpAddress who, char *text, time_t now) {
    char *f[FIELDS], cookie[32];
    int n = cut(text, f);
    uint64_t theirs = n > 1 ? strtoull(f[1], NULL, 16) : 0;
    if (!theirs || (theirs != cookie_of(who, now, 0) && theirs != cookie_of(who, now, 1))) {
        snprintf(cookie, sizeof cookie, "COOKIE\t%016llx", (unsigned long long)cookie_of(who, now, 0));
        say(who, cookie);
    } else if (!strcmp(f[0], "OPEN") && n >= 9) {
        open_room(who, f, now);
    } else if (!strcmp(f[0], "FIND") && n >= 6) {
        find_room(who, f[2], f[3], f[4], f[5], now);
    } else if (!strcmp(f[0], "QUICK") && n >= 5) {
        find_room(who, f[2], f[3], NULL, f[4], now);
    } else if (!strcmp(f[0], "LIST") && n >= 4) {
        list_rooms(who, f[2], f[3], now);
    } else if (!strcmp(f[0], "SHUT")) {
        for (int i = 0; i < MAX_ROOMS; i++) {
            rooms[i].here = rooms[i].here && !udp_same(rooms[i].host, who);
        }
    }
}

/** @brief Something that has to go to the other one of a pair. Only those two can use it, and not too much. */
static void pass_on(UdpAddress who, const uint8_t *packet, int size, time_t now) {
    uint64_t number = 0;
    for (int i = 1; i < 9 && size > 9; i++) {
        number = number << 8 | packet[i];
    }
    for (int i = 0; number && i < MAX_ROUTES; i++) {
        Route *r = &routes[i];
        if (r->number != number) {
            continue;
        }
        bool a = udp_same(r->a, who), b = udp_same(r->b, who);
        r->bytes = r->second == now ? r->bytes + size : size;
        r->second = now;
        if ((a || b) && r->bytes <= ROUTE_BYTES) {
            r->seen = now;
            udp_send(door, a ? r->b : r->a, packet, size);
        }
        return;
    }
}

/** @brief Somebody wants it to close. */
static void asked_to_close(int signal) {
    (void)signal;
    closes = 1;
}

/** @brief It listens until it is asked to close. */
int main(int argc, char **argv) {
    int port = argc > 1 ? atoi(argv[1]) : MEET_PORT;
    if (port < 1 || port > 65535 || !udp_start() ||
        (door = udp_open((uint16_t)port, argc > 2 && !strcmp(argv[2], "here"))) < 0) {
        fprintf(stderr, "the port %d cannot be opened\n", port);
        return 1;
    }
    signal(SIGINT, asked_to_close);
    signal(SIGTERM, asked_to_close);
    if (!udp_secret(&secret[0]) || !udp_secret(&secret[1])) {
        fprintf(stderr, "the system gives no random numbers\n");
        return 1;
    }
    printf("listening on UDP port %d\n", port);
    fflush(stdout);
    while (!closes) { // it is looked at every AT_ONCE packets, though they never stop coming
        if (!udp_wait(door, 500)) {
            continue;
        }
        static uint8_t packet[UDP_MOST + 1];
        UdpAddress who;
        for (int i = 0, size; i < AT_ONCE && (size = udp_receive(door, &who, packet, UDP_MOST)) > 0; i++) {
            time_t now = seconds_now(); // each time: with a flood, this does not end
            packet[size] = 0;
            if (packet[0] == RELAY_MARK) {
                pass_on(who, packet, size, now);
            } else if (packet[0] == MEET_MARK && size >= MEET_LEAST && !too_much(who, now)) {
                answer(who, (char *)packet + 1, now);
            }
        }
    }
    udp_close(door);
    udp_stop();
    return 0;
}
