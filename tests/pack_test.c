/**
 * @file pack_test.c
 * @brief Tests of the file that has all the others: what goes in comes out, nobody reads it from outside, and
 *   nothing can be changed.
 */
#include "check.h"
#include "platform/pack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void pack_chacha(const uint8_t k[32], uint32_t count, const uint32_t nonce[3], uint8_t *p, size_t n);
uint64_t pack_sip(const uint8_t k[16], const uint8_t *p, size_t n);
#define main pack_main
#include "../tools/pack.c"
#undef main

/** @brief A whole file. */
static uint8_t *whole(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    *n = (size_t)ftell(f);
    rewind(f);
    uint8_t *p = malloc(*n + 1);
    *n = fread(p, 1, *n, f);
    fclose(f);
    return p;
}

/** @brief Is this text somewhere in there? */
static bool has(const uint8_t *p, size_t n, const char *text) {
    size_t l = strlen(text);
    for (size_t i = 0; i + l <= n; i++) {
        if (!memcmp(p + i, text, l)) {
            return true;
        }
    }
    return false;
}

int main(void) {
    // the examples of whoever invented them: RFC 8439, 2.3.2, and the paper of SipHash
    uint8_t k[32], zero[64] = {0}, msg[15];
    static const uint8_t WANT[16] = {
        0x10, 0xF1, 0xE7, 0xE4, 0xD1, 0x3B, 0x59, 0x15, 0x50, 0x0F, 0xDD, 0x1F, 0xA3, 0x20, 0x71, 0xC4};
    for (int i = 0; i < 32; i++) {
        k[i] = (uint8_t)i;
    }
    for (int i = 0; i < 15; i++) {
        msg[i] = (uint8_t)i;
    }
    pack_chacha(k, 1, (const uint32_t[3]){0x09000000, 0x4A000000, 0}, zero, 64);
    check(!memcmp(zero, WANT, 16), "ChaCha20 is ChaCha20");
    check(pack_sip(k, msg, 15) == 0xA129CA6149BE45E5, "SipHash is SipHash");

    static const char *const NAMES[] = {"lang/es.txt", "lang/en.txt", "lang/ca.txt", "sfx/press.wav"};
    char *args[] = {"pack", "build/some.pak", "examples/hello/assets", (char *)NAMES[0], (char *)NAMES[1],
        (char *)NAMES[2], (char *)NAMES[3], NULL};
    size_t n = 0, len;
    check(!pack_main(7, args), "a pack is made");
    uint8_t *all = whole(args[1], &n);
    check(pack_good(all, n), "and it is good");
    bool same = true;
    for (int i = 0; i < 4; i++) {
        char path[200];
        size_t m = 0;
        snprintf(path, sizeof path, "examples/hello/assets/%s", NAMES[i]);
        uint8_t *real = whole(path, &m);
        const uint8_t *in = pack_find(all, n, NAMES[i], &len);
        same = same && real && in && len == m;
        if (same) {
            uint8_t *out = malloc(len);
            memcpy(out, in, len);
            pack_mix(pack_name(NAMES[i]), out, len);
            same = !memcmp(out, real, len);
            free(out);
        }
        free(real);
    }
    check(same, "each file comes out as it went in");
    check(!pack_find(all, n, "lang/fr.txt", &len), "and one that is not there, does not");
    check(!has(all, n, "hello = ") && !has(all, n, "lang") && !has(all, n, "RIFF"), "from outside, nothing is read");
    bool caught = true;
    for (size_t i = 0; i < n; i += i < 200 ? 1 : n / 40) {
        all[i] ^= 4;
        caught = caught && !pack_good(all, n);
        all[i] ^= 4;
    }
    check(caught && pack_good(all, n), "a single thing changed, wherever it is, and it is not good any more");
    check(!pack_good(all, n - 1) && !pack_good(all, 10) && !pack_good(all, 0) && !pack_good(NULL, 0),
        "nor cut, nor empty");
    free(all);
    return bad > 0;
}
