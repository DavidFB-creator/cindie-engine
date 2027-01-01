/**
 * @file system_fonts.c
 * @brief The typefaces of the computer of whoever plays.
 */
#include "platform/system_fonts.h"
#include <SDL3/SDL.h>
#include <string.h>

/** @brief A typeface that is good to have, in one of the systems. */
typedef struct {
    const char *file; ///< how its file starts, without its folder
    const char *language; ///< it goes first in this one; NULL if it is the same in all of them
} Known;

/** From the first that has to be tried: those of the alphabets of Europe, and then the others, from small to big. */
static const Known KNOWN[] = {{"segoeui.ttf", NULL}, {"NotoSans-Regular.", NULL}, {"DejaVuSans.ttf", NULL},
    {"LiberationSans-Regular.", NULL}, {"arial.ttf", NULL}, {"Nirmala", "hi"}, {"LeelawUI.ttf", "th"},
    {"NotoSansArabic-Regular.", "ar"}, {"NotoNaskhArabic-Regular.", "ar"}, {"GeezaPro.ttc", "ar"},
    {"SFArabic.ttf", "ar"}, {"NotoSansHebrew-Regular.", "he"}, {"ArialHB.ttc", "he"}, {"SFHebrew.ttf", "he"},
    {"NotoSansDevanagari-Regular.", "hi"}, {"NotoSansDevanagari-VF.", "hi"}, {"Lohit-Devanagari.", "hi"},
    {"Kohinoor.ttc", "hi"}, {"KohinoorDevanagari.ttc", "hi"}, {"NotoSansThai-Regular.", "th"}, {"Thonburi.ttc", "th"},
    {"YuGothM.ttc", "ja"}, {"meiryo.ttc", "ja"}, {"msgothic.ttc", "ja"}, {"malgun.ttf", "ko"}, {"msyh.ttc", "zh"},
    {"msjh.ttc", "zh-TW"}, {"simsun.ttc", "zh"}, {"NotoSansCJKjp-Regular.", "ja"}, {"NotoSansCJKkr-Regular.", "ko"},
    {"NotoSansCJKsc-Regular.", "zh"}, {"NotoSansCJKtc-Regular.", "zh-TW"}, {"NotoSansCJK-Regular.ttc", NULL},
    {"NotoSansJP", "ja"}, {"NotoSansKR", "ko"}, {"NotoSansSC", "zh"}, {"SourceHanSans", NULL}, {"wqy-microhei", "zh"},
    {"DroidSansFallback", NULL}, {"unifont", NULL}, {"Roboto-Regular.ttf", NULL}, {"Arial Unicode.ttf", NULL},
    {"AppleSDGothicNeo.ttc", "ko"}, {"PingFang.ttc", "zh"}};

/** The most files that are looked at in a folder: more than that is not a folder of typefaces. */
#define MOST_FILES 20000

/** @brief The name of a file, without its folder. */
static const char *name_of(const char *path) {
    const char *name = path;
    for (const char *c = path; *c; c++) {
        name = *c == '/' || *c == '\\' ? c + 1 : name;
    }
    return name;
}

/** @brief Adds to a list those of a folder that are the one that is looked for. Their names are kept in one go, after the list. */
static void look_in(
    const char *folder, char **files, int file_count, const Known *known, char **out, int *count, int most) {
    for (int i = 0; i < SDL_min(file_count, MOST_FILES) && *count < most; i++) {
        if (!SDL_strncasecmp(name_of(files[i]), known->file, strlen(known->file)) &&
            SDL_asprintf(&out[*count], "%s/%s", folder, files[i]) > 0) {
            ++*count;
            return; // one of each is enough
        }
    }
}

/** @brief The folders where they are. */
static void folders_of(char out[4][512]) {
    SDL_memset(out, 0, 4 * sizeof out[0]);
#ifdef SDL_PLATFORM_WINDOWS
    const char *windows = SDL_getenv("SystemRoot");
    SDL_snprintf(out[0], sizeof out[0], "%s/Fonts", windows ? windows : "C:/Windows");
#elif defined SDL_PLATFORM_ANDROID
    SDL_strlcpy(out[0], "/system/fonts", sizeof out[0]);
#elif defined SDL_PLATFORM_APPLE
    SDL_strlcpy(out[0], "/System/Library/Fonts", sizeof out[0]);
    SDL_strlcpy(out[1], "/Library/Fonts", sizeof out[1]);
#else
    const char *home = SDL_getenv("HOME");
    SDL_strlcpy(out[0], "/usr/share/fonts", sizeof out[0]);
    SDL_strlcpy(out[1], "/usr/local/share/fonts", sizeof out[1]);
    SDL_snprintf(out[2], sizeof out[2], "%s/.local/share/fonts", home ? home : "");
    SDL_snprintf(out[3], sizeof out[3], "%s/.fonts", home ? home : "");
#endif
}

/** @brief Finds them. */
char **system_fonts(const char *language, int *count) {
    enum { MOST = 2 * SDL_arraysize(KNOWN) };

    char *found[MOST], folders[4][512];
    int n = 0;
    folders_of(folders);
    char **files[4];
    int file_counts[4] = {0};
    for (int f = 0; f < 4; f++) {
        files[f] = folders[f][0] ? SDL_GlobDirectory(folders[f], NULL, 0, &file_counts[f]) : NULL;
    }
    for (int turn = 0; turn < 3; turn++) { // those of all, those of its language, and those of the others
        for (size_t i = 0; i < SDL_arraysize(KNOWN); i++) {
            const char *of = KNOWN[i].language;
            int when = !of ? 0 : language && !strcmp(of, language) ? 1 : 2;
            for (int f = 0; f < 4 && when == turn; f++) {
                look_in(folders[f], files[f], files[f] ? file_counts[f] : 0, &KNOWN[i], found, &n, MOST);
            }
        }
    }
    size_t size = (size_t)(n + 1) * sizeof(char *);
    for (int i = 0; i < n; i++) {
        size += strlen(found[i]) + 1;
    }
    char **out = n ? SDL_malloc(size) : NULL;
    char *text = out ? (char *)(out + n + 1) : NULL;
    for (int i = 0; i < n; i++) {
        if (out) {
            size_t one = strlen(found[i]) + 1;
            out[i] = memcpy(text, found[i], one);
            text += one;
        }
        SDL_free(found[i]);
    }
    for (int f = 0; f < 4; f++) {
        SDL_free(files[f]);
    }
    *count = out ? n : 0;
    return out;
}
