/**
 * @file secret.h
 * @brief What two say to each other, closed: whoever is on the way cannot read it, change it, or send it again.
 *
 * Each connection makes new keys, which are not kept anywhere: X25519 to agree on them, and XChaCha20-Poly1305 for each packet, both of
 * Monocypher. It does not say who is at the other side: somebody who was already in the middle when they met could pretend to be both.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/** Bytes of a key. */
#define SECRET_KEY 32
/** How much longer a packet is once it is closed: its number and its seal. */
#define SECRET_MORE 24
/** How many packets behind the newest one can still arrive. */
#define SECRET_LATE 512

/** @brief The two keys of one of them. */
typedef struct {
    uint8_t mine[SECRET_KEY]; ///< the one that is told to nobody
    uint8_t open[SECRET_KEY]; ///< the one that is sent to the other
} SecretPair;

/** @brief What the two of them have agreed on. */
typedef struct {
    uint8_t to_send[SECRET_KEY]; ///< closes what goes
    uint8_t to_receive[SECRET_KEY]; ///< opens what comes
    uint64_t sent; ///< how many have gone: a number is never used twice
    uint64_t newest; ///< the highest that has come
    uint64_t seen[SECRET_LATE]; ///< which ones have come, so that none is believed twice
} Secret;

bool secret_pair(SecretPair *pair); ///< makes two new keys; false if the system gives no random numbers
/** Agrees with the other, whose open key has arrived. One of them is the host, and the other is not. False if that key is good for nothing. */
bool secret_agree(Secret *secret, const SecretPair *mine, const uint8_t theirs[SECRET_KEY], bool host);
/**
 * @brief Closes a packet.
 * @param secret what they have agreed on
 * @param head what goes before it and can be read by all, but not changed
 * @param head_size how long it is
 * @param plain what has to be closed
 * @param size how long it is
 * @param out where it goes: `size` and SECRET_MORE bytes more
 * @return how long it is now
 */
int secret_close(Secret *secret, const uint8_t *head, int head_size, const uint8_t *plain, int size, uint8_t *out);
/** Opens it. How long what was inside is, or 0 if it has been changed, it is not for this one, or it had already come. */
int secret_open(Secret *secret, const uint8_t *head, int head_size, const uint8_t *closed, int size, uint8_t *out);
/** A number that comes out of some data and of a key: only whoever has the key can work it out. */
uint64_t secret_stamp(const uint8_t key[SECRET_KEY], const void *data, int size);
void secret_forget(void *what, int size); ///< takes keys out of memory, for real
