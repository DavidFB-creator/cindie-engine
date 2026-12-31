/**
 * @file link_test.c
 * @brief Tests of the connection: with a network made up that loses, repeats, delays and spoils what goes through it.
 */
#include "online/link.h"
#include "online/udp.h"
#include "check.h"
#include "rules/chance.h"
#include <stdlib.h>
#include <string.h>

/** @brief A packet on its way. */
typedef struct {
    bool here; ///< there is one
    float left; ///< seconds until it arrives
    int size; ///< how long it is
    uint8_t data[UDP_MOST]; ///< what it says
} Going;

/** @brief A bad network, in one direction. */
typedef struct {
    Going going[600]; ///< what is on its way
    float loses, repeats, spoils; ///< how often, from 0 to 1
    float least, most; ///< how long it takes, in seconds
} Net;

static unsigned seed = 5; ///< where chance is

/** @brief Something is sent through it. */
static void net_send(Net *net, const uint8_t *data, int size) {
    int copies = chance_yes(&seed, net->loses) ? 0 : chance_yes(&seed, net->repeats) ? 2 : 1;
    for (int i = 0; i < 600 && copies; i++) {
        if (!net->going[i].here) {
            Going *g = &net->going[i];
            *g = (Going){.here = true, .left = chance_between(&seed, net->least, net->most), .size = size};
            memcpy(g->data, data, (size_t)size);
            if (chance_yes(&seed, net->spoils)) {
                g->size = 1 + chance_index(&seed, size);
                g->data[chance_index(&seed, g->size)] ^= (uint8_t)(1 << chance_index(&seed, 8));
            }
            copies--;
        }
    }
}

/** @brief A bit of time: what each one says goes, and what has arrived is given. */
static void tick(Link *a, Link *b, Net *there, Net *back, float dt) {
    Link *links[2] = {a, b};
    Net *nets[2] = {there, back};
    uint8_t packet[UDP_MOST];
    for (int i = 0; i < 2; i++) {
        link_time(links[i], dt);
        for (int n, k = 0; k < 40 && (n = link_pack(links[i], packet, sizeof packet)) > 0; k++) {
            net_send(nets[i], packet, n);
        }
        for (int k = 0; k < 600; k++) {
            Going *g = &nets[i]->going[k];
            if (g->here && (g->left -= dt) <= 0) {
                link_unpack(links[!i], g->data, g->size);
                g->here = false;
            }
        }
    }
}

/** @brief A thousand messages for sure, through a network like this. True if all arrive, once and in order. */
static bool all_arrive(float loses, float most, float *seconds) {
    static Net there, back;
    there = back = (Net){.loses = loses, .repeats = .1f, .least = .02f, .most = most};
    Link *a = link_new(), *b = link_new();
    int sent = 0, got = 0;
    bool right = true;
    float time = 0;
    static char text[LINK_LONG], out[LINK_LONG];
    while (got < 1000 && time < 120) {
        for (int k = 0; k < 3 && sent < 1000; k++) {
            int size = 4 + sent * 37 % 2500; // some in one piece, and some in three
            memset(text, 'a' + sent % 26, (size_t)size);
            memcpy(text, &sent, 4);
            sent += link_send(a, text, size, true);
        }
        tick(a, b, &there, &back, 1 / 60.f);
        for (int n; (n = link_receive(b, out, sizeof out, NULL)) > 0; got++) {
            int number;
            memcpy(&number, out, 4);
            right = right && number == got && n == 4 + got * 37 % 2500 &&
                    (n == 4 || (out[4] == 'a' + got % 26 && out[n - 1] == 'a' + got % 26));
        }
        time += 1 / 60.f;
    }
    for (int i = 0; i < 300; i++) {
        tick(a, b, &there, &back, 1 / 60.f);
    }
    right = right && !link_waiting(a) && !link_receive(b, out, sizeof out, NULL);
    link_free(a);
    link_free(b);
    *seconds = time;
    return right && got == 1000;
}

/** @brief What is not sure: it can get lost, but an old one never comes after a new one. */
static void test_loose(void) {
    static Net there, back;
    there = back = (Net){.loses = .2f, .repeats = .2f, .least = .01f, .most = .15f};
    Link *a = link_new(), *b = link_new();
    int last = -1, got = 0;
    bool order = true;
    for (int i = 0; i < 1000; i++) {
        link_send(a, &i, sizeof i, false);
        tick(a, b, &there, &back, 1 / 60.f);
        int number;
        while (link_receive(b, &number, sizeof number, NULL) == sizeof number) {
            order = order && number > last;
            last = number;
            got++;
        }
    }
    check(order && got > 250 && got < 1000 && last > 980,
        "what is not sure can get lost, but it never goes back in time");
    check(link_ping(a) > .05f && link_ping(a) < .35f, "it is known how long it takes to go and come back");
    link_free(a);
    link_free(b);
}

/** @brief Everything that anybody could send, to break it. */
static void test_mad(void) {
    static Net there, back;
    there = back = (Net){.loses = .1f, .spoils = .3f, .least = .01f, .most = .05f};
    Link *a = link_new(), *b = link_new();
    char out[LINK_LONG];
    for (int i = 0; i < 3000; i++) {
        link_send(a, "hello", 5, i % 2);
        tick(a, b, &there, &back, 1 / 60.f);
        while (link_receive(b, out, sizeof out, NULL) > 0) {
        }
        uint8_t noise[200];
        int size = 1 + chance_index(&seed, 200);
        for (int k = 0; k < size; k++) {
            noise[k] = (uint8_t)chance_index(&seed, 256);
        }
        link_unpack(b, noise, size);
    }
    check(true, "nothing that arrives spoiled or made up breaks it");
    static uint8_t big[LINK_LONG + 1];
    Link *c = link_new();
    check(!link_send(c, big, LINK_LONG + 1, true) && !link_send(c, big, LINK_SHORT + 1, false) &&
              !link_send(c, big, 0, true),
        "what is too long is not sent");
    int fit = 0;
    while (fit < 1000 && link_send(c, big, 1000, true)) {
        fit++;
    }
    check(fit > 100 && fit < 1000, "if nobody answers, there is an end to what waits");
    link_free(a);
    link_free(b);
    link_free(c);
}

/** @brief Real datagrams, in this computer. */
static void test_udp(void) {
    UdpAddress a, b, from;
    char text[32];
    check(udp_read("192.168.1.20:27440", 1, &a) && a.ip == 0xC0A80114 && a.port == 27440 &&
              udp_read("10.0.0.1", 99, &b) && b.port == 99,
        "addresses are read");
    check(!udp_read("not an address", 1, &b) && !udp_read("1.2.3.4:0", 1, &b) && !udp_read("1.2.3.4:99999", 1, &b) &&
              !udp_read("", 1, &b),
        "and what is not one, is not");
    udp_write(a, text, sizeof text);
    check(!strcmp(text, "192.168.1.20:27440"), "and written");
    if (!udp_start()) {
        check(false, "there is a network");
        return;
    }
    int64_t one = udp_open(0, true), two = udp_open(0, true);
    check(one >= 0 && two >= 0 && udp_port(two) > 0, "two doors are opened");
    udp_send(one, (UdpAddress){0x7F000001, udp_port(two)}, "hello", 5);
    int got = udp_wait(two, 1000) ? udp_receive(two, &from, text, sizeof text) : 0;
    check(got == 5 && !memcmp(text, "hello", 5) && from.port == udp_port(one),
        "what goes in through one comes out through the other");
    udp_send(one, (UdpAddress){0x7F000001, 1}, "nobody",
        6); // nobody is there: Windows says so later, and it does not have to matter
    udp_wait(one, 50);
    udp_receive(one, &from, text, sizeof text);
    udp_send(two, (UdpAddress){0x7F000001, udp_port(one)}, "still", 5);
    got = udp_wait(one, 1000) ? udp_receive(one, &from, text, sizeof text) : 0;
    check(got == 5, "writing to somebody who is not there does not close it");
    udp_close(one);
    udp_close(two);
    udp_stop();
}

/** @brief All the tests of the connection. */
int main(void) {
    float seconds;
    check(all_arrive(0, .03f, &seconds) && seconds < 12, "through a good network, all arrive");
    check(all_arrive(.05f, .12f, &seconds), "with 5 % lost and out of order, all arrive too, once and in order");
    printf("     in %.1f seconds\n", (double)seconds);
    check(all_arrive(.3f, .3f, &seconds), "and even with 30 % lost");
    printf("     in %.1f seconds\n", (double)seconds);
    test_loose();
    test_mad();
    test_udp();
    return bad != 0;
}
