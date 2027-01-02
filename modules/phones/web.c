/**
 * @file web.c
 * @brief A very small web server: HTTP for the pages, and WebSocket (RFC 6455) to talk.
 */
#include "../net.h"
#include "web.h"

/** The longest question that a browser can make, in bytes. */
#define ASK_LONG 4096
/** Bytes that can wait to be sent to one of them, without a page. */
#define OUT_LONG 16384
/** Seconds that a question can take to arrive. */
#define ASK_S 5
/** Seconds that somebody can say nothing: the page says something every second. */
#define QUIET_S 8
/** How many can come from the same address: a browser opens several at once. */
#define SAME_HOUSE 12
/** Things that can wait to be told to the game. */
#define NEWS 512

/** @brief Somebody who is connected. */
typedef struct {
    bool here; ///< this place is taken
    bool talks; ///< it is not asking for a page any more: it is a conversation
    bool ends; ///< when all has been sent, it is closed
    int64_t door; ///< its socket
    uint32_t ip; ///< where it comes from
    float quiet; ///< seconds since it said something
    char in[ASK_LONG + 1]; ///< what has arrived and has not been read
    int in_long; ///< how much of it there is
    char out[OUT_LONG]; ///< what has to be sent
    int out_long; ///< how much of it there is
    const char *page; ///< after that, a page; NULL if there is none
    int page_long; ///< what is left of it
} Guest;

/** @brief Something that the game does not know yet. */
typedef struct {
    WebEvent what; ///< what has happened
    int who; ///< to whom
    char text[WEB_LONG + 1]; ///< what they have said
} News;

/** @brief A server: see web.h. */
struct Web {
    int64_t door; ///< where it listens
    uint16_t port; ///< which one it is
    char secret[32]; ///< what the address has to have
    const WebPage *pages; ///< what it gives
    int page_count; ///< how many
    Guest guests[WEB_MOST]; ///< who is connected
    News news[NEWS]; ///< what has happened, round and round
    int first; ///< the oldest one
    int count; ///< how many there are
};

/** @brief Is there so much waiting for the game that what somebody says would get lost? */
static bool is_full(const Web *w) {
    return w->count >= NEWS - 2 * WEB_MOST;
}

/** @brief Leaves something for the game. When there is too much, what they have just said is lost, but never that they have left. */
static void happens(Web *w, WebEvent what, int who, const char *text, int size) {
    if (what == WEB_SAID ? is_full(w) : w->count >= NEWS) {
        return;
    }
    News *n = &w->news[(w->first + w->count++) % NEWS];
    n->what = what;
    n->who = who;
    memcpy(n->text, text, (size_t)size);
    n->text[size] = 0;
}

/** @brief Closes what one of them talks through, once what was said to them has gone. With something unread, Windows would throw it away. */
static void close_line(int64_t door) {
    char rest[4096];
    shutdown(door, 1); // nothing more is going to be said
    for (int i = 0; i < 16 && recv(door, rest, sizeof rest, 0) > 0; i++) {
    }
    closesocket(door);
}

/** @brief One of them is not there any more. */
static void let_go(Web *w, int who) {
    Guest *g = &w->guests[who];
    if (g->here) {
        close_line(g->door);
        g->here = false;
        if (g->talks) {
            happens(w, WEB_LEFT, who, "", 0);
        }
    }
}

// ---------- what WebSocket asks for: SHA-1, only to show that the server knows what it is doing, and base64

/** @brief Turns the bits of a number round. */
static uint32_t turned(uint32_t x, int by) {
    return x << by | x >> (32 - by);
}

/** @brief SHA-1 of a short text, of up to 119 bytes. */
static void sha1(const char *text, uint8_t out[20]) {
    uint8_t block[128] = {0};
    size_t n = strlen(text), blocks = n < 56 ? 1 : 2;
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    memcpy(block, text, n);
    block[n] = 0x80;
    for (int i = 0; i < 4; i++) {
        block[blocks * 64 - 1 - (size_t)i] = (uint8_t)(n * 8 >> (8 * i));
    }
    for (size_t b = 0; b < blocks; b++) {
        uint32_t w[80], v[5];
        for (int i = 0; i < 16; i++) {
            const uint8_t *at = block + b * 64 + i * 4;
            w[i] = (uint32_t)at[0] << 24 | (uint32_t)at[1] << 16 | (uint32_t)at[2] << 8 | at[3];
        }
        for (int i = 16; i < 80; i++) {
            w[i] = turned(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        }
        memcpy(v, h, sizeof v);
        for (int i = 0; i < 80; i++) {
            uint32_t f = i < 20              ? (v[1] & v[2]) | (~v[1] & v[3])
                         : i >= 40 && i < 60 ? (v[1] & v[2]) | (v[1] & v[3]) | (v[2] & v[3])
                                             : v[1] ^ v[2] ^ v[3];
            const uint32_t K[4] = {0x5A827999, 0x6ED9EBA1, 0x8F1BBCDC, 0xCA62C1D6};
            uint32_t next = turned(v[0], 5) + f + v[4] + K[i / 20] + w[i];
            v[4] = v[3];
            v[3] = v[2];
            v[2] = turned(v[1], 30);
            v[1] = v[0];
            v[0] = next;
        }
        for (int i = 0; i < 5; i++) {
            h[i] += v[i];
        }
    }
    for (int i = 0; i < 20; i++) {
        out[i] = (uint8_t)(h[i / 4] >> (24 - 8 * (i % 4)));
    }
}

/** @brief Those 20 bytes in base64: 28 letters. */
static void base64(const uint8_t in[20], char out[29]) {
    static const char LETTERS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for (int i = 0; i < 7; i++) {
        uint32_t v = (uint32_t)in[i * 3] << 16 | (uint32_t)in[i * 3 + 1] << 8 | (i < 6 ? in[i * 3 + 2] : 0);
        for (int k = 0; k < 4; k++) {
            out[i * 4 + k] = LETTERS[v >> (18 - 6 * k) & 63];
        }
    }
    out[27] = '=';
    out[28] = 0;
}

// ---------- sending

/** @brief Leaves some bytes to be sent. If they do not fit, whoever has to read them is not reading. */
static bool leave(Guest *g, const void *data, int size) {
    if (g->out_long + size > OUT_LONG) {
        return false;
    }
    memcpy(g->out + g->out_long, data, (size_t)size);
    g->out_long += size;
    return true;
}

/** @brief Sends some bytes now, as many as fit. How many, or -1 if they are not there. */
static int send_now(const Guest *g, const char *data, int size) {
#ifdef MSG_NOSIGNAL
    int sent = (int)send(
        g->door, data, (size_t)size, MSG_NOSIGNAL); // on Linux, writing to somebody who has left would close the game
#else
    int sent = (int)send(g->door, data, size, 0);
#endif
    return sent >= 0 ? sent : net_would_wait() ? 0 : -1;
}

/** @brief Sends what is waiting. False if they are not there. */
static bool send_waiting(Guest *g) {
    if (g->out_long) {
        int sent = send_now(g, g->out, g->out_long);
        if (sent < 0) {
            return false;
        }
        g->out_long -= sent;
        memmove(g->out, g->out + sent, (size_t)g->out_long);
    }
    if (!g->out_long && g->page_long) {
        int sent = send_now(g, g->page, g->page_long);
        if (sent < 0) {
            return false;
        }
        g->page += sent;
        g->page_long -= sent;
    }
    return !g->ends || g->out_long || g->page_long;
}

/** @brief A message of WebSocket: what it is, how long, and what it says. */
static bool leave_message(Guest *g, int what, const char *data, int size) {
    uint8_t head[4] = {(uint8_t)(0x80 | what), (uint8_t)size};
    int head_long = 2;
    if (size > 125) {
        head[1] = 126;
        head[2] = (uint8_t)(size >> 8);
        head[3] = (uint8_t)size;
        head_long = 4;
    }
    return g->out_long + head_long + size <= OUT_LONG && leave(g, head, head_long) && leave(g, data, size);
}

// ---------- the questions of a browser

/** @brief Answers with a page, or only with a number that says why there is none. */
static void answer(Guest *g, int number, const WebPage *page) {
    char head[512];
    int n = snprintf(head, sizeof head,
        "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %d\r\nConnection: close\r\nCache-Control: "
        "no-store\r\nReferrer-Policy: no-referrer\r\n"
        "X-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\nContent-Security-Policy: default-src 'self' "
        "'unsafe-inline' data:; connect-src 'self' ws:\r\n\r\n",
        number, number == 200 ? "OK" : "No", page ? page->kind : "text/plain", page ? page->size : 0);
    leave(g, head, n);
    g->page = page ? page->data : NULL;
    g->page_long = page ? page->size : 0;
    g->ends = true;
}

/** @brief One of the lines that come with a question, without the case of its name mattering. False if it is not there, or is too long. */
static bool line_of(const char *ask, const char *name, char *out, size_t room) {
    size_t n = strlen(name);
    for (const char *at = strstr(ask, "\r\n"); at; at = strstr(at, "\r\n")) {
        at += 2;
        size_t i = 0;
        while (i < n && (at[i] | 32) == name[i]) {
            i++;
        }
        if (i == n && at[i] == ':') {
            at += n + 1;
            at += strspn(at, " \t");
            size_t size = strcspn(at, "\r\n");
            if (size >= room) {
                return false;
            }
            memcpy(out, at, size);
            out[size] = 0;
            return true;
        }
    }
    return false;
}

/**
 * @brief Has it been asked for by a number, and not by a name? A page from outside could make a name of its own point here, and then its
 * code would be able to talk with the game as if it were from it: it is asked for by that name, and that is how it is known.
 */
static bool asked_by_number(const char *host) {
    return *host && (strspn(host, "0123456789.:") == strlen(host) || !strncmp(host, "localhost:", 10));
}

/** @brief The page wants to talk. */
static void start_talking(Web *w, int who, const char *ask, const char *host) {
    Guest *g = &w->guests[who];
    char key[64], from[128], expected[128], hash[29], head[256], whole[128];
    uint8_t digest[20];
    snprintf(expected, sizeof expected, "http://%s", host);
    if (!line_of(ask, "sec-websocket-key", key, sizeof key) || !line_of(ask, "origin", from, sizeof from) ||
        strcmp(from, expected)) {
        answer(g, 403, NULL); // another page of that phone has no business here
        return;
    }
    snprintf(whole, sizeof whole, "%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", key);
    sha1(whole, digest);
    base64(digest, hash);
    int n = snprintf(head, sizeof head,
        "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: "
        "%s\r\n\r\n",
        hash);
    leave(g, head, n);
    g->talks = true;
    happens(w, WEB_CAME, who, "", 0);
}

/** @brief A question has arrived whole. */
static void on_question(Web *w, int who) {
    Guest *g = &w->guests[who];
    char path[256] = "", host[80];
    size_t secret = strlen(w->secret);
    if (sscanf(g->in, "GET /%255s", path) != 1 || !line_of(g->in, "host", host, sizeof host) ||
        !asked_by_number(host) || strncmp(path, w->secret, secret)) {
        answer(g, 404, NULL);
        return;
    }
    const char *rest = path + secret;
    rest += *rest == '/';
    if (!strcmp(rest, "talk")) {
        start_talking(w, who, g->in, host);
        return;
    }
    for (int i = 0; i < w->page_count; i++) {
        if (!strcmp(rest, w->pages[i].path)) {
            answer(g, 200, &w->pages[i]);
            return;
        }
    }
    answer(g, 404, NULL);
}

// ---------- what they say

/** @brief The next message of one of them. How many bytes it takes, 0 if it is not whole yet, or -1 if it is not as it should. */
static int on_message(Web *w, int who) {
    Guest *g = &w->guests[who];
    uint8_t *in = (uint8_t *)g->in;
    if (g->in_long < 2) {
        return 0;
    }
    int what = in[0] & 15, size = in[1] & 127, head = 2;
    if (!(in[0] & 128) || in[0] & 112 || !(in[1] & 128) ||
        size == 127) { // in pieces, with something added, without a mask or enormous
        return -1;
    }
    if (g->in_long < 6) {
        return 0;
    }
    if (size == 126) {
        size = in[2] << 8 | in[3];
        head = 4;
    }
    if (size > WEB_LONG) {
        return -1;
    }
    if (g->in_long < head + 4 + size) {
        return 0;
    }
    char *text = g->in + head + 4;
    for (int i = 0; i < size; i++) {
        text[i] ^= g->in[head + i % 4];
    }
    if (what == 1) {
        happens(w, WEB_SAID, who, text, size);
    } else if (what == 9) { // are you there?
        leave_message(g, 10, text, size);
    } else if (what != 10) {
        return -1;
    }
    return head + 4 + size;
}

/** @brief Reads what has arrived from one of them. False if they have to go. */
static bool hear(Web *w, int who) {
    Guest *g = &w->guests[who];
    if (g->talks && is_full(w)) {
        return true; // the game is late: it waits in its place, and nothing of it is lost
    }
    int room = ASK_LONG - g->in_long, got = room ? (int)recv(g->door, g->in + g->in_long, (size_t)room, 0) : -1;
    if (room && (got == 0 || (got < 0 && !net_would_wait()))) {
        return false;
    }
    if (g->ends || (got < 0 && !g->talks)) {
        return true;
    }
    g->in_long += got > 0 ? got : 0;
    g->in[g->in_long] = 0;
    if (g->talks) { // also what arrived before, and had no room then
        g->quiet = got > 0 ? 0 : g->quiet;
        for (int took; !is_full(w) && (took = on_message(w, who)) != 0;) {
            if (took < 0) {
                return false;
            }
            g->in_long -= took;
            memmove(g->in, g->in + took, (size_t)g->in_long + 1);
        }
    } else {
        const char *end = strstr(g->in, "\r\n\r\n");
        if (end) {
            on_question(w, who);
            g->in_long = 0; // a browser waits for the answer before saying anything else
        }
    }
    return g->in_long < ASK_LONG || is_full(w);
}

/** @brief Lets in whoever is at the door, if there is room. */
static void let_in(Web *w) {
    for (int times = 0; times < 16; times++) {
        struct sockaddr_in from;
        socklen_t size = sizeof from;
        int64_t door = (int64_t)accept(w->door, (struct sockaddr *)&from, &size);
        if (door < 0) {
            return;
        }
        uint32_t ip = ntohl(from.sin_addr.s_addr);
        int place = -1, same = 0;
        for (int i = 0; i < WEB_MOST; i++) {
            place = place < 0 && !w->guests[i].here ? i : place;
            same += w->guests[i].here && w->guests[i].ip == ip;
        }
        int now = 1;
        if (place < 0 || (same >= SAME_HOUSE && ip != 0x7F000001) || !net_never_waits(door)) {
            closesocket(door);
            continue;
        }
        setsockopt(door, IPPROTO_TCP, TCP_NODELAY, (const char *)&now,
            sizeof now); // what is small goes at once, without waiting for more
        Guest *g = &w->guests[place];
        g->here = true;
        g->talks = g->ends = false;
        g->door = door;
        g->ip = ip;
        g->quiet = 0;
        g->in_long = g->out_long = g->page_long = 0;
    }
}

/** @brief Once per picture. */
void web_update(Web *w, float dt) {
    let_in(w);
    for (int i = 0; i < WEB_MOST; i++) {
        Guest *g = &w->guests[i];
        if (!g->here) {
            continue;
        }
        g->quiet += dt;
        if (!hear(w, i) || !send_waiting(g) || g->quiet > (g->talks ? QUIET_S : ASK_S)) {
            let_go(w, i);
        }
    }
}

/** @brief What has happened. */
WebEvent web_next(Web *w, int *who, char *text, int room) {
    if (!w->count) {
        return WEB_NOTHING;
    }
    const News *n = &w->news[w->first];
    w->first = (w->first + 1) % NEWS;
    w->count--;
    *who = n->who;
    snprintf(text, (size_t)room, "%s", n->text);
    return n->what;
}

/** @brief Tells something to one of them. */
bool web_say(Web *w, int who, const char *text) {
    if (who < 0 || who >= WEB_MOST || !w->guests[who].here || !w->guests[who].talks) {
        return false;
    }
    if (!leave_message(&w->guests[who], 1, text, (int)strlen(text))) {
        let_go(w, who); // it has not read anything for so long that it does not fit
        return false;
    }
    return true;
}

/** @brief Lets one of them go. */
void web_close(Web *w, int who) {
    if (who >= 0 && who < WEB_MOST && w->guests[who].here) {
        send_waiting(&w->guests[who]);
        let_go(w, who);
    }
}

/** @brief Opens it. */
Web *web_new(uint16_t port, bool only_here, const char *secret, const WebPage *pages, int count) {
    Web *w = calloc(1, sizeof *w);
    if (!w || !net_start()) {
        free(w);
        return NULL;
    }
    w->door = -1;
    for (int i = 0; i < 10 && w->door < 0; i++) {
        struct sockaddr_in here = {.sin_family = AF_INET, .sin_port = htons((uint16_t)(port + i))};
        here.sin_addr.s_addr = htonl(only_here ? 0x7F000001 : 0);
        w->door = (int64_t)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
#ifndef _WIN32
        int yes =
            1; // on Linux, a door that has just been closed can be opened again; on Windows this would let another program take it
        setsockopt(w->door, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
#endif
        if (w->door >= 0 && (bind(w->door, (struct sockaddr *)&here, sizeof here) || listen(w->door, 16) ||
                                !net_never_waits(w->door))) {
            closesocket(w->door);
            w->door = -1;
        }
        w->port = (uint16_t)(port + i);
    }
    if (w->door < 0) {
        net_stop();
        free(w);
        return NULL;
    }
    snprintf(w->secret, sizeof w->secret, "%s", secret);
    w->pages = pages;
    w->page_count = count;
    return w;
}

/** @brief Closes it. */
void web_free(Web *w) {
    if (w) {
        for (int i = 0; i < WEB_MOST; i++) {
            if (w->guests[i].here) {
                send_waiting(&w->guests[i]);
                close_line(w->guests[i].door);
            }
        }
        closesocket(w->door);
        net_stop();
        free(w);
    }
}

/** @brief The door that it has. */
uint16_t web_port(const Web *w) {
    return w->port;
}
