/**
 * @file online_test.c
 * @brief Several games in this computer that play with each other, directly and with the server: online_test PATH_OF_THE_SERVER
 */
#include "online/online.h"
#include "online/meet.h"
#include "online/udp.h"
#include "check.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <string.h>

/** How many games there can be in a test. */
#define GAMES 5
/** The door of the server in the tests. */
#define TEST_SERVER 27461

static Online *games[GAMES]; ///< all of them

/** @brief A new one. */
static Online *game(int i, const char *name, OnlineSetup setup) {
    setup.game = "dev.example.test";
    setup.version = setup.version ? setup.version : "1";
    setup.name = name;
    setup.only_here = true;
    setup.port = setup.port ? setup.port : 27470;
    return games[i] = online_new(&setup);
}

/** @brief All of them close. */
static void close_all(void) {
    for (int i = 0; i < GAMES; i++) {
        online_free(games[i]);
        games[i] = NULL;
    }
}

/** @brief A picture in all of them. */
static void picture(void) {
    for (int i = 0; i < GAMES; i++) {
        if (games[i]) {
            online_update(games[i], 1 / 60.f);
        }
    }
    SDL_Delay(1);
}

/** @brief Lets time go by until something is true, or those seconds of the game have gone by. */
#define WAIT(what, seconds)                                                                                            \
    for (int left_ = (int)((seconds) * 60); left_ > 0 && !(what); left_--) {                                           \
        picture();                                                                                                     \
    }

/** @brief The next message of one of them says this, and comes from that one. */
static bool hears(int i, const char *text, int from) {
    char data[ONLINE_LONG + 1];
    int who = -1, size = 0;
    WAIT((size = online_receive(games[i], &who, data, ONLINE_LONG)) > 0, 5);
    data[size] = 0;
    return size > 0 && who == from && !strcmp(data, text);
}

/** @brief One says something to another one, or to all. */
static bool says(int i, int to, const char *text) {
    return online_send(games[i], to, text, (int)strlen(text), true);
}

/** @brief The address of one of them, in this computer. */
static const char *address(int i) {
    static char text[32];
    online_address(games[i], text, sizeof text);
    return text;
}

/** @brief A host and three more, with a bad network, and without any server. */
static void test_direct(void) {
    for (int i = 0; i < 4; i++) {
        game(i, (const char *[]){"Ana", "Ben", "Cleo", "Dan"}[i], (OnlineSetup){.most = 4, .loses = .15f});
    }
    online_host(games[0], "The cave", true);
    for (int i = 1; i < 4; i++) {
        online_join(games[i], address(0));
        WAIT(online_state(games[i]) != ONLINE_JOINING, 12);
    }
    WAIT(online_count(games[0]) == 4 && online_count(games[1]) == 4 && online_count(games[2]) == 4 &&
             online_count(games[3]) == 4,
        5);
    check(online_count(games[0]) == 4 && online_count(games[3]) == 4,
        "three get into the room of a host, with 15 % lost");
    bool names = true;
    for (int i = 0; i < 4; i++) {
        names = names && !strcmp(online_player(games[i], 0)->name, "Ana") &&
                !strcmp(online_player(games[i], 1)->name, "Ben") && !strcmp(online_player(games[i], 3)->name, "Dan");
        names = names && online_me(games[i]) == i && online_is_host(games[i]) == !i;
    }
    check(names, "all know who is there, and who they are");
    says(0, ONLINE_ALL, "hello");
    check(hears(1, "hello", 0) && hears(2, "hello", 0) && hears(3, "hello", 0), "the host speaks to all");
    says(2, 3, "a secret");
    says(2, ONLINE_ALL, "to all");
    check(hears(3, "a secret", 2) && hears(3, "to all", 2) && hears(0, "to all", 2) && hears(1, "to all", 2),
        "one speaks to another one, and to all, and it is known who");
    static char big[ONLINE_LONG + 1], got[ONLINE_LONG + 1];
    memset(big, 'x', ONLINE_LONG);
    says(1, 2, big);
    int who, size = 0;
    WAIT((size = online_receive(games[2], &who, got, ONLINE_LONG)) > 0, 20);
    check(size == ONLINE_LONG && who == 1 && !strcmp(got, big), "something long arrives whole, through the host");
    int last = -1, count = 0;
    bool order = true;
    for (int i = 0; i < 300; i++) {
        online_send(games[1], 3, &i, sizeof i, false);
        picture();
        for (int v; online_receive(games[3], &who, &v, sizeof v) == sizeof v; count++) {
            order = order && v > last;
            last = v;
        }
    }
    check(order && count > 150 && count < 300,
        "what is only good for a moment does not wait for what gets lost, not even through the host");
    game(4, "Eve", (OnlineSetup){.most = 4});
    online_join(games[4], address(0));
    WAIT(online_state(games[4]) == ONLINE_OFF, 12);
    check(online_why(games[4]) == ONLINE_FULL, "a fifth one is told that it is full");
    online_kick(games[0], 2);
    WAIT(online_state(games[2]) == ONLINE_OFF && online_count(games[1]) == 3, 15);
    check(online_why(games[2]) == ONLINE_KICKED && online_count(games[0]) == 3, "the host can put somebody out");
    online_leave(games[3]);
    WAIT(online_count(games[0]) == 2 && online_count(games[1]) == 2, 15);
    check(online_count(games[0]) == 2 && online_count(games[1]) == 2, "when one leaves, the others know");
    online_leave(games[0]);
    WAIT(online_state(games[1]) == ONLINE_OFF, 15);
    check(online_state(games[1]) == ONLINE_OFF, "when the host leaves, it is over for all");
    close_all();
}

/** @brief With a very bad connection, whoever is put out knows it, and does not think that it has been cut. */
static void test_kicked(void) {
    bool all = true;
    for (int i = 0; i < 8 && all; i++) {
        game(0, "Ana", (OnlineSetup){.loses = .6f});
        game(1, "Ben", (OnlineSetup){.loses = .6f});
        online_host(games[0], "", false);
        online_join(games[1], address(0));
        WAIT(online_count(games[1]) == 2, 60);
        if (online_count(games[1]) == 2 &&
            online_count(games[0]) == 2) { // if they did not even meet, it says nothing of this
            online_kick(games[0], 1);
            WAIT(online_state(games[1]) == ONLINE_OFF, 15);
            all = online_why(games[1]) == ONLINE_KICKED;
        }
        close_all();
    }
    check(all, "and with more than half of it lost, they still know that they were put out");
}

/** @brief What goes wrong. */
static void test_wrong(void) {
    game(0, "Ana", (OnlineSetup){0});
    game(1, "Ben", (OnlineSetup){.version = "2"});
    game(2, "Cleo", (OnlineSetup){0});
    online_host(games[0], "", true);
    online_join(games[1], address(0));
    WAIT(online_state(games[1]) == ONLINE_OFF, 12);
    check(online_why(games[1]) == ONLINE_OTHER_VERSION, "another version is told so");
    online_join(games[2], "127.0.0.1:1");
    WAIT(online_state(games[2]) == ONLINE_OFF, 15);
    check(online_why(games[2]) == ONLINE_NO_ANSWER, "where there is nobody, it does not wait for ever");
    online_join_code(games[2], "ABCDE");
    check(online_state(games[2]) == ONLINE_OFF && online_why(games[2]) == ONLINE_NO_SERVER,
        "without a server there are no codes");
    online_join(games[2], address(0));
    WAIT(online_count(games[0]) == 2 && online_count(games[2]) == 2, 10);
    int64_t door = udp_open(0, true);
    UdpAddress host;
    udp_read(address(0), 0, &host);
    for (int i = 0; i < 20000; i++) { // whatever comes, with the letters that mean something
        uint8_t noise[300];
        int size = 1 + SDL_rand(299);
        for (int k = 0; k < size; k++) {
            noise[k] = (uint8_t)SDL_rand(256);
        }
        noise[0] = (uint8_t)"HWNDBPLAMR"[SDL_rand(10)];
        udp_send(door, host, noise, size);
        if (i % 200 == 0) {
            picture();
        }
    }
    udp_close(door);
    says(2, 0, "still here");
    check(hears(0, "still here", 1) && online_count(games[0]) == 2,
        "20000 packets of nonsense do not break it, nor put anybody out");
    online_free(games[2]); // it goes without its goodbye arriving
    games[2] = NULL;
    WAIT(online_count(games[0]) == 1, 15);
    check(online_count(games[0]) == 1, "and one that is gone is not waited for");
    close_all();
}

/** @brief Somebody who says hello again and again, each time as if it were another one, and never comes in. */
static void test_liar(void) {
    static uint8_t hello[80] = "H";
    memcpy(hello + 1 + 32 + 8, "dev.example.test\t1", 19);
    game(0, "Ana", (OnlineSetup){.most = 2});
    game(1, "Ben", (OnlineSetup){.most = 2});
    online_host(games[0], "", true);
    int64_t door = udp_open(0, true);
    UdpAddress host;
    udp_read(address(0), 0, &host);
    int longest = 0, bytes = 0;
    for (int i = 0; i < 300 && online_state(games[1]) != ONLINE_IN; i++) {
        for (int k = 0; k < 5; k++) {
            for (int b = 1; b < 33; b++) {
                hello[b] = (uint8_t)SDL_rand(256);
            }
            udp_send(door, host, hello, sizeof hello);
        }
        if (i == 10) { // the only place is already taken by one that is not real
            online_join(games[1], address(0));
        }
        picture();
        uint8_t answer[UDP_MOST];
        UdpAddress from;
        for (int size; (size = udp_receive(door, &from, answer, sizeof answer)) > 0; bytes += size) {
            longest = SDL_max(longest, size);
        }
    }
    check(online_state(games[1]) == ONLINE_IN, "who only pretends to come does not take the place of who does");
    check(longest <= 80 && bytes > 0, "and what they are answered is not longer than what they send");
    udp_close(door);
    close_all();
}

/** @brief One that does not read for a while, though what they are told has to arrive. */
static void test_stuck(void) {
    for (int i = 0; i < 3; i++) {
        game(i, (const char *[]){"Ana", "Ben", "Cleo"}[i], (OnlineSetup){.most = 3});
    }
    online_host(games[0], "", true);
    for (int i = 1; i < 3; i++) {
        online_join(games[i], address(0));
        WAIT(online_state(games[i]) != ONLINE_JOINING, 12);
    }
    WAIT(online_count(games[1]) == 3 && online_count(games[2]) == 3, 5);
    Online *stuck = games[2];
    games[2] = NULL;
    int sent = 0;
    for (int i = 0; i < 400; i++) { // less than it takes to be cut for saying nothing
        sent += online_send(games[1], 2, &sent, sizeof sent, true);
        picture();
    }
    games[2] = stuck;
    int next = 0, who;
    bool order = true;
    for (int i = 0; i < 600; i++) {
        picture();
        for (int v; online_receive(games[2], &who, &v, sizeof v) == sizeof v; next++) {
            order = order && v == next;
        }
    }
    check(order && (next == sent || online_state(games[2]) == ONLINE_OFF),
        "of what has to arrive nothing is missing: if it does not fit, they are cut, and they know");
    close_all();
}

/** @brief Is this text in those bytes? */
static bool has(const uint8_t *data, int size, const char *text) {
    int n = (int)strlen(text);
    for (int i = 0; i + n <= size; i++) {
        if (!memcmp(data + i, text, (size_t)n)) {
            return true;
        }
    }
    return false;
}

/** @brief Somebody on the way between two of them, who reads all, changes some and sends all again. */
static void test_spy(void) {
    game(0, "Anastasia", (OnlineSetup){0});
    game(1, "Bartholomew", (OnlineSetup){0});
    online_host(games[0], "", false);
    int64_t to_guest = udp_open(0, true), to_host = udp_open(0, true);
    UdpAddress host, guest = {0, 0}, from;
    udp_read(address(0), 0, &host);
    char text[32];
    SDL_snprintf(text, sizeof text, "127.0.0.1:%d", udp_port(to_guest));
    online_join(games[1], text);
    uint8_t data[UDP_MOST];
    bool read = false, order = true;
    int sent = 0, got = 0, passed = 0;
    for (int i = 0; i < 2400 && got < 300; i++) {
        picture();
        if (online_count(games[0]) == 2 && sent < 300) {
            SDL_snprintf(text, sizeof text, "attack at dawn %d", sent);
            sent += says(1, 0, text);
        }
        for (int way = 0; way < 2; way++) {
            for (int size; (size = udp_receive(way ? to_host : to_guest, &from, data, sizeof data)) > 0; passed++) {
                guest = way ? guest : from;
                read =
                    read || has(data, size, "attack") || has(data, size, "Anastasia") || has(data, size, "Bartholomew");
                int64_t door = way ? to_guest : to_host;
                UdpAddress to = way ? guest : host;
                if (passed % 5) { // one of each five only goes changed
                    udp_send(door, to, data, size);
                    udp_send(door, to, data, size);
                }
                if (data[0] !=
                    'H') { // the first one is open: changing it only keeps them from getting in, as cutting the cable would
                    data[SDL_rand(size)] ^= (uint8_t)(1 << SDL_rand(8));
                    udp_send(door, to, data, size);
                }
            }
        }
        char said[64];
        for (int who, size; (size = online_receive(games[0], &who, said, sizeof said - 1)) > 0; got++) {
            said[size] = 0;
            SDL_snprintf(text, sizeof text, "attack at dawn %d", got);
            order = order && !strcmp(said, text);
        }
    }
    check(got == 300 && order,
        "though somebody on the way changes and repeats packets, all arrives as it was sent, once");
    check(!read && passed > 300, "and whoever is on the way cannot read what they say, nor their names");
    udp_close(to_guest);
    udp_close(to_host);
    close_all();
}

/** @brief Rooms of the same network. */
static void test_near(void) {
    const OnlineRoom *rooms;
    game(0, "Ana", (OnlineSetup){.most = 3});
    game(1, "Ben", (OnlineSetup){0});
    online_host(games[0], "Ana's\troom", true);
    online_look(games[1], true);
    WAIT(online_rooms(games[1], &rooms) > 0, 5);
    int n = online_rooms(games[1], &rooms);
    check(n == 1 && rooms[0].near && !strcmp(rooms[0].name, "Ana's room") && rooms[0].count == 1 && rooms[0].most == 3,
        "a room of the same network is found on its own");
    if (n) {
        online_join_room(games[1], &rooms[0]);
    }
    WAIT(online_state(games[1]) != ONLINE_JOINING, 10);
    check(online_state(games[1]) == ONLINE_IN, "and can be entered");
    online_free(games[0]);
    games[0] = NULL;
    WAIT(online_rooms(games[1], &rooms) == 0, 8);
    check(online_rooms(games[1], &rooms) == 0, "when it closes, it goes from the list");
    close_all();
}

/** @brief Asks the server something as it is, and gives what it says, or "". */
static const char *ask_server(int64_t door, const char *word, const char *rest) {
    static char text[UDP_MOST + 1];
    static char cookie[20];
    UdpAddress server = {0x7F000001, TEST_SERVER}, from;
    for (int tries = 0; tries < 2; tries++) {
        memset(text, 0, sizeof text);
        SDL_snprintf(
            text, sizeof text, "%c%s\t%s%s%s\t", MEET_MARK, word, tries ? cookie : "0", *rest ? "\t" : "", rest);
        udp_send(door, server, text, SDL_max((int)strlen(text), MEET_LEAST));
        int size = udp_wait(door, 1000) ? udp_receive(door, &from, text, UDP_MOST) : 0;
        text[size] = 0;
        if (strncmp(text + 1, "COOKIE\t", 7) != 0) {
            break;
        }
        SDL_strlcpy(cookie, text + 8, sizeof cookie);
    }
    return text;
}

/** @brief Somebody who says that they are where they are not, so that others send there. */
static void test_reflection(void) {
    udp_start(); // no game is open here, and it is them who do it
    int64_t host = udp_open(0, true), liar = udp_open(0, true);
    char mine[24], comes[UDP_MOST + 1] = "";
    udp_write((UdpAddress){0x7F000001, udp_port(liar)}, mine, sizeof mine);
    UdpAddress from;
    bool open = strstr(ask_server(host, "OPEN", "dev.liar\t1\tRoom\t1\t4\t1\t192.168.1.5:900"), "ROOM");
    const char *told = ask_server(liar, "QUICK", "dev.liar\t1\t8.8.8.8:53");
    bool house = strstr(told, "192.168.1.5:900");
    if (udp_wait(host, 1000)) {
        comes[udp_receive(host, &from, comes, UDP_MOST)] = 0;
    }
    check(open && house && strstr(comes, "COMES") && !strstr(comes, "8.8.8.8") && strstr(comes, mine),
        "the server passes on an address of a house, but not one of somebody else");
    const char *alone = ask_server(host, "QUICK", "dev.liar\t1\t192.168.1.5:900");
    check(strstr(alone, "NONE") && !strstr(alone, "HOST"), "and nobody is sent to their own room");
    udp_close(host);
    udp_close(liar);
    udp_stop();
}

/** @brief What is said just before leaving arrives, and a room of oneself is not one to go to. */
static void test_last_words(void) {
    for (int who = 0; who < 2; who++) {
        for (int i = 0; i < 2; i++) {
            game(i, i ? "Ben" : "Ana", (OnlineSetup){.most = 3});
        }
        online_host(games[0], "", true);
        online_join(games[1], address(0));
        WAIT(online_count(games[0]) == 2 && online_count(games[1]) == 2, 10);
        bool said = online_send(games[who], ONLINE_ALL, "bye", 4, true);
        online_leave(games[who]); // in the same picture
        SDL_Delay(20);
        char word[16] = "";
        int from, got = 0;
        for (int i = 0; i < 60; i++) {
            picture();
            got += online_receive(games[!who], &from, word, sizeof word) == 4;
        }
        check(said && got == 1 && !strcmp(word, "bye"),
            who ? "the last thing that a guest says arrives" : "and so does that of the host");
        close_all();
    }
}

/** @brief The host tells all of them, and one does not keep up. */
static void test_all_but_one(void) {
    for (int i = 0; i < 3; i++) {
        game(i, (const char *[]){"Ana", "Ben", "Cleo"}[i], (OnlineSetup){.most = 3});
    }
    online_host(games[0], "", true);
    for (int i = 1; i < 3; i++) {
        online_join(games[i], address(0));
        WAIT(online_state(games[i]) != ONLINE_JOINING, 12);
    }
    WAIT(online_count(games[1]) == 3 && online_count(games[2]) == 3, 5);
    Online *stuck = games[2];
    games[2] = NULL;
    int said = 0, got = 0, from;
    for (int i = 0; i < 400; i++) {
        said += online_send(games[0], ONLINE_ALL, &i, sizeof i, true);
        picture();
        for (int v; online_receive(games[1], &from, &v, sizeof v) == sizeof v; got++) {
        }
    }
    for (int i = 0; i < 60; i++) {
        picture();
        for (int v; online_receive(games[1], &from, &v, sizeof v) == sizeof v; got++) {
        }
    }
    check(said == 400 && got == 400,
        "what is said to all arrives to those that keep up, and it is not said that it does not");
    games[2] = stuck;
    WAIT(online_state(games[2]) == ONLINE_OFF, 15);
    check(online_why(games[2]) == ONLINE_CUT && online_state(games[0]) == ONLINE_IN,
        "and the other one is told that they were cut, and not that the room was closed");
    close_all();
}

/** @brief With the server, which is another program. */
static void test_server(const char *path) {
    char port[8], where[32];
    SDL_snprintf(port, sizeof port, "%d", TEST_SERVER);
    SDL_snprintf(where, sizeof where, "localhost:%d", TEST_SERVER);
    SDL_Process *server = SDL_CreateProcess((const char *[]){path, port, "here", NULL}, false);
    check(server != NULL, "the server opens");
    if (!server) {
        return;
    }
    SDL_Delay(300);
    test_reflection();
    OnlineSetup with = {.server = where, .most = 3};
    for (int i = 0; i < 4; i++) {
        game(i, (const char *[]){"Ana", "Ben", "Cleo", "Dan"}[i], with);
    }
    online_host(games[0], "Private", false);
    WAIT(online_code(games[0])[0], 10);
    char code[CODE_LONG + 1];
    SDL_strlcpy(code, online_code(games[0]), sizeof code);
    check(strlen(code) == CODE_LONG, "a room gets a code");
    SDL_strlwr(code);
    online_join_code(games[1], code);
    WAIT(online_state(games[1]) != ONLINE_JOINING, 12);
    check(online_state(games[1]) == ONLINE_IN, "with it one gets in, even in small letters");
    online_join_code(games[2], "ZZZZZ");
    WAIT(online_state(games[2]) != ONLINE_JOINING, 12);
    check(online_why(games[2]) == ONLINE_NO_ROOM, "with another one, no");
    online_quick(games[2]);
    WAIT(online_state(games[2]) != ONLINE_JOINING, 12);
    check(online_why(games[2]) == ONLINE_NO_ROOM, "a room that is not open is not given to anybody");
    online_host(games[2], "Open", true);
    WAIT(online_code(games[2])[0], 10);
    const OnlineRoom *rooms;
    int n = 0;
    online_look(games[3], true);
    WAIT((n = online_rooms(games[3], &rooms)) > 0 && rooms[0].code[0], 6);
    WAIT(false, 2); // from the network and from the server
    n = online_rooms(games[3], &rooms);
    bool listed = false, secret = false;
    for (int i = 0; i < n; i++) {
        listed = listed || (n == 1 && !strcmp(rooms[i].name, "Open") && !strcmp(rooms[i].code, online_code(games[2])));
        secret = secret || !strcmp(rooms[i].name, "Private");
    }
    check(listed && !secret, "in the list there are only the open ones, and none twice");
    online_quick(games[3]);
    WAIT(online_state(games[3]) != ONLINE_JOINING, 12);
    check(online_state(games[3]) == ONLINE_IN && !strcmp(online_player(games[3], 0)->name, "Cleo"),
        "a quick match finds the open one");
    close_all();

    with.hides = true;
    game(0, "Ana", with);
    with.hides = false;
    game(1, "Ben", with);
    online_host(games[0], "Hidden", true);
    WAIT(online_code(games[0])[0], 10);
    online_join_code(games[1], online_code(games[0]));
    WAIT(online_state(games[1]) != ONLINE_JOINING, 12);
    WAIT(online_count(games[0]) == 2, 5);
    says(0, 1, "through the server");
    says(1, 0, "and back");
    check(hears(1, "through the server", 0) && hears(0, "and back", 1), "one that hides plays through the server");
    SDL_KillProcess(server, true);
    SDL_WaitProcess(server, true, NULL);
    SDL_DestroyProcess(server);
    WAIT(online_state(games[1]) == ONLINE_OFF, 15);
    check(online_why(games[1]) == ONLINE_CUT, "and if the server closes, they are cut");
    online_join_code(games[1], "ABCDE");
    WAIT(online_state(games[1]) == ONLINE_OFF, 15);
    check(online_why(games[1]) == ONLINE_NO_SERVER, "without it, it is said that it does not answer");
    close_all();
}

/** @brief All the tests of playing with others. */
int main(int argc, char **argv) {
    test_direct();
    test_kicked();
    test_wrong();
    test_liar();
    test_stuck();
    test_last_words();
    test_all_but_one();
    test_spy();
    test_near();
    if (argc > 1) {
        test_server(argv[1]);
    }
    return bad != 0;
}
