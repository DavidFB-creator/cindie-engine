/**
 * @file online.c
 * @brief Rooms: how one gets into them, who is there, and what they say to each other.
 *
 * The first byte of a packet says what it is. A HELLO brings a new key, and the WELCOME another one: with the two, each one works out how
 * to close what they say (secret.h), and only they can. From then on all goes in DATA, closed, and so does the goodbye.
 *
 * Whoever says HELLO could be lying about where they are, and take the places of the room without ever coming. While there is somebody
 * half way in, the next one is given a PROVE, with a number that only comes to who is really there, and has to bring it back.
 */
#include "online.h"
#include "link.h"
#include "secret.h"
#include <SDL3/SDL.h>

/** What each packet is. */
enum {
    HELLO = 'H',
    WELCOME = 'W',
    NO = 'N',
    DATA = 'D',
    BYE = 'B',
    PUNCH = 'P',
    ANYBODY = 'L',
    HERE = 'A',
    PROVE = 'V'
};

/** What each message inside DATA is. */
enum { FROM_GAME, WHO_IS_HERE, MY_NAME };

/** How many doors are tried from the one that is wanted: two games can be open in the same computer. */
#define DOORS 4
/** Seconds that somebody can say nothing. */
#define CUT_S 10
/** For how long somebody who has been put out is told so, and how often: if all of it gets lost at once, they would think that it is their connection. */
#define TELL_OUT_S 5
/** The same, between one time and the next. */
#define TELL_OUT_AGAIN_S .2f
/** Seconds that somebody who has been let in can take to say something. */
#define SHY_S 5
/** Seconds that a number of PROVE lasts, at least. */
#define PROOF_S 30
/** Seconds that one tries to get in. */
#define JOIN_S 10
/** Seconds that one tries directly before going through the server. */
#define DIRECT_S 2
/** Seconds between two tries. */
#define TRY_S .25f
/** Seconds between two questions to the server, or to the network. */
#define ASK_S 1
/** Seconds that the server is waited for. */
#define SERVER_S 6
/** Seconds until its name is looked up again, if it was not found. */
#define FIND_AGAIN_S 10
/** Seconds that a room is in the list without being heard of. */
#define ROOM_OLD_S 4
/** Seconds that a way is opened for somebody that comes. */
#define COMER_S 5
/** How many can come at once. */
#define COMERS 8
/** How many rooms there can be in the list. */
#define ROOMS 64
/** Bytes that can wait for the game to read them. From there, whoever sends has to wait. */
#define INBOX_BYTES (1 << 20)
/** What goes before what is closed: what the packet is, and of which connection. */
#define HEAD 9
/** What can go in a DATA packet, with room for its seal and for going through the server. */
#define INSIDE (UDP_MOST - 9 - HEAD - SECRET_MORE)
/** What goes before the texts of a HELLO: what it is, the key, and the number of PROVE, or 0. */
#define HELLO_HEAD (1 + SECRET_KEY + 8)
/** The shortest that a HELLO is: the answer is not longer, so nobody can use a host to flood somebody else. */
#define HELLO_LEAST 80

/** An address that nobody has, kept for documents: nothing is sent to it, it is only to know which way things go out. */
#define ANYWHERE ((UdpAddress){0xC0000201, 9})

/** @brief How to get to somebody. */
typedef struct {
    UdpAddress at; ///< where they are, or the server
    uint64_t route; ///< the number of the way through the server; 0 if it is direct
} Way;

/** @brief Somebody at the other side. */
typedef struct {
    bool here; ///< this place is taken
    bool known; ///< they have closed something with the key: they are really there
    bool proved; ///< they have not, but at least they are where they say
    bool gone; ///< something that had to arrive for sure did not fit: they cannot go on as if nothing had happened
    float age; ///< seconds since they came
    Way way; ///< how to get to them
    uint64_t id; ///< the number of this connection, which goes in each packet
    uint8_t theirs[SECRET_KEY]; ///< the key that they brought
    uint8_t ours[SECRET_KEY]; ///< the one that they were given
    Secret secret; ///< how what is said is closed
    Link *link; ///< what they say to us, and we to them
} Peer;

/** @brief Somebody who has been put out, and perhaps does not know it yet. */
typedef struct {
    Peer peer; ///< how they are spoken to; without its link
    float left; ///< seconds that they are still told
    float next; ///< seconds until the next time
} Outsider;

/** @brief Somebody that the server has announced: a packet to them opens our router. */
typedef struct {
    UdpAddress outside; ///< where they are seen from outside
    UdpAddress local; ///< and from their house
    float left; ///< seconds that it is still tried
} Comer;

/** @brief A name whose address is being looked up in a thread. */
typedef struct {
    char name[256]; ///< which one
    uint16_t port; ///< the door, if the name does not say it
    UdpAddress found; ///< where it is
    bool ok; ///< it has been found
    SDL_AtomicInt done; ///< 0: at it; 1: it has finished; 2: nobody wants it any more
} Finder;

/** @brief A message that waits for the game to read it. */
typedef struct Letter {
    struct Letter *next; ///< the one that came after it
    int from; ///< who has sent it
    int size; ///< how long it is
    uint8_t data[]; ///< what it says
} Letter;

/** @brief All of it: see online.h. */
struct Online {
    char game[40]; ///< which game
    char version[24]; ///< which version
    char name[NAME_LONG + 1]; ///< of the player
    char server_name[256]; ///< of the server, or ""
    int most; ///< how many fit
    uint16_t port; ///< the door that is wanted
    bool hides; ///< the others do not have to know where this is
    bool only_here; ///< for tests: nobody outside this computer
    float loses; ///< for tests
    int64_t door; ///< where it listens

    OnlineState state; ///< what is going on
    OnlineWhy why; ///< why it is off
    bool host; ///< this is the host
    int me; ///< which player
    OnlinePlayer players[ONLINE_MOST]; ///< all of them
    Outsider outsiders[ONLINE_MOST]; ///< for the host, those that have just been put out
    Peer peers[ONLINE_MOST]; ///< for the host, one for each player; for the others, only the first, which is the host

    Way ways[3]; ///< how the host can be got to
    int way_count; ///< how many of them
    Way slow_way; ///< through the server, for when the others do not work
    SecretPair keys; ///< new ones, to get in; for the host, its secret for the numbers of PROVE
    uint64_t proof; ///< the number that the host has asked for
    float joining; ///< seconds since it began
    float since_try; ///< seconds since the last try

    Finder *finds_server; ///< its name is being looked up
    Finder *finds_host; ///< the same, of the host
    UdpAddress server; ///< where it is; its ip is 0 if it is not known
    float since_find; ///< seconds since it was last looked up
    uint64_t cookie; ///< what the server has given us
    char question[16]; ///< FIND or QUICK, while it is not answered
    char code[CODE_LONG + 1]; ///< the one that is looked for, or that of the room
    float asked; ///< seconds since the first time
    float since_ask; ///< seconds since the last time

    char room[NAME_LONG + 1]; ///< the name of the room
    bool open; ///< it is seen in the lists
    float since_beat; ///< seconds since the server was told that it is there
    Comer comers[COMERS]; ///< those that are coming

    bool looks; ///< it is looking for rooms
    float since_look; ///< seconds since it last asked
    OnlineRoom rooms[ROOMS]; ///< those that there are
    int room_count; ///< how many
    uint8_t message[LINK_LONG]; ///< where messages are put together
    Letter *first; ///< the oldest one that the game has not read
    Letter *last; ///< the newest one
    int inbox; ///< bytes in all of them
};

/** @brief Copies a text that somebody has written, without what cannot be drawn. */
static void copy_clean(char *to, size_t room, const char *from) {
    SDL_utf8strlcpy(to, from ? from : "", room);
    for (char *c = to; *c; c++) {
        *c = (unsigned char)*c < 32 || *c == 127 ? ' ' : *c;
    }
}

/** @brief Writes a number of eight bytes. */
static void put64(uint8_t *to, uint64_t v) {
    for (int i = 0; i < 8; i++) {
        to[i] = (uint8_t)(v >> (56 - 8 * i));
    }
}

/** @brief Reads it. */
static uint64_t get64(const uint8_t *from) {
    uint64_t v = 0;
    for (int i = 0; i < 8; i++) {
        v = v << 8 | from[i];
    }
    return v;
}

/** @brief A number that cannot be guessed, and is not 0. */
static uint64_t new_number(void) {
    uint64_t v = 0;
    for (int tries = 0; !v && tries < 8; tries++) {
        if (!udp_secret(&v)) {
            v = 0;
        }
    }
    return v;
}

// ---- names, which are looked up in a thread

/** @brief The thread: it asks, which can take seconds. */
static int SDLCALL look_up(void *data) {
    Finder *f = data;
    f->ok = udp_start() && udp_find(f->name, f->port, &f->found);
    udp_stop();
    if (!SDL_CompareAndSwapAtomicInt(&f->done, 0, 1)) { // nobody wants it any more
        SDL_free(f);
    }
    return 0;
}

/** @brief Starts to look for a name. */
static Finder *find(const char *name, uint16_t port) {
    Finder *f = SDL_calloc(1, sizeof *f);
    if (!f) {
        return NULL;
    }
    SDL_strlcpy(f->name, name, sizeof f->name);
    f->port = port;
    SDL_Thread *thread = SDL_CreateThread(look_up, "find", f);
    if (!thread) {
        SDL_free(f);
        return NULL;
    }
    SDL_DetachThread(thread);
    return f;
}

/** @brief It is not wanted any more: whoever is the last to have it frees it. */
static void forget(Finder **f) {
    if (*f && !SDL_CompareAndSwapAtomicInt(&(*f)->done, 0, 2)) {
        SDL_free(*f);
    }
    *f = NULL;
}

/** @brief Has it finished? */
static bool has_finished(Finder *f) {
    return f && SDL_GetAtomicInt(&f->done) == 1;
}

// ---- sending

/** @brief Sends a packet, directly or through the server. */
static void send_by(Online *o, Way way, const uint8_t *packet, int size) {
    if (!way.at.ip || SDL_randf() < o->loses) {
        return;
    }
    if (!way.route) {
        udp_send(o->door, way.at, packet, size);
        return;
    }
    uint8_t whole[UDP_MOST];
    if (size + 9 <= UDP_MOST) {
        whole[0] = RELAY_MARK;
        put64(whole + 1, way.route);
        SDL_memcpy(whole + 9, packet, (size_t)size);
        udp_send(o->door, way.at, whole, size + 9);
    }
}

/** @brief Asks the server something, with the cookie in its place. It is filled up to the least that it answers to. */
static void ask(Online *o, const char *word, const char *rest) {
    char text[UDP_MOST];
    if (!o->server.ip) {
        return;
    }
    int n = SDL_snprintf(
        text, sizeof text, "%c%s\t%016" SDL_PRIx64 "%s%s\t", MEET_MARK, word, o->cookie, *rest ? "\t" : "", rest);
    while (n < MEET_LEAST) {
        text[n++] = ' ';
    }
    udp_send(o->door, o->server, text, SDL_min(n, (int)sizeof text - 1));
}

/** @brief Where this computer is in its own network, or "-" if it hides. */
static void write_local(const Online *o, char *out, int room) {
    UdpAddress here = udp_here(o->server.ip ? o->server : ANYWHERE);
    here.port = udp_port(o->door);
    if (o->hides) {
        SDL_strlcpy(out, "-", (size_t)room);
    } else {
        udp_write(here, out, room);
    }
}

/** @brief Tells the server that the room is there. */
static void beat(Online *o) {
    char local[24], rest[200];
    write_local(o, local, sizeof local);
    SDL_snprintf(rest, sizeof rest, "%s\t%s\t%s\t%d\t%d\t%d\t%s", o->game, o->version, o->room, online_count(o),
        o->most, o->open, local);
    ask(o, "OPEN", rest);
    o->since_beat = 0;
}

/** @brief Asks for a room, with its code or any of them. */
static void ask_for_room(Online *o) {
    char local[24], rest[128];
    write_local(o, local, sizeof local);
    if (o->question[0] == 'F') {
        SDL_snprintf(rest, sizeof rest, "%s\t%s\t%s\t%s", o->game, o->version, o->code, local);
    } else {
        SDL_snprintf(rest, sizeof rest, "%s\t%s\t%s", o->game, o->version, local);
    }
    ask(o, o->question, rest);
    o->since_ask = 0;
}

/** @brief Asks for the list of the rooms, in the network and in the server. */
static void ask_for_list(Online *o) {
    char text[80];
    int n = SDL_snprintf(text, sizeof text, "%c%s\t%s", ANYBODY, o->game, o->version);
    UdpAddress here = udp_here(ANYWHERE);
    // to all of them; to all those of the way out, because with several networks the first only goes through one; and to this computer
    const uint32_t all[3] = {0xFFFFFFFF, here.ip ? here.ip | 255 : 0, 0x7F000001};
    for (int i = 0; i < 3; i++) {
        for (int k = 0; k < DOORS && all[i]; k++) {
            udp_send(o->door, (UdpAddress){all[i], (uint16_t)(o->port + k)}, text, SDL_min(n, (int)sizeof text - 1));
        }
    }
    SDL_snprintf(text, sizeof text, "%s\t%s", o->game, o->version);
    ask(o, "LIST", text);
    o->since_look = 0;
}

// ---- who is there

/** @brief Somebody is not there any more. */
static void drop(Online *o, int i) {
    link_free(o->peers[i].link);
    secret_forget(&o->peers[i], sizeof o->peers[i]);
    if (o->host) {
        o->players[i] = (OnlinePlayer){0};
    }
}

/** @brief Closes something and sends it. */
static void send_closed(Online *o, Peer *p, uint8_t what, const uint8_t *plain, int size) {
    uint8_t packet[HEAD + SECRET_MORE + INSIDE] = {what};
    put64(packet + 1, p->id);
    size = secret_close(&p->secret, packet, HEAD, plain, size, packet + HEAD);
    send_by(o, p->way, packet, HEAD + size);
}

/** @brief Sends all that is waiting for one of them. */
static void send_waiting(Online *o, Peer *p) {
    uint8_t inside[INSIDE];
    for (int k = 0, n; p->here && p->known && k < 64 && (n = link_pack(p->link, inside, INSIDE)) > 0; k++) {
        send_closed(o, p, DATA, inside, n);
    }
}

/** @brief Says goodbye, several times because it can get lost. */
static void say_bye(Online *o, Peer *p, OnlineWhy why) {
    for (int i = 0; i < 3 && p->here; i++) {
        send_closed(o, p, BYE, (uint8_t[]){(uint8_t)why}, 1);
    }
}

/** @brief Out of the room, or of the way to it. */
static void go_off(Online *o, OnlineWhy why) {
    for (int i = 0; i < ONLINE_MOST; i++) {
        drop(o, i);
        o->players[i] = (OnlinePlayer){0};
    }
    if (o->host) {
        ask(o, "SHUT", "");
    }
    forget(&o->finds_host);
    secret_forget(&o->keys, sizeof o->keys);
    secret_forget(o->outsiders, sizeof o->outsiders);
    SDL_zeroa(o->comers);
    o->state = ONLINE_OFF;
    o->why = why;
    o->host = false;
    o->me = 0;
    o->way_count = 0;
    o->slow_way = (Way){0};
    o->question[0] = o->code[0] = 0;
    o->room_count = 0; // the one that they come from may not be there any more
    o->since_look = ASK_S + 1;
}

/** @brief The host tells all of them who is there. */
static void tell_who_is_here(Online *o) {
    uint8_t text[2 + ONLINE_MOST * (NAME_LONG + 2)] = {WHO_IS_HERE};
    int n = 1;
    for (int i = 0; i < ONLINE_MOST; i++) {
        if (o->players[i].here) {
            text[n++] = (uint8_t)i;
            n += (int)SDL_strlcpy((char *)text + n, o->players[i].name, NAME_LONG + 1) + 1;
        }
    }
    for (int i = 1; i < ONLINE_MOST; i++) {
        if (o->players[i].here) {
            o->peers[i].gone |= !link_send(o->peers[i].link, text, n, true);
        }
    }
}

/** @brief The others are told who is there. */
static void hear_who_is_here(Online *o, const uint8_t *text, int size) {
    bool here[ONLINE_MOST] = {false};
    for (int at = 0; at < size;) {
        int player = text[at++], start = at;
        while (at < size && text[at]) {
            at++;
        }
        if (at >= size || player >= ONLINE_MOST) { // it does not end: it is not believed
            return;
        }
        copy_clean(o->players[player].name, sizeof o->players[player].name, (const char *)text + start);
        here[player] = true;
        at++;
    }
    for (int i = 0; i < ONLINE_MOST; i++) {
        o->players[i].here = here[i];
    }
    o->state = ONLINE_IN;
    o->why = ONLINE_FINE;
}

/** @brief The host answers somebody that wants to come in: yes, with our key and, already closed, which connection and which player they are. */
static void welcome(Online *o, int i) {
    Peer *p = &o->peers[i];
    uint8_t packet[HEAD + SECRET_KEY + SECRET_MORE + 9] = {WELCOME}, inside[9];
    SDL_memcpy(packet + 1, p->theirs, 8); // so that they know that it is for them
    SDL_memcpy(packet + HEAD, p->ours, SECRET_KEY);
    put64(inside, p->id);
    inside[8] = (uint8_t)i;
    int head = HEAD + SECRET_KEY, size = secret_close(&p->secret, packet, head, inside, sizeof inside, packet + head);
    send_by(o, p->way, packet, head + size);
}

/** @brief Or no, and why. */
static void refuse(Online *o, Way way, const uint8_t *theirs, OnlineWhy why) {
    uint8_t packet[10] = {NO};
    SDL_memcpy(packet + 1, theirs, 8);
    packet[9] = (uint8_t)why;
    send_by(o, way, packet, sizeof packet);
}

/** @brief Cuts a text by its tabs. How many fields there are. */
static int cut(char *text, char mark, char **fields, int most) {
    int n = 0;
    for (char *at = text; at && n < most; n++) {
        fields[n] = at;
        at = SDL_strchr(at, mark);
        if (at) {
            *at++ = 0;
        }
    }
    return n;
}

/** @brief The number that proves that somebody is there: in this time, or in the one before. */
static uint64_t proof_of(const Online *o, Way way, const uint8_t *theirs, int before) {
    uint8_t all[8 + 8 + 8 + SECRET_KEY];
    put64(all, (uint64_t)way.at.ip << 16 | way.at.port);
    put64(all + 8, way.route);
    put64(all + 16, SDL_GetTicks() / (PROOF_S * 1000) + 1 - (uint64_t)before);
    SDL_memcpy(all + 24, theirs, SECRET_KEY);
    return secret_stamp(o->keys.mine, all, sizeof all) | 1; // never 0, which is to have none
}

/** @brief Asks somebody to prove that they are there. It is much shorter than what they have sent. */
static void ask_to_prove(Online *o, Way way, const uint8_t *theirs) {
    uint8_t packet[17] = {PROVE};
    SDL_memcpy(packet + 1, theirs, 8);
    put64(packet + 9, proof_of(o, way, theirs, 0));
    send_by(o, way, packet, sizeof packet);
}

/** @brief Who can leave their place to somebody that is really there: of those that have said nothing else, one that has not even proved it. */
static int who_leaves(const Online *o) {
    int place = 0;
    for (int i = 1; i < o->most; i++) {
        const Peer *p = &o->peers[i];
        if (p->here && !p->known && !p->proved && (!place || p->age > o->peers[place].age)) {
            place = i;
        }
    }
    return place;
}

/** @brief Somebody wants to come in. */
static void on_hello(Online *o, Way way, uint8_t *packet, int size) {
    char *f[2];
    const uint8_t *theirs = packet + 1;
    if (!o->host || size < HELLO_LEAST || cut((char *)packet + HELLO_HEAD, '\t', f, 2) < 2 ||
        SDL_strcmp(f[0], o->game)) {
        return;
    }
    int place = 0;
    bool half_way = false;
    for (int i = o->most - 1; i > 0; i--) {
        if (o->peers[i].here && !SDL_memcmp(o->peers[i].theirs, theirs, SECRET_KEY)) { // the answer got lost: again
            if (!o->peers[i].known) {
                o->peers[i].way = way;
            }
            welcome(o, i);
            return;
        }
        place = o->peers[i].here ? place : i;
        half_way = half_way || (o->peers[i].here && !o->peers[i].known);
    }
    if (SDL_strcmp(f[1], o->version)) {
        refuse(o, way, theirs, ONLINE_OTHER_VERSION);
        return;
    }
    uint64_t proof = get64(packet + 1 + SECRET_KEY);
    bool proved = proof && (proof == proof_of(o, way, theirs, 0) || proof == proof_of(o, way, theirs, 1));
    if (half_way && !proved) {
        ask_to_prove(o, way, theirs);
        return;
    }
    place = place ? place : who_leaves(o);
    if (!place) {
        refuse(o, way, theirs, ONLINE_FULL);
        return;
    }
    if (o->peers[place].here) { // they are told, or they would wait for ten seconds
        refuse(o, o->peers[place].way, o->peers[place].theirs, ONLINE_FULL);
        drop(o, place);
    }
    Peer *p = &o->peers[place];
    SecretPair ours;
    *p = (Peer){.way = way, .id = new_number(), .proved = proved};
    SDL_memcpy(p->theirs, theirs, SECRET_KEY);
    if (p->id && secret_pair(&ours) && secret_agree(&p->secret, &ours, theirs, true) && (p->link = link_new())) {
        SDL_memcpy(p->ours, ours.open, SECRET_KEY);
        p->here = true;
        welcome(o, place);
    }
    secret_forget(&ours, sizeof ours);
}

/** @brief The host has said yes. It is not said to the game until it is known who is there. */
static void on_welcome(Online *o, Way way, const uint8_t *packet, int size) {
    const int head = HEAD + SECRET_KEY;
    uint8_t inside[9];
    Peer *p = &o->peers[0];
    if (o->state != ONLINE_JOINING || p->here || size != head + SECRET_MORE + 9 ||
        SDL_memcmp(packet + 1, o->keys.open, 8)) {
        return;
    }
    if (!secret_agree(&p->secret, &o->keys, packet + HEAD, false) ||
        !secret_open(&p->secret, packet, head, packet + head, size - head, inside) || inside[8] < 1 ||
        inside[8] >= ONLINE_MOST || !(p->link = link_new())) {
        return; // it was not the host: it goes on trying
    }
    p->here = p->known = true;
    p->way = way;
    p->id = get64(inside);
    o->me = inside[8];
    o->question[0] = 0;
    uint8_t name[2 + NAME_LONG] = {MY_NAME};
    link_send(p->link, name, 2 + (int)SDL_strlcpy((char *)name + 1, o->name, NAME_LONG + 1), true);
}

/** @brief Opens what has come from one of those that are connected. Who it is, or -1 if it is from nobody, or is not good. */
static int open_from(Online *o, const uint8_t *packet, int size, uint8_t *inside, int *inside_size) {
    uint64_t id = size > HEAD + SECRET_MORE ? get64(packet + 1) : 0;
    for (int i = 0; i < ONLINE_MOST && id; i++) {
        if (o->peers[i].here && o->peers[i].id == id) {
            *inside_size = secret_open(&o->peers[i].secret, packet, HEAD, packet + HEAD, size - HEAD, inside);
            return *inside_size ? i : -1;
        }
    }
    return -1;
}

/** @brief Something from somebody that is connected. */
static void on_data(Online *o, Way way, const uint8_t *packet, int size) {
    uint8_t inside[UDP_MOST];
    int i = open_from(o, packet, size, inside, &size);
    if (i >= 0 && link_unpack(o->peers[i].link, inside, size)) {
        o->peers[i].way = way; // a telephone can go from one network to another in the middle of a game
        o->peers[i].known = true;
    }
}

/** @brief One that has just come in says what they are called: now they are one more. */
static void on_name(Online *o, int peer, const uint8_t *text, int size) {
    char name[NAME_LONG + 1];
    if (!o->players[peer].here) {
        SDL_strlcpy(name, (const char *)text, (size_t)SDL_clamp(size, 1, NAME_LONG + 1));
        copy_clean(o->players[peer].name, sizeof o->players[peer].name, name);
        o->players[peer].here = true;
        tell_who_is_here(o);
        beat(o);
    }
}

static void read_messages(Online *o);

/** @brief Somebody leaves. */
static void on_bye(Online *o, const uint8_t *packet, int size) {
    uint8_t why[UDP_MOST];
    int i = open_from(o, packet, size, why, &size);
    if (i < 0) {
        return;
    }
    read_messages(o); // what they said just before leaving has also arrived
    if (o->host) {
        drop(o, i);
        tell_who_is_here(o);
        beat(o);
    } else {
        bool out = why[0] == ONLINE_KICKED || why[0] == ONLINE_CUT; // the room goes on without them
        go_off(o, out ? (OnlineWhy)why[0] : ONLINE_HOST_LEFT);
    }
}

// ---- the lists of rooms

/** @brief Are they the same room? One can come from the network and from the server. */
static bool same_room(const OnlineRoom *a, const OnlineRoom *b) {
    return (*a->code && !SDL_strcmp(a->code, b->code)) || (a->near && b->near && udp_same(a->address, b->address));
}

/** @brief Leaves a room in the list, or puts it up to date. That of the network is better: it is nearer. */
static void keep_room(Online *o, const OnlineRoom *room) {
    for (int i = 0; i < o->room_count; i++) {
        OnlineRoom *r = &o->rooms[i];
        if (same_room(r, room)) {
            *r = r->near && !room->near ? *r : *room;
            return;
        }
    }
    if (o->room_count < ROOMS) {
        o->rooms[o->room_count++] = *room;
    }
}

/** @brief Somebody of the same network looks for rooms. */
static void on_anybody(Online *o, UdpAddress from, char *text) {
    char *f[2], answer[80];
    if (!o->host || !o->open || o->hides || cut(text, '\t', f, 2) < 2 || SDL_strcmp(f[0], o->game) ||
        SDL_strcmp(f[1], o->version)) {
        return;
    }
    int n = SDL_snprintf(answer, sizeof answer, "%c%s\t%d\t%d\t%s", HERE, o->room, online_count(o), o->most, o->code);
    udp_send(o->door, from, answer, SDL_min(n, (int)sizeof answer - 1));
}

/** @brief A room of the same network answers. The same one can answer from several addresses of this computer: only one is kept. */
static void on_here(Online *o, UdpAddress from, char *text) {
    char *f[4];
    if (!o->looks || cut(text, '\t', f, 4) < 4) {
        return;
    }
    UdpAddress mine = udp_here(from);
    if (from.ip == mine.ip) {
        from.ip = 0x7F000001;
    }
    OnlineRoom room = {.near = true,
        .address = from,
        .count = SDL_clamp(SDL_atoi(f[1]), 0, ONLINE_MOST),
        .most = SDL_clamp(SDL_atoi(f[2]), 0, ONLINE_MOST)};
    copy_clean(room.name, sizeof room.name, f[0]);
    copy_clean(room.code, sizeof room.code, f[3]);
    keep_room(o, &room);
}

/** @brief The list of the server. */
static void on_list(Online *o, char *text) {
    char *lines[ROOMS + 1], *f[4];
    int n = cut(text, '\n', lines, ROOMS + 1);
    for (int i = 1; i < n && o->looks; i++) {
        if (cut(lines[i], '\t', f, 4) == 4) {
            OnlineRoom room = {
                .count = SDL_clamp(SDL_atoi(f[2]), 0, ONLINE_MOST), .most = SDL_clamp(SDL_atoi(f[3]), 0, ONLINE_MOST)};
            copy_clean(room.code, sizeof room.code, f[0]);
            copy_clean(room.name, sizeof room.name, f[1]);
            keep_room(o, &room);
        }
    }
}

// ---- what the server says

/** @brief The room has been found: it is tried directly, and through the server if that does not work. */
static void on_host(Online *o, char **f) {
    UdpAddress at;
    uint64_t route = SDL_strtoull(f[3], NULL, 16);
    if (o->state != ONLINE_JOINING || !o->question[0]) {
        return;
    }
    o->question[0] = 0;
    o->way_count = 0;
    for (int i = 1; i < 3; i++) {
        if (udp_read(f[i], 0, &at) && at.port) {
            o->ways[o->way_count++] = (Way){at, 0};
        }
    }
    o->slow_way = (Way){o->server, route};
    o->joining = o->way_count ? 0 : DIRECT_S;
    o->since_try = TRY_S;
}

/** @brief Somebody is coming: something has to go out to them, so that our router lets them in. */
static void on_comes(Online *o, char **f) {
    UdpAddress outside, local;
    if (!o->host || !udp_read(f[1], 0, &outside) || !udp_read(f[2], 0, &local)) {
        return;
    }
    Comer *place = &o->comers[0];
    for (int i = 0; i < COMERS; i++) {
        place = o->comers[i].left < place->left ? &o->comers[i] : place;
    }
    *place = (Comer){outside, local, COMER_S};
}

/** @brief The server says something. */
static void on_server(Online *o, char *text) {
    char *f[5];
    if (!SDL_strncmp(text, "ROOMS", 5)) {
        on_list(o, text);
        return;
    }
    int n = cut(text, '\t', f, 5);
    if (!SDL_strcmp(f[0], "COOKIE") && n > 1) { // now what was asked can be asked again
        o->cookie = SDL_strtoull(f[1], NULL, 16);
        if (o->host) {
            beat(o);
        }
        if (o->question[0]) {
            ask_for_room(o);
        }
        if (o->looks) {
            ask_for_list(o);
        }
    } else if (!SDL_strcmp(f[0], "ROOM") && n > 1 && o->host) {
        copy_clean(o->code, sizeof o->code, f[1]);
    } else if (!SDL_strcmp(f[0], "HOST") && n > 3) {
        on_host(o, f);
    } else if (!SDL_strcmp(f[0], "COMES") && n > 3) {
        on_comes(o, f);
    } else if (!SDL_strcmp(f[0], "NONE") && o->question[0]) {
        go_off(o, ONLINE_NO_ROOM);
    }
}

// ---- time goes by

/** @brief A packet has arrived. It ends in 0, so that its texts can be read. */
static void on_packet(Online *o, Way way, uint8_t *packet, int size) {
    switch (packet[0]) {
        case HELLO:
            on_hello(o, way, packet, size);
            break;
        case WELCOME:
            on_welcome(o, way, packet, size);
            break;
        case NO:
            if (o->state == ONLINE_JOINING && size > 9 && !SDL_memcmp(packet + 1, o->keys.open, 8)) {
                go_off(o, packet[9] == ONLINE_OTHER_VERSION ? ONLINE_OTHER_VERSION : ONLINE_FULL);
            }
            break;
        case PROVE:
            if (o->state == ONLINE_JOINING && size == 17 && !SDL_memcmp(packet + 1, o->keys.open, 8)) {
                o->since_try = o->proof ? o->since_try : TRY_S; // the first time, at once
                o->proof = get64(packet + 9);
            }
            break;
        case DATA:
            on_data(o, way, packet, size);
            break;
        case BYE:
            on_bye(o, packet, size);
            break;
        case ANYBODY:
            on_anybody(o, way.at, (char *)packet + 1);
            break;
        case HERE:
            on_here(o, way.at, (char *)packet + 1);
            break;
        default: // a PUNCH has done its work by arriving
            break;
    }
}

/** @brief All that has arrived. There is an end, so that nobody can stop the game by sending a lot. */
static void read_all(Online *o) {
    uint8_t packet[UDP_MOST + 1];
    UdpAddress from;
    for (int i = 0, size; i < 2000 && (size = udp_receive(o->door, &from, packet, UDP_MOST)) > 0; i++) {
        packet[size] = 0;
        bool server = o->server.ip && udp_same(from, o->server);
        if (packet[0] == MEET_MARK) {
            if (server) {
                on_server(o, (char *)packet + 1);
            }
        } else if (packet[0] == RELAY_MARK) {
            if (server && size > 9) {
                on_packet(o, (Way){from, get64(packet + 1)}, packet + 9, size - 9);
            }
        } else {
            on_packet(o, (Way){from, 0}, packet, size);
        }
    }
}

/** @brief The name of the server is looked up, and again if it is not found. */
static void find_server(Online *o, float dt) {
    o->since_find += dt;
    if (has_finished(o->finds_server)) {
        o->server = o->finds_server->ok ? o->finds_server->found : (UdpAddress){0, 0};
        o->since_beat = o->since_ask = o->since_look = 60; // what was waiting for it, now
        forget(&o->finds_server);
    }
    if (o->server_name[0] && !o->server.ip && !o->finds_server && o->since_find > FIND_AGAIN_S) {
        o->finds_server = find(o->server_name, MEET_PORT);
        o->since_find = 0;
    }
}

/** @brief Tries to get in. */
static void keep_joining(Online *o, float dt) {
    if (o->finds_host) {
        if (!has_finished(o->finds_host)) {
            return;
        }
        if (o->finds_host->ok) {
            o->ways[o->way_count++] = (Way){o->finds_host->found, 0};
        }
        forget(&o->finds_host);
        if (!o->way_count) {
            go_off(o, ONLINE_NO_ANSWER);
            return;
        }
    }
    if (o->question[0]) { // the server has not said yet where it is
        o->asked += dt;
        o->since_ask += dt;
        if (o->asked > SERVER_S) {
            go_off(o, ONLINE_NO_SERVER);
        } else if (o->since_ask > ASK_S) {
            ask_for_room(o);
        }
        return;
    }
    o->joining += dt;
    o->since_try += dt;
    if (o->joining > JOIN_S) {
        say_bye(o, &o->peers[0], ONLINE_CUT);
        go_off(o, ONLINE_NO_ANSWER);
    } else if (o->since_try >= TRY_S && !o->peers[0].here) {
        uint8_t packet[160] = {HELLO};
        SDL_memcpy(packet + 1, o->keys.open, SECRET_KEY);
        put64(packet + 1 + SECRET_KEY, o->proof);
        int n = HELLO_HEAD +
                SDL_snprintf((char *)packet + HELLO_HEAD, sizeof packet - HELLO_HEAD, "%s\t%s", o->game, o->version) +
                1;
        n = SDL_max(n, HELLO_LEAST);
        for (int i = 0; i < o->way_count; i++) {
            send_by(o, o->ways[i], packet, n);
        }
        if (o->slow_way.route && o->joining >= DIRECT_S) {
            send_by(o, o->slow_way, packet, n);
        }
        o->since_try = 0;
    }
}

/** @brief Goes on telling those that have been put out. */
static void tell_outsiders(Online *o, float dt) {
    for (int i = 0; i < ONLINE_MOST; i++) {
        Outsider *out = &o->outsiders[i];
        if (out->left <= 0) {
            continue;
        }
        out->left -= dt;
        out->next -= dt;
        if (out->left <= 0) {
            secret_forget(out, sizeof *out);
        } else if (out->next <= 0) {
            say_bye(o, &out->peer, ONLINE_KICKED);
            out->next = TELL_OUT_AGAIN_S;
        }
    }
}

/** @brief What only the host does. */
static void keep_room_open(Online *o, float dt) {
    tell_outsiders(o, dt);
    o->since_beat += dt;
    o->since_try += dt;
    if (o->since_beat > (o->code[0] ? MEET_BEAT_S : ASK_S)) {
        beat(o);
    }
    bool now = o->since_try > TRY_S;
    o->since_try = now ? 0 : o->since_try;
    for (int i = 0; i < COMERS; i++) {
        Comer *c = &o->comers[i];
        c->left -= dt;
        if (now && c->left > 0) {
            send_by(o, (Way){c->outside, 0}, (uint8_t[]){PUNCH}, 1);
            send_by(o, (Way){c->local, 0}, (uint8_t[]){PUNCH}, 1);
        }
    }
}

/** @brief What has to go to each one, and who has not said anything for too long. */
static void keep_links(Online *o, float dt) {
    for (int i = 0; i < ONLINE_MOST; i++) {
        Peer *p = &o->peers[i];
        if (!p->here) {
            continue;
        }
        link_time(p->link, dt);
        o->players[i].ping = link_ping(p->link);
        p->age += dt;
        bool was_here = o->players[i].here;
        if (p->gone || link_quiet(p->link) > CUT_S || (o->host && !was_here && p->age > SHY_S)) {
            say_bye(o, p, ONLINE_CUT);
            if (!o->host) {
                go_off(o, ONLINE_CUT);
                return;
            }
            drop(o, i);
            if (was_here) {
                tell_who_is_here(o);
            }
            continue;
        }
        send_waiting(o, p);
    }
}

/** @brief Sends something to one that is connected. False if there is so much waiting that it does not fit. */
static bool send_to_peer(Online *o, int peer, int who, const void *data, int size, bool sure) {
    Peer *p = &o->peers[peer];
    uint8_t *text = o->message;
    if (!p->known || p->gone || (o->host && !o->players[peer].here)) {
        return false;
    }
    text[0] = FROM_GAME;
    text[1] = (uint8_t)who; // for the host, whom it is for; for the others, whom it is from
    SDL_memmove(text + 2, data, (size_t)size); // it can already be there, when the host passes it on
    return link_send(p->link, text, size + 2, sure);
}

/** @brief The host passes on what one says to the others, as it was sent: what is only good for a moment must not make the rest wait. */
static void pass_on(Online *o, int from, int to, int size, bool sure) {
    for (int i = 1; i < ONLINE_MOST; i++) {
        if (i != from && o->players[i].here && (to == 255 || to == i)) {
            bool fits = send_to_peer(o, i, from, o->message + 2, size, sure);
            o->peers[i].gone |=
                sure &&
                !fits; // whoever sent it has been told that it arrives: they are cut, instead of losing it quietly
        }
    }
}

/** @brief Leaves a message for the game. */
static void put_in(Online *o, int from, const uint8_t *data, int size) {
    Letter *letter = SDL_malloc(sizeof *letter + (size_t)size);
    if (!letter) {
        return;
    }
    *letter = (Letter){.from = from, .size = size};
    SDL_memcpy(letter->data, data, (size_t)size);
    *(o->last ? &o->last->next : &o->first) = letter;
    o->last = letter;
    o->inbox += size;
}

/** @brief Takes out the oldest one. */
static void take_out(Online *o) {
    Letter *letter = o->first;
    o->first = letter->next;
    o->last = o->first ? o->last : NULL;
    o->inbox -= letter->size;
    SDL_free(letter);
}

/** @brief A whole message has come from one of those that are connected. */
static void on_message(Online *o, int peer, int size, bool sure) {
    const uint8_t *text = o->message;
    if (!o->host && text[0] == WHO_IS_HERE) {
        hear_who_is_here(o, text + 1, size - 1);
        return;
    }
    if (o->host && text[0] == MY_NAME) {
        on_name(o, peer, text + 1, size - 1);
        return;
    }
    if (text[0] != FROM_GAME || size < 3 || (o->host && !o->players[peer].here)) {
        return;
    }
    int who = text[1];
    if (!o->host) {
        if (who < ONLINE_MOST) {
            put_in(o, who, text + 2, size - 2);
        }
        return;
    }
    if (who == 0 || who == 255) {
        put_in(o, peer, text + 2, size - 2);
    }
    if (who != 0) {
        pass_on(o, peer, who, size - 2, sure);
    }
}

/** @brief Reads what has come from all of them. It does not depend on the game: if it did, one that does not read would stop the rest. */
static void read_messages(Online *o) {
    for (int i = 0; i < ONLINE_MOST; i++) {
        int size;
        bool sure;
        while (o->peers[i].known && o->inbox < INBOX_BYTES &&
               (size = link_receive(o->peers[i].link, o->message, sizeof o->message, &sure)) > 0) {
            on_message(o, i, size, sure);
        }
    }
}

/** @brief Rooms that are not heard of any more. */
static void keep_looking(Online *o, float dt) {
    o->since_look += dt;
    if (o->since_look > ASK_S) {
        ask_for_list(o);
    }
    for (int i = 0; i < o->room_count;) {
        o->rooms[i].seen += dt;
        if (o->rooms[i].seen > ROOM_OLD_S) {
            o->rooms[i] = o->rooms[--o->room_count];
        } else {
            i++;
        }
    }
}

/** @brief Once per picture. */
void online_update(Online *o, float dt) {
    find_server(o, dt);
    read_all(o);
    read_messages(o);
    if (o->state == ONLINE_JOINING) {
        keep_joining(o, dt);
    }
    if (o->host) {
        keep_room_open(o, dt);
    }
    if (o->looks) {
        keep_looking(o, dt);
    }
    keep_links(o, dt);
}

// ---- what the game asks for

/** @brief Gets ready. */
Online *online_new(const OnlineSetup *setup) {
    Online *o = SDL_calloc(1, sizeof *o);
    if (!o || !udp_start()) {
        SDL_free(o);
        return NULL;
    }
    copy_clean(o->game, sizeof o->game, setup->game);
    copy_clean(o->version, sizeof o->version, setup->version);
    online_name(o, setup->name);
    SDL_strlcpy(o->server_name, setup->server ? setup->server : "", sizeof o->server_name);
    o->most = SDL_clamp(setup->most ? setup->most : 2, 2, ONLINE_MOST);
    o->port = setup->port ? setup->port : ONLINE_PORT;
    o->hides = setup->hides;
    o->only_here = setup->only_here;
    o->loses = setup->loses;
    o->since_find = FIND_AGAIN_S + 1;
    o->door = -1;
    for (int i = 0; i < DOORS && o->door < 0; i++) {
        o->door = udp_open((uint16_t)(o->port + i), setup->only_here);
    }
    o->door = o->door < 0 ? udp_open(0, setup->only_here) : o->door;
    if (o->door < 0) {
        udp_stop();
        SDL_free(o);
        return NULL;
    }
    return o;
}

/** @brief What the player is called. */
void online_name(Online *o, const char *name) {
    copy_clean(o->name, sizeof o->name, name);
}

/** @brief Leaves, and gives its memory back. */
void online_free(Online *o) {
    if (o) {
        online_leave(o);
        forget(&o->finds_server);
        udp_close(o->door);
        udp_stop();
        SDL_free(o);
    }
}

/** @brief Opens a room. */
bool online_host(Online *o, const char *name, bool open) {
    online_leave(o);
    copy_clean(o->room, sizeof o->room, name && *name ? name : o->name);
    o->open = open;
    if (!secret_pair(&o->keys)) {
        return false;
    }
    o->host = true;
    o->state = ONLINE_IN;
    o->since_beat = 60;
    o->players[0].here = true;
    SDL_strlcpy(o->players[0].name, o->name, sizeof o->players[0].name);
    return true;
}

/** @brief Gets ready to go to a room. */
static void start_joining(Online *o) {
    online_leave(o);
    o->state = ONLINE_JOINING;
    o->joining = 0;
    o->since_try = TRY_S;
    o->proof = 0;
    if (!secret_pair(&o->keys)) { // without chance there are no secrets: better not to go
        go_off(o, ONLINE_NO_ANSWER);
    }
}

/** @brief Goes to an address. */
void online_join(Online *o, const char *address) {
    start_joining(o);
    o->finds_host = find(address, o->port);
    if (!o->finds_host || o->hides) { // whoever hides cannot go directly
        go_off(o, ONLINE_NO_ANSWER);
    }
}

/** @brief Asks the server for a room. */
static void join_with(Online *o, const char *question, const char *code) {
    start_joining(o);
    if (!o->server_name[0]) {
        go_off(o, ONLINE_NO_SERVER);
        return;
    }
    SDL_strlcpy(o->question, question, sizeof o->question);
    copy_clean(o->code, sizeof o->code, code);
    SDL_strupr(o->code);
    o->asked = 0;
    o->since_ask = 60;
}

/** @brief Goes to the room with that code. */
void online_join_code(Online *o, const char *code) {
    join_with(o, "FIND", code);
}

/** @brief Goes to any room. */
void online_quick(Online *o) {
    join_with(o, "QUICK", "");
}

/** @brief Goes to a room of the list. */
void online_join_room(Online *o, const OnlineRoom *room) {
    OnlineRoom r = *room; // it can be one of our own list
    if (r.near) {
        char text[24];
        udp_write(r.address, text, sizeof text);
        online_join(o, text);
    } else {
        online_join_code(o, r.code);
    }
}

/** @brief Starts to look for rooms, or stops. */
void online_look(Online *o, bool looks) {
    if (looks != o->looks) {
        o->looks = looks;
        o->room_count = 0;
        o->since_look = 60;
    }
}

/** @brief Those that have been found. */
int online_rooms(const Online *o, const OnlineRoom **rooms) {
    *rooms = o->rooms;
    return o->room_count;
}

/** @brief Leaves. */
void online_leave(Online *o) {
    for (int i = 0; i < ONLINE_MOST; i++) {
        send_waiting(o, &o->peers[i]); // what has been said in this same picture goes before the goodbye
        say_bye(o, &o->peers[i], ONLINE_HOST_LEFT);
    }
    go_off(o, ONLINE_FINE);
    while (o->first) {
        take_out(o);
    }
}

/** @brief Puts somebody out. */
void online_kick(Online *o, int player) {
    if (o->host && player > 0 && player < ONLINE_MOST && o->peers[player].here) {
        say_bye(o, &o->peers[player], ONLINE_KICKED);
        o->outsiders[player] = (Outsider){.peer = o->peers[player], .left = TELL_OUT_S, .next = TELL_OUT_AGAIN_S};
        o->outsiders[player].peer.link = NULL; // that one goes away now
        drop(o, player);
        tell_who_is_here(o);
        beat(o);
    }
}

/** @brief What is going on. */
OnlineState online_state(const Online *o) {
    return o->state;
}

/** @brief Why it is off. */
OnlineWhy online_why(const Online *o) {
    return o->why;
}

/** @brief Is this the host? */
bool online_is_host(const Online *o) {
    return o->host;
}

/** @brief Which player this is. */
int online_me(const Online *o) {
    return o->me;
}

/** @brief One of them. */
const OnlinePlayer *online_player(const Online *o, int player) {
    static const OnlinePlayer nobody;
    return player >= 0 && player < ONLINE_MOST ? &o->players[player] : &nobody;
}

/** @brief How many there are. */
int online_count(const Online *o) {
    int count = 0;
    for (int i = 0; i < ONLINE_MOST; i++) {
        count += o->players[i].here;
    }
    return count;
}

/** @brief The code of the room. */
const char *online_code(const Online *o) {
    return o->host ? o->code : "";
}

/** @brief Where the others of the same network can join. */
void online_address(const Online *o, char *out, int room) {
    UdpAddress here = udp_here(ANYWHERE);
    here.ip = here.ip && !o->only_here ? here.ip : 0x7F000001;
    here.port = udp_port(o->door);
    udp_write(here, out, room);
}

/** @brief Sends a message. */
bool online_send(Online *o, int to, const void *data, int size, bool sure) {
    if (o->state != ONLINE_IN || size < 1 || size > (sure ? ONLINE_LONG : ONLINE_SHORT) || to < ONLINE_ALL ||
        to >= ONLINE_MOST || to == o->me) {
        return false;
    }
    if (!o->host) {
        return send_to_peer(o, 0, to == ONLINE_ALL ? 255 : to, data, size, sure);
    }
    bool ok = true;
    for (int i = 1; i < ONLINE_MOST; i++) {
        if (o->players[i].here && (to == ONLINE_ALL || to == i)) {
            bool fits = send_to_peer(o, i, 0, data, size, sure);
            if (to == ONLINE_ALL && sure && !fits) {
                o->peers[i].gone = true; // the others do get it: who does not keep up is cut, as with what a guest says
            } else {
                ok = fits && ok;
            }
        }
    }
    return ok && (to == ONLINE_ALL || o->players[to].here);
}

/** @brief The next message that has arrived. One that does not fit in what the game gives is thrown away. */
int online_receive(Online *o, int *from, void *data, int room) {
    int size = 0;
    while (!size && o->first) {
        Letter *letter = o->first;
        if (letter->size <= room) {
            size = letter->size;
            *from = letter->from;
            SDL_memcpy(data, letter->data, (size_t)size);
        }
        take_out(o);
    }
    return size;
}
