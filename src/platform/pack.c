/**
 * @file pack.c
 * @brief How the file with all the others is closed and opened: ChaCha20 so that it cannot be read, and
 *   SipHash-2-4 so that it cannot be
 * changed.
 */
#include "platform/pack.h"
#include <string.h>

/** The key, in two halves that say nothing on their own: 32 bytes to read, and 16 for the marks. */
static const uint8_t HALF[2][48] = {
    {0xDD, 0xDC, 0x70, 0x29, 0x27, 0x5C, 0xD1, 0xA5, 0x78, 0x02, 0x48, 0x9D, 0x38, 0x8A, 0xEF, 0xA5, 0xD5, 0xE3, 0x2D,
        0x00, 0x76, 0x0E, 0x83, 0xF4, 0xFF, 0x95, 0xBA, 0x88, 0x72, 0x9D, 0x66, 0xFD, 0x4D, 0x53, 0x49, 0x4F, 0x64,
        0x4E, 0x76, 0x2C, 0xB4, 0xA1, 0xA4, 0x19, 0x34, 0x0D, 0xC2, 0x1E},
    {0x0C, 0xF5, 0xE3, 0x50, 0x71, 0xF3, 0x29, 0x02, 0xC0, 0xDD, 0xDB, 0xD5, 0xB5, 0x8B, 0x68, 0x48, 0x9A, 0xD3, 0x73,
        0x7D, 0xE1, 0x1E, 0xEB, 0xD6, 0xEA, 0x80, 0x9D, 0xA4, 0xED, 0x58, 0xF1, 0xD9, 0xAE, 0xE7, 0x03, 0x4D, 0xEE,
        0x8D, 0x83, 0x83, 0x77, 0x2F, 0x82, 0xDD, 0x15, 0x60, 0x27, 0xB8}};

/** @brief One byte of the key. */
static uint8_t key(int i) {
    return HALF[0][i] ^ HALF[1][(i * 29 + 7) % 48];
}

/** @brief Turns the bits of a number to the left: those that go out come in again on the other side. */
static uint32_t left32(uint32_t v, int n) {
    return v << n | v >> (32 - n);
}

/** @brief The same as left32(), with twice as many bits. */
static uint64_t left64(uint64_t v, int n) {
    return v << n | v >> (64 - n);
}

/** @brief One step of ChaCha20. */
static void quarter(uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d) {
    *a += *b;
    *d = left32(*d ^ *a, 16);
    *c += *d;
    *b = left32(*b ^ *c, 12);
    *a += *b;
    *d = left32(*d ^ *a, 8);
    *c += *d;
    *b = left32(*b ^ *c, 7);
}

/**
 * @brief ChaCha20: the same thing closes and opens.
 * @param k 32 bytes of key
 * @param count the number of the first block
 * @param nonce three numbers that are never repeated with the same key
 * @param p what is closed or opened, in its place
 * @param n how many bytes
 */
void pack_chacha(const uint8_t k[32], uint32_t count, const uint32_t nonce[3], uint8_t *p, size_t n) {
    uint32_t s[16] = {0x61707865, 0x3320646E, 0x79622D32, 0x6B206574};
    for (int i = 0; i < 8; i++) {
        s[4 + i] = pack_get32(k + 4 * i);
    }
    s[12] = count;
    memcpy(s + 13, nonce, 3 * sizeof *nonce);
    for (size_t at = 0; at < n; at += 64, s[12]++) {
        uint32_t x[16];
        memcpy(x, s, sizeof x);
        for (int r = 0; r < 10; r++) {
            for (int i = 0; i < 4; i++) {
                quarter(x + i, x + 4 + i, x + 8 + i, x + 12 + i);
            }
            for (int i = 0; i < 4; i++) {
                quarter(x + i, x + 4 + (i + 1) % 4, x + 8 + (i + 2) % 4, x + 12 + (i + 3) % 4);
            }
        }
        for (size_t i = 0; i < 64 && at + i < n; i++) {
            p[at + i] ^= (uint8_t)((x[i / 4] + s[i / 4]) >> (8 * (i % 4)));
        }
    }
}

/**
 * @brief SipHash-2-4: a number that only whoever has the key can work out.
 * @param k 16 bytes of key
 * @param p what it is of
 * @param n how many bytes
 * @return the number
 */
uint64_t pack_sip(const uint8_t k[16], const uint8_t *p, size_t n) {
    uint64_t k0 = pack_get64(k), k1 = pack_get64(k + 8), a = k0 ^ 0x736F6D6570736575, b = k1 ^ 0x646F72616E646F6D,
             c = k0 ^ 0x6C7967656E657261, d = k1 ^ 0x7465646279746573;
    size_t whole = n / 8;
    for (size_t i = 0; i <= whole + 1; i++) {
        uint64_t m = 0;
        if (i < whole) {
            m = pack_get64(p + 8 * i);
        } else if (i == whole) { // what is left over, and how long it was
            for (size_t j = 0; j < n % 8; j++) {
                m |= (uint64_t)p[8 * whole + j] << (8 * j);
            }
            m |= (uint64_t)(n & 0xFF) << 56;
        } else {
            c ^= 0xFF;
        }
        d ^= m;
        for (int r = 0; r < (i > whole ? 4 : 2); r++) {
            a += b, b = left64(b, 13) ^ a, a = left64(a, 32);
            c += d, d = left64(d, 16) ^ c;
            a += d, d = left64(d, 21) ^ a;
            c += b, b = left64(b, 17) ^ c, c = left64(c, 32);
        }
        a ^= m;
    }
    return a ^ b ^ c ^ d;
}

/** @brief The mark of something, with the key of the game. */
uint64_t pack_mark(const uint8_t *p, size_t n) {
    uint8_t k[16];
    for (int i = 0; i < 16; i++) {
        k[i] = key(32 + i);
    }
    return pack_sip(k, p, n);
}

/** @brief A name as a number: which files there are is not seen either. */
uint64_t pack_name(const char *name) {
    return pack_mark((const uint8_t *)name, strlen(name));
}

/** @brief Closes or opens one of the files, in its place. */
void pack_mix(uint64_t name, uint8_t *p, size_t n) {
    uint8_t k[32];
    for (int i = 0; i < 32; i++) {
        k[i] = key(i);
    }
    pack_chacha(k, 0, (const uint32_t[3]){(uint32_t)name, (uint32_t)(name >> 32), 0x504E}, p, n);
}

/** @brief Is it whole, and just as it was made? */
bool pack_good(const uint8_t *all, size_t n) {
    return all && n >= PACK_HEAD_SIZE && !memcmp(all, PACK_MAGIC, 8) &&
           pack_get64(all + 8) == pack_mark(all + 16, n - 16) &&
           pack_get32(all + 16) <= (n - PACK_HEAD_SIZE) / PACK_ENTRY_SIZE;
}

/** @brief Looks for one of the files. pack_good() has to have said that it is right. */
const uint8_t *pack_find(const uint8_t *all, size_t n, const char *name, size_t *len) {
    uint64_t want = pack_name(name);
    uint32_t many = pack_get32(all + 16);
    for (uint32_t i = 0; i < many; i++) {
        const uint8_t *e = all + PACK_HEAD_SIZE + (size_t)i * PACK_ENTRY_SIZE;
        uint32_t at = pack_get32(e + 8), size = pack_get32(e + 12);
        if (pack_get64(e) == want && at <= n && size <= n - at) {
            *len = size;
            return all + at;
        }
    }
    return NULL;
}
