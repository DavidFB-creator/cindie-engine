/**
 * @file together.c
 * @brief All of them play the same game at the same time.
 *
 * A packet says: up to which step is known of each one (4 bytes each), a step and its sum (4 and 4), the first step that comes (4), how many
 * (1), and what was pressed in each.
 */
#include "together.h"
#include <stdlib.h>
#include <string.h>

/** How many steps are kept. */
#define KEPT 128
/** How many can go in a packet. */
#define PACKED 32

/** @brief A game that all of them play: see together.h. */
struct Together {
    int players; ///< how many places
    int me; ///< which one is this
    int size; ///< bytes of what is pressed
    int late; ///< how many steps later it is used
    uint32_t step; ///< the next one
    bool here[TOGETHER_MOST]; ///< who is there
    uint32_t known[TOGETHER_MOST]; ///< what each one presses is known up to this step, without it
    uint32_t theirs[TOGETHER_MOST]; ///< up to which step each one knows what I press
    uint8_t pressed[TOGETHER_MOST][KEPT][TOGETHER_INPUT]; ///< what each one presses
    uint32_t sums[KEPT]; ///< what has come out here in each step
    uint32_t summed; ///< how many have one
    uint32_t their_step[TOGETHER_MOST]; ///< a step of each one, from 1
    uint32_t their_sum[TOGETHER_MOST]; ///< and what came out
    bool agrees; ///< all have come to the same
};

/** @brief Writes a number. */
static void put32(uint8_t *to, uint32_t v) {
    for (int i = 0; i < 4; i++) {
        to[i] = (uint8_t)(v >> (24 - 8 * i));
    }
}

/** @brief Reads it. */
static uint32_t get32(const uint8_t *from) {
    return (uint32_t)from[0] << 24 | (uint32_t)from[1] << 16 | (uint32_t)from[2] << 8 | from[3];
}

/** @brief Starts. In the first steps nobody has had time to press anything. */
Together *together_new(int players, unsigned here, int me, int size, int late) {
    if (players < 1 || players > TOGETHER_MOST || me < 0 || me >= players || size < 1 || size > TOGETHER_INPUT ||
        late < 1 || late > 20) {
        return NULL;
    }
    Together *together = calloc(1, sizeof *together);
    if (!together) {
        return NULL;
    }
    together->players = players;
    together->me = me;
    together->size = size;
    together->late = late;
    together->agrees = true;
    for (int i = 0; i < players; i++) {
        together->here[i] = here >> i & 1;
        together->known[i] = together->theirs[i] = (uint32_t)late;
    }
    return together;
}

/** @brief Gives its memory back. */
void together_free(Together *together) {
    free(together);
}

/** @brief Who is missing. */
int together_waits_for(const Together *together) {
    for (int i = 0; i < together->players; i++) {
        if (together->here[i] && together->known[i] <= together->step) {
            return i;
        }
    }
    return -1;
}

/** @brief Is somebody so far behind that what they need would be forgotten? */
static bool has_to_wait(const Together *together) {
    for (int i = 0; i < together->players; i++) {
        if (i != together->me && together->here[i] && together->known[together->me] - together->theirs[i] >= KEPT / 2) {
            return true;
        }
    }
    return false;
}

/** @brief Once in each step. */
bool together_step(Together *together, const void *mine, void *all) {
    if (together->here[together->me] && together->known[together->me] <= together->step + (uint32_t)together->late &&
        !has_to_wait(together)) {
        memcpy(together->pressed[together->me][together->known[together->me]++ % KEPT], mine, (size_t)together->size);
    }
    if (together_waits_for(together) >= 0) {
        return false;
    }
    for (int i = 0; i < together->players; i++) {
        uint8_t *to = (uint8_t *)all + i * together->size;
        if (together->step < together->known[i]) {
            memcpy(to, together->pressed[i][together->step % KEPT], (size_t)together->size);
        } else {
            memset(to, 0, (size_t)together->size);
        }
    }
    together->step++;
    return true;
}

/** @brief What has to be sent. */
int together_write(Together *together, uint8_t *packet, int room) {
    int head = together->players * 4 + 13;
    uint32_t from = together->known[together->me];
    for (int i = 0; i < together->players; i++) {
        if (i != together->me && together->here[i] && together->theirs[i] < from) {
            from = together->theirs[i];
        }
    }
    uint32_t count = together->known[together->me] - from;
    count = count > PACKED ? PACKED : count;
    if (head + (int)count * together->size > room) {
        return 0;
    }
    for (int i = 0; i < together->players; i++) {
        put32(packet + i * 4, together->known[i]);
    }
    uint8_t *at = packet + together->players * 4;
    put32(at, together->summed);
    put32(at + 4, together->summed ? together->sums[(together->summed - 1) % KEPT] : 0);
    put32(at + 8, from);
    at[12] = (uint8_t)count;
    for (uint32_t i = 0; i < count; i++) {
        memcpy(packet + head + i * (uint32_t)together->size, together->pressed[together->me][(from + i) % KEPT],
            (size_t)together->size);
    }
    return head + (int)count * together->size;
}

/** @brief Has somebody come to the same as this one? Only if that step has been played here and is still kept. */
static void compare(Together *together, int who) {
    uint32_t step = together->their_step[who];
    if (step && step <= together->summed && together->summed - step < KEPT) {
        together->agrees = together->agrees && together->sums[(step - 1) % KEPT] == together->their_sum[who];
        together->their_step[who] = 0;
    }
}

/** @brief What another one has sent. */
void together_read(Together *together, int from, const uint8_t *packet, int size) {
    int head = together->players * 4 + 13;
    if (from < 0 || from >= together->players || from == together->me || !together->here[from] || size < head) {
        return;
    }
    const uint8_t *at = packet + together->players * 4;
    uint32_t first = get32(at + 8), count = at[12], mine = get32(packet + together->me * 4);
    if (count > PACKED || size != head + (int)count * together->size || mine > together->known[together->me]) {
        return;
    }
    together->theirs[from] = mine > together->theirs[from] ? mine : together->theirs[from];
    for (uint32_t i = 0; i < count; i++) {
        // only the next one that is missing: with a gap it would not be known what goes in it, and too far ahead it would write over what is needed
        if (first + i == together->known[from] && together->known[from] < together->step + KEPT / 2) {
            memcpy(together->pressed[from][together->known[from]++ % KEPT],
                packet + head + i * (uint32_t)together->size, (size_t)together->size);
        }
    }
    if (!together->their_step[from] ||
        get32(at) <= together->summed) { // one that this one has not reached yet is kept until then
        together->their_step[from] = get32(at);
        together->their_sum[from] = get32(at + 4);
    }
    compare(together, from);
}

/** @brief After each step. */
void together_sum(Together *together, uint32_t sum) {
    together->sums[together->summed++ % KEPT] = sum;
    for (int i = 0; i < together->players; i++) {
        compare(together, i);
    }
}

/** @brief Have all come to the same? */
bool together_agrees(const Together *together) {
    return together->agrees;
}

/** @brief Somebody has left. All goes through the host, so nobody knows more than the host of what they pressed: it says what it knows. */
int together_leave(Together *together, int player, uint8_t *packet, int room) {
    if (player < 0 || player >= together->players || player == together->me || !together->here[player]) {
        return 0;
    }
    uint32_t known = together->known[player], count = known < PACKED ? known : PACKED;
    int size = 6 + (int)count * together->size;
    if (size > room) {
        return 0;
    }
    packet[0] = (uint8_t)player;
    put32(packet + 1, known);
    packet[5] = (uint8_t)count;
    for (uint32_t i = 0; i < count; i++) {
        memcpy(packet + 6 + i * (uint32_t)together->size, together->pressed[player][(known - count + i) % KEPT],
            (size_t)together->size);
    }
    together->here[player] = false;
    return size;
}

/** @brief The host says that somebody has left, and what they pressed until then. */
void together_left(Together *together, const uint8_t *packet, int size) {
    if (size < 6 || packet[0] >= together->players || packet[0] == together->me) {
        return;
    }
    int player = packet[0];
    uint32_t known = get32(packet + 1), count = packet[5];
    if (count > PACKED || count > known || size != 6 + (int)count * together->size) {
        return;
    }
    for (uint32_t i = 0; i < count; i++) {
        uint32_t step = known - count + i;
        if (step == together->known[player]) {
            memcpy(together->pressed[player][together->known[player]++ % KEPT],
                packet + 6 + i * (uint32_t)together->size, (size_t)together->size);
        }
    }
    together->here[player] = false;
}
