/**
 * @file check.h
 * @brief What every test needs.
 */
#pragma once
#include <stdbool.h>
#include <stdio.h>

static int bad; ///< how many checks have failed

/**
 * @brief Notes whether something is as it should be.
 * @param ok whether it is
 * @param what what was being tested
 */
static inline void check(bool ok, const char *what) {
    bad += !ok;
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
}
