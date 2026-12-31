/**
 * @file pack.h
 * @brief All the files of the game in a single one, closed: so that nobody reads what comes later, or changes it,
 *   just by opening a folder.
 *
 * It keeps out whoever is curious, and not whoever takes the program apart: to open it, the program has to have
 * the key inside.
 * tools/pack.c makes it, and platform/asset.c reads from it.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** The word that it starts with. */
#define PACK_MAGIC "CEPACK1"
/** Bytes before the list of files: the word, the mark and how many files there are. */
#define PACK_HEAD_SIZE 20
/** What is noted of each file: its name, as a number; where it starts and how long it is. */
#define PACK_ENTRY_SIZE 16

uint64_t pack_name(const char *name); ///< the number of a name
uint64_t pack_mark(const uint8_t *p, size_t n); ///< a mark that changes if anything of this changes
void pack_mix(uint64_t name, uint8_t *p, size_t n); ///< closes a file or, if it was closed, opens it
bool pack_good(const uint8_t *all, size_t n); ///< is it a whole pack that nobody has changed?
/** Where a file starts, still closed, and how long it is; or NULL. */
const uint8_t *pack_find(const uint8_t *all, size_t n, const char *name, size_t *len);

/** @brief The numbers of the file, always with the smallest byte first. */
static inline uint32_t pack_get32(const uint8_t *p) {
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/** @brief The same, with twice as many bytes. */
static inline uint64_t pack_get64(const uint8_t *p) {
    return pack_get32(p) | (uint64_t)pack_get32(p + 4) << 32;
}
