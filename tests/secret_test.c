/**
 * @file secret_test.c
 * @brief Tests of what goes closed: that only the two of them can open it, and that nobody can change it or send it again.
 */
#include "online/secret.h"
#include "../third_party/monocypher/monocypher.h"
#include "check.h"
#include <string.h>

/** @brief Reads bytes written as letters. */
static void bytes_of(const char *text, uint8_t *out, int count) {
    for (int i = 0; i < count; i++) {
        unsigned int v = 0;
        sscanf(text + 2 * i, "%2x", &v);
        out[i] = (uint8_t)v;
    }
}

/** @brief The example of RFC 7748, 6.1: that the library, built like this, does what everybody else does. */
static void test_known(void) {
    uint8_t alice[32], bob[32], open[32], expected[32], shared[32];
    bytes_of("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a", alice, 32);
    bytes_of("5dab087e624a8a4b79e17f8b83800ee66f3bb1292618b6fd1c2f8b27ff88e0eb", bob, 32);
    crypto_x25519_public_key(open, bob);
    bytes_of("de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f", expected, 32);
    check(!memcmp(open, expected, 32), "the open key of the example of RFC 7748 comes out");
    crypto_x25519(shared, alice, open);
    bytes_of("4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742", expected, 32);
    check(!memcmp(shared, expected, 32), "and what the two of them share, too");
}

/** @brief All the tests of what goes closed. */
int main(void) {
    static Secret host, guest, other;
    SecretPair a, b, c;
    uint8_t out[600], back[600], copy[600];
    const uint8_t head[3] = {1, 2, 3};
    const char *text = "the queen of hearts";
    int size = (int)strlen(text);
    test_known();
    check(secret_pair(&a) && secret_pair(&b) && secret_pair(&c) && memcmp(a.mine, b.mine, 32), "each time, new keys");
    check(secret_agree(&host, &a, b.open, true) && secret_agree(&guest, &b, a.open, false) &&
              secret_agree(&other, &c, a.open, false),
        "they agree");
    check(!memcmp(host.to_send, guest.to_receive, 32) && !memcmp(host.to_receive, guest.to_send, 32) &&
              memcmp(host.to_send, host.to_receive, 32),
        "on one key for each way");
    int closed = secret_close(&host, head, 3, (const uint8_t *)text, size, out);
    bool seen = false;
    for (int i = 0; i + 5 < closed; i++) {
        seen = seen || !memcmp(out + i, "queen", 5);
    }
    check(closed == size + SECRET_MORE && !seen, "what is closed cannot be read");
    check(!secret_open(&other, head, 3, out, closed, back), "somebody else cannot open it");
    bool changed = false;
    for (int i = 0; i < closed * 8; i++) {
        memcpy(copy, out, (size_t)closed);
        copy[i / 8] ^= (uint8_t)(1 << i % 8);
        changed = changed || secret_open(&guest, head, 3, copy, closed, back);
    }
    for (int i = 0; i < closed; i++) {
        changed = changed || secret_open(&guest, head, 3, out, i, back);
    }
    check(!changed && !secret_open(&guest, (const uint8_t[]){1, 2, 4}, 3, out, closed, back),
        "with a single bit changed, or cut, it does not open");
    check(secret_open(&guest, head, 3, out, closed, back) == size && !memcmp(back, text, (size_t)size),
        "the other one opens it");
    check(!secret_open(&guest, head, 3, out, closed, back), "but only once");
    check(!secret_open(&host, head, 3, out, closed, back), "and it cannot be sent back to whoever wrote it");
    static uint8_t many[1200][64];
    bool ok = true;
    for (int i = 0; i < 1200; i++) {
        secret_close(&host, head, 3, (const uint8_t *)&i, 4, many[i]);
    }
    for (int i = 0; i < 1200; i++) { // in pairs the other way round, as they can come
        ok = ok && secret_open(&guest, head, 3, many[i ^ 1], 4 + SECRET_MORE, back) == 4;
    }
    check(ok, "out of order they open too");
    for (int i = 0; i < 1200; i++) {
        ok = ok && !secret_open(&guest, head, 3, many[i], 4 + SECRET_MORE, back);
    }
    check(ok, "and none of them twice, however old");
    static const uint8_t NOTHING[32];
    check(!secret_agree(&other, &c, NOTHING, false), "a key made to know what comes out is not taken");
    return bad != 0;
}
