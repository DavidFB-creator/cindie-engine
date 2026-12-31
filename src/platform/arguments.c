/**
 * @file arguments.c
 * @brief What the program is opened with, in UTF-8.
 */
#include "platform/arguments.h"
#ifdef _WIN32
#include <SDL3/SDL.h>
#include <windows.h>

#include <shellapi.h>

/** @brief They are asked for again, this time with all their letters. */
char **arguments_utf8(int *count, char **given) {
    int n = 0;
    wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &n);
    char **words = wide ? SDL_calloc((size_t)n + 1, sizeof *words) : NULL;
    for (int i = 0; words && i < n; i++) {
        words[i] = SDL_iconv_wchar_utf8(wide[i]);
        if (!words[i]) {
            words = NULL; // hardly any memory is left: those of main() are better than none
        }
    }
    LocalFree(wide);
    if (!words) {
        return given;
    }
    *count = n;
    return words;
}
#else
/** @brief Here they are already good. */
char **arguments_utf8(int *count, char **given) {
    (void)count;
    return given;
}
#endif
