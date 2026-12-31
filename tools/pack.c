/**
 * @file pack.c
 * @brief Puts all the files of the game in a single one that cannot be read or changed: see src/platform/pack.h.
 *   CMake runs it.
 *
 *   pack OUTPUT FOLDER NAME...     FOLDER is assets, and each NAME is a file inside it, such as lang/en.txt
 */
#include "platform/pack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** @brief Writes a number of 32 bits, with its lowest byte first. */
static void put32(uint8_t *p, uint32_t v) {
    for (int i = 0; i < 4; i++) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}

/** @brief The same as put32(), with 64 bits. */
static void put64(uint8_t *p, uint64_t v) {
    put32(p, (uint32_t)v);
    put32(p + 4, (uint32_t)(v >> 32));
}

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "pack OUTPUT FOLDER NAME...\n");
        return 1;
    }
    uint32_t many = (uint32_t)(argc - 3);
    size_t n = PACK_HEAD_SIZE + (size_t)many * PACK_ENTRY_SIZE;
    uint8_t *all = calloc(1, n);
    for (uint32_t i = 0; all && i < many; i++) {
        const char *name = argv[3 + i];
        char path[2048];
        snprintf(path, sizeof path, "%s/%s", argv[2], name);
        FILE *f = fopen(path, "rb");
        long size = -1;
        if (f && !fseek(f, 0, SEEK_END)) {
            size = ftell(f);
            rewind(f);
        }
        uint8_t *more = size < 0 ? NULL : realloc(all, n + (size_t)size + 1);
        if (!more || fread(more + n, 1, (size_t)size, f) != (size_t)size) {
            fprintf(stderr, "pack: %s cannot be read\n", path);
            return 1;
        }
        fclose(f);
        all = more;
        uint8_t *e = all + PACK_HEAD_SIZE + (size_t)i * PACK_ENTRY_SIZE;
        uint64_t id = pack_name(name);
        for (uint32_t j = 0; j < i; j++) {
            if (pack_get64(all + PACK_HEAD_SIZE + (size_t)j * PACK_ENTRY_SIZE) == id) {
                fprintf(stderr, "pack: %s is twice\n", name);
                return 1;
            }
        }
        put64(e, id);
        put32(e + 8, (uint32_t)n);
        put32(e + 12, (uint32_t)size);
        pack_mix(id, all + n, (size_t)size);
        n += (size_t)size;
    }
    if (!all) {
        return 1;
    }
    memcpy(all, PACK_MAGIC, 8);
    put32(all + 16, many);
    put64(all + 8, pack_mark(all + 16, n - 16));
    FILE *f = fopen(argv[1], "wb");
    bool ok = f && fwrite(all, 1, n, f) == n;
    ok = f && !fclose(f) && ok;
    free(all);
    return ok ? 0 : 1;
}
