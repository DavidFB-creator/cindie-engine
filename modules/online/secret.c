/**
 * @file secret.c
 * @brief What two say to each other, closed. All that is difficult is done by Monocypher.
 */
#include "secret.h"
#include "../../third_party/monocypher/monocypher.h"
#include "udp.h"
#include <string.h>

/** What the keys are for, and which version: with another one, others come out. */
static const char PURPOSE[] = "cindie online 1";

/** @brief Writes the number of a packet, which is also what makes each one be closed in a different way. */
static void put_number(uint8_t *to, uint64_t number) {
    for (int i = 0; i < 8; i++) {
        to[i] = (uint8_t)(number >> (56 - 8 * i));
    }
}

/** @brief Makes two new keys. */
bool secret_pair(SecretPair *pair) {
    for (int i = 0; i < SECRET_KEY; i += 8) {
        uint64_t chance;
        if (!udp_secret(&chance)) {
            return false;
        }
        memcpy(pair->mine + i, &chance, 8);
        crypto_wipe(&chance, sizeof chance);
    }
    crypto_x25519_public_key(pair->open, pair->mine);
    return true;
}

/** @brief Agrees with the other one: there is a key for each way, which come from what only the two know and from the open keys of both. */
bool secret_agree(Secret *secret, const SecretPair *mine, const uint8_t theirs[SECRET_KEY], bool host) {
    static const uint8_t NOTHING[SECRET_KEY];
    uint8_t shared[SECRET_KEY], keys[2 * SECRET_KEY];
    memset(secret, 0, sizeof *secret);
    crypto_x25519(shared, mine->mine, theirs);
    if (!crypto_verify32(shared, NOTHING)) { // there are some keys made on purpose so that it always comes out the same
        return false;
    }
    crypto_blake2b_ctx hash;
    crypto_blake2b_init(&hash, sizeof keys);
    crypto_blake2b_update(&hash, (const uint8_t *)PURPOSE, sizeof PURPOSE);
    crypto_blake2b_update(&hash, shared, sizeof shared);
    crypto_blake2b_update(&hash, host ? mine->open : theirs, SECRET_KEY);
    crypto_blake2b_update(&hash, host ? theirs : mine->open, SECRET_KEY);
    crypto_blake2b_final(&hash, keys);
    memcpy(host ? secret->to_send : secret->to_receive, keys, SECRET_KEY);
    memcpy(host ? secret->to_receive : secret->to_send, keys + SECRET_KEY, SECRET_KEY);
    crypto_wipe(shared, sizeof shared);
    crypto_wipe(keys, sizeof keys);
    return true;
}

/** @brief Closes a packet: its number, its seal and what it says. */
int secret_close(Secret *secret, const uint8_t *head, int head_size, const uint8_t *plain, int size, uint8_t *out) {
    uint8_t nonce[24] = {0};
    put_number(nonce, ++secret->sent);
    memcpy(out, nonce, 8);
    crypto_aead_lock(out + SECRET_MORE, out + 8, secret->to_send, nonce, head, (size_t)head_size, plain, (size_t)size);
    return size + SECRET_MORE;
}

/** @brief Opens it. Nothing is written down of one that is not good: if it were, a false one could keep the good ones out. */
int secret_open(Secret *secret, const uint8_t *head, int head_size, const uint8_t *closed, int size, uint8_t *out) {
    uint8_t nonce[24] = {0};
    uint64_t number = 0;
    if (size <= SECRET_MORE) {
        return 0;
    }
    memcpy(nonce, closed, 8);
    for (int i = 0; i < 8; i++) {
        number = number << 8 | closed[i];
    }
    bool old = secret->newest >= SECRET_LATE && number <= secret->newest - SECRET_LATE;
    if (!number || old || secret->seen[number % SECRET_LATE] == number) {
        return 0;
    }
    if (crypto_aead_unlock(out, closed + 8, secret->to_receive, nonce, head, (size_t)head_size, closed + SECRET_MORE,
            (size_t)(size - SECRET_MORE))) {
        return 0;
    }
    secret->seen[number % SECRET_LATE] = number;
    secret->newest = number > secret->newest ? number : secret->newest;
    return size - SECRET_MORE;
}

/** @brief Takes keys out of memory. */
void secret_forget(void *what, int size) {
    crypto_wipe(what, (size_t)size);
}

/** @brief The first letters of a hash with key are as good as all of them for what lasts a minute. */
uint64_t secret_stamp(const uint8_t key[SECRET_KEY], const void *data, int size) {
    uint8_t hash[8];
    uint64_t number = 0;
    crypto_blake2b_keyed(hash, sizeof hash, key, SECRET_KEY, data, (size_t)size);
    for (int i = 0; i < 8; i++) {
        number = number << 8 | hash[i];
    }
    return number;
}
