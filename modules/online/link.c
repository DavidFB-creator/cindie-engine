/**
 * @file link.c
 * @brief A connection over datagrams that get lost.
 *
 * What is sent for sure is cut in pieces with a number. In each packet goes which ones have arrived: the first that is missing, and which of
 * the 32 after it are here. What nobody has said that has arrived is sent again after a while.
 */
#include "link.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/** Bytes of a piece. */
#define PIECE 1000
/** How many pieces can be on their way. */
#define WINDOW 256
/** How many messages of those that are not sure can wait. */
#define LOOSE 64
/** Seconds between two packets when there is nothing to say: so that the routers do not forget the way, and to know how long it takes. */
#define QUIET_S .25f
/** The least and the most that is waited before sending something again, in seconds. */
#define AGAIN_LEAST_S .05f
/** The same. */
#define AGAIN_MOST_S 1.f
/** What goes at the start of each packet. */
#define HEAD 10

/** @brief A piece of a message. */
typedef struct {
    bool here; ///< there is something in this place
    bool last; ///< the message ends with it
    uint16_t number; ///< which one it is
    uint16_t size; ///< how long it is
    float since; ///< seconds since it was sent, or -1 if it has not been
    uint8_t data[PIECE]; ///< what it says
} Piece;

/** @brief A message that is not sure. */
typedef struct {
    uint16_t size; ///< how long it is
    uint8_t data[LINK_SHORT]; ///< what it says
} Note;

/** @brief Some of them, round and round. */
typedef struct {
    Note notes[LOOSE]; ///< all of them
    int first; ///< the next one to take out
    int count; ///< how many there are
} Notes;

/** @brief A connection: see link.h. */
struct Link {
    Piece going[WINDOW]; ///< pieces that have been sent, or wait to be
    Piece coming[WINDOW]; ///< pieces that have arrived, and wait for one before them
    uint16_t next_going; ///< the number of the next one that is sent
    uint16_t next_coming; ///< the first one that is missing here
    Notes notes_going; ///< those that are not sure
    Notes notes_coming; ///< the same, that have arrived
    uint16_t note_going; ///< the number of the next one
    uint16_t note_coming; ///< the last one that has arrived: those before it are not good any more
    bool any_note; ///< there has been one
    uint16_t clock_ms; ///< time, round and round
    float clock_rest; ///< what does not fill a ms
    uint16_t their_ms; ///< their clock in the last packet
    float since_theirs; ///< seconds since then
    bool heard; ///< there has been one
    float ping; ///< seconds to go and come back
    float quiet; ///< seconds since anything has arrived
    float silent; ///< seconds since anything has been sent
    bool owes; ///< they have to be told that something has arrived
};

/** @brief A new one. */
Link *link_new(void) {
    Link *link = calloc(1, sizeof *link);
    if (link) {
        link->ping = .1f;
        link->silent = QUIET_S;
    }
    return link;
}

/** @brief Gives its memory back. */
void link_free(Link *link) {
    free(link);
}

/** @brief How far a number is after another one, though they go round. */
static int after(uint16_t a, uint16_t b) {
    return (int16_t)(uint16_t)(a - b);
}

/** @brief Writes a number of two bytes. */
static void put16(uint8_t *to, uint16_t v) {
    to[0] = (uint8_t)(v >> 8);
    to[1] = (uint8_t)v;
}

/** @brief Reads it. */
static uint16_t get16(const uint8_t *from) {
    return (uint16_t)(from[0] << 8 | from[1]);
}

/** @brief Leaves a note in a list. When it is full, the oldest one goes: it was not good any more. */
static void keep_note(Notes *list, const void *data, int size) {
    if (list->count == LOOSE) {
        list->first = (list->first + 1) % LOOSE;
        list->count--;
    }
    Note *note = &list->notes[(list->first + list->count++) % LOOSE];
    note->size = (uint16_t)size;
    memcpy(note->data, data, (size_t)size);
}

/** @brief The next one of a list, or NULL. */
static const Note *take_note(Notes *list) {
    if (!list->count) {
        return NULL;
    }
    const Note *note = &list->notes[list->first];
    list->first = (list->first + 1) % LOOSE;
    list->count--;
    return note;
}

/** @brief Leaves a message to be sent. */
bool link_send(Link *link, const void *data, int size, bool sure) {
    if (size < 1 || size > (sure ? LINK_LONG : LINK_SHORT)) {
        return false;
    }
    if (!sure) {
        keep_note(&link->notes_going, data, size);
        return true;
    }
    int pieces = (size + PIECE - 1) / PIECE;
    for (int i = 0; i < pieces; i++) { // all of it, or nothing
        if (link->going[(uint16_t)(link->next_going + i) % WINDOW].here) {
            return false;
        }
    }
    for (int i = 0; i < pieces; i++) {
        Piece *piece = &link->going[link->next_going % WINDOW];
        int here = size - i * PIECE < PIECE ? size - i * PIECE : PIECE;
        piece->here = true;
        piece->last = i == pieces - 1;
        piece->number = link->next_going++;
        piece->size = (uint16_t)here;
        piece->since = -1;
        memcpy(piece->data, (const uint8_t *)data + i * PIECE, (size_t)here);
    }
    return true;
}

/** @brief The next message that has arrived for sure, if all of its pieces are here. */
static int receive_sure(Link *link, uint8_t *data, int room) {
    uint16_t number = link->next_coming;
    // they are taken out from the first one that has not been read: next_coming only moves here
    int size = 0, pieces = 0;
    for (;; number++, pieces++) {
        const Piece *piece = &link->coming[number % WINDOW];
        if (pieces >= WINDOW || !piece->here || piece->number != number) {
            return 0;
        }
        size += piece->size;
        if (piece->last) {
            break;
        }
    }
    int written = 0;
    for (int i = 0; i <= pieces; i++) {
        Piece *piece = &link->coming[link->next_coming++ % WINDOW];
        if (written + piece->size <= room) {
            memcpy(data + written, piece->data, piece->size);
            written += piece->size;
        }
        piece->here = false;
    }
    return size <= room ? written : 0;
}

/** @brief The next message that has arrived. */
int link_receive(Link *link, void *data, int room, bool *sure) {
    int size = receive_sure(link, data, room);
    if (sure) {
        *sure = size > 0;
    }
    if (size) {
        return size;
    }
    const Note *note = take_note(&link->notes_coming);
    if (!note || note->size > room) {
        return 0;
    }
    memcpy(data, note->data, note->size);
    return note->size;
}

/** @brief Which of the 32 pieces after the first that has not been read are here. */
static uint32_t what_is_here(const Link *link, uint16_t from) {
    uint32_t bits = 0;
    for (int i = 0; i < 32; i++) {
        uint16_t number = (uint16_t)(from + i);
        const Piece *piece = &link->coming[number % WINDOW];
        bits |= (uint32_t)(piece->here && piece->number == number) << i;
    }
    return bits;
}

/** @brief The first piece that is missing: those that are here but have not been read yet have also arrived. */
static uint16_t first_missing(const Link *link) {
    uint16_t number = link->next_coming;
    for (int i = 0; i < WINDOW && link->coming[number % WINDOW].here && link->coming[number % WINDOW].number == number;
        i++) {
        number++;
    }
    return number;
}

/** @brief Puts a message in a packet: what it is, its number, how long, and what it says. How much it takes, or 0 if it does not fit. */
static int put(uint8_t *packet, int at, int room, uint8_t what, uint16_t number, const uint8_t *data, uint16_t size) {
    if (at + 5 + size > room) {
        return 0;
    }
    packet[at] = what;
    put16(packet + at + 1, number);
    put16(packet + at + 3, size);
    memcpy(packet + at + 5, data, size);
    return 5 + size;
}

/** @brief How long something is waited before sending it again. */
static float again_after(const Link *link) {
    return fminf(fmaxf(link->ping * 1.4f, AGAIN_LEAST_S), AGAIN_MOST_S);
}

/** @brief The next packet that has to go now. */
int link_pack(Link *link, uint8_t *packet, int room) {
    int at = HEAD + 2;
    bool says = false;
    for (int tries = 0; tries < LOOSE; tries++) {
        if (!link->notes_going.count) {
            break;
        }
        const Note *note = &link->notes_going.notes[link->notes_going.first];
        int took = put(packet, at, room, 0, link->note_going, note->data, note->size);
        if (!took) {
            break;
        }
        take_note(&link->notes_going);
        link->note_going++;
        at += took;
        says = true;
    }
    float again = again_after(link);
    for (int i = 0; i < WINDOW; i++) { // from the oldest one
        Piece *piece = &link->going[(uint16_t)(link->next_going + i) % WINDOW];
        if (!piece->here || (piece->since >= 0 && piece->since < again)) {
            continue;
        }
        int took = put(packet, at, room, piece->last ? 2 : 1, piece->number, piece->data, piece->size);
        if (!took) {
            continue; // perhaps a shorter one fits
        }
        piece->since = 0;
        at += took;
        says = true;
    }
    if (!says && !link->owes && link->silent < QUIET_S) {
        return 0;
    }
    uint16_t missing = first_missing(link);
    uint32_t here = what_is_here(link, missing);
    put16(packet, missing);
    put16(packet + 2, (uint16_t)(here >> 16));
    put16(packet + 4, (uint16_t)here);
    put16(packet + 6, link->clock_ms);
    // their clock comes back to them, moved by how long it has been here
    put16(packet + 8, link->heard ? (uint16_t)(link->their_ms + (uint16_t)(link->since_theirs * 1000)) : 0);
    packet[10] = link->heard;
    packet[11] = 0;
    link->owes = false;
    link->silent = 0;
    return at;
}

/** @brief They say which pieces have arrived. */
static void forget_arrived(Link *link, uint16_t missing, uint32_t here) {
    for (int i = 0; i < WINDOW; i++) {
        Piece *piece = &link->going[i];
        if (!piece->here || piece->since < 0) {
            continue;
        }
        int far = after(piece->number, missing);
        if (far < 0 || (far < 32 && (here >> far & 1))) {
            piece->here = false;
        }
    }
}

/** @brief A piece has arrived. If it is already here, or it is not time for it, nothing happens. */
static void keep_piece(Link *link, uint16_t number, bool last, const uint8_t *data, uint16_t size) {
    int far = after(number, link->next_coming);
    link->owes = true;
    if (far < 0 || far >= WINDOW || link->coming[number % WINDOW].here) {
        return;
    }
    Piece *piece = &link->coming[number % WINDOW];
    piece->here = true;
    piece->last = last;
    piece->number = number;
    piece->size = size;
    memcpy(piece->data, data, size);
}

/** @brief Does a packet make sense, all of it? It is looked at before believing anything. */
static bool makes_sense(const uint8_t *packet, int size) {
    int at = HEAD + 2;
    if (size < at) {
        return false;
    }
    while (at < size) {
        if (at + 5 > size || packet[at] > 2) {
            return false;
        }
        int here = get16(packet + at + 3);
        if (!here || here > PIECE || at + 5 + here > size) {
            return false;
        }
        at += 5 + here;
    }
    return true;
}

/** @brief A packet has arrived. */
bool link_unpack(Link *link, const uint8_t *packet, int size) {
    if (!makes_sense(packet, size)) {
        return false;
    }
    link->quiet = 0;
    forget_arrived(link, get16(packet), (uint32_t)get16(packet + 2) << 16 | get16(packet + 4));
    link->their_ms = get16(packet + 6);
    link->since_theirs = 0;
    link->heard = true;
    if (packet[10]) {
        float took = (float)(uint16_t)(link->clock_ms - get16(packet + 8)) / 1000;
        if (took < 5) { // it goes round every 65 seconds: more than this is an old one
            link->ping += (took - link->ping) * .15f;
        }
    }
    for (int at = HEAD + 2; at < size;) {
        uint16_t number = get16(packet + at + 1), here = get16(packet + at + 3);
        const uint8_t *data = packet + at + 5;
        if (packet[at]) {
            keep_piece(link, number, packet[at] == 2, data, here);
        } else if (!link->any_note || after(number, link->note_coming) > 0) { // one that is late is not good any more
            link->any_note = true;
            link->note_coming = number;
            keep_note(&link->notes_coming, data, here);
        }
        at += 5 + here;
    }
    return true;
}

/** @brief Time goes by. */
void link_time(Link *link, float dt) {
    link->clock_rest += dt * 1000;
    uint16_t whole = (uint16_t)link->clock_rest;
    link->clock_ms = (uint16_t)(link->clock_ms + whole);
    link->clock_rest -= whole;
    link->since_theirs += dt;
    link->quiet += dt;
    link->silent += dt;
    for (int i = 0; i < WINDOW; i++) {
        Piece *piece = &link->going[i];
        if (piece->here && piece->since >= 0) {
            piece->since += dt;
        }
    }
}

/** @brief Seconds to go and come back. */
float link_ping(const Link *link) {
    return link->ping;
}

/** @brief Seconds since anything has arrived. */
float link_quiet(const Link *link) {
    return link->quiet;
}

/** @brief Pieces that nobody has said yet that have arrived. */
int link_waiting(const Link *link) {
    int count = 0;
    for (int i = 0; i < WINDOW; i++) {
        count += link->going[i].here;
    }
    return count;
}
