/**
 * @file single_copy.c
 * @brief Only one copy of the game at a time: two of them would write the same files.
 */
#include "platform/single_copy.h"
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/file.h>
#include <unistd.h>
#endif

/** @brief A number for a folder, so that it fits in a name. */
static unsigned folder_number(const char *base) {
    unsigned number = 2166136261u;
    for (const char *letter = base; *letter; letter++) {
        number = (number ^ (unsigned char)*letter) * 16777619u;
    }
    return number;
}

#ifdef _WIN32
/** @brief The other copy comes to the front. */
static void show_other(const char *title) {
    wchar_t wide[256];
    MultiByteToWideChar(CP_UTF8, 0, title, -1, wide, 256);
    wide[255] = 0; // if it is longer, it is not found
    HWND other = FindWindowW(L"SDL_app", wide);
    if (!other) {
        return;
    }
    if (IsIconic(other)) { // only then: if it fills the screen, it stays like that
        ShowWindow(other, SW_RESTORE);
    }
    SetForegroundWindow(other);
}
#endif

/** @brief Is this the only copy of the game that is open? */
bool is_only_copy(const char *base, const char *id, const char *title) {
#ifdef _WIN32
    char name[200];
    snprintf(name, sizeof name, "%s-%08x", id, folder_number(base));
    CreateMutexA(NULL, FALSE, name); // it goes away with the program
    if (GetLastError() != ERROR_ALREADY_EXISTS) {
        return true;
    }
    show_other(title);
    return false;
#else
    (void)title;
    const char *folder = getenv("XDG_RUNTIME_DIR"); // of this person only, and emptied when they log out
    char path[1200];
    if (folder && *folder) {
        snprintf(path, sizeof path, "%s/%s-%08x.lock", folder, id, folder_number(base));
    } else {
        snprintf(path, sizeof path, "/tmp/%s-%08x-%u.lock", id, folder_number(base), (unsigned)getuid());
    }
    int file = open(path, O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
    // it is never closed: the system lets go of it when the program ends, however it ends
    return file < 0 || !flock(file, LOCK_EX | LOCK_NB) || errno != EWOULDBLOCK;
#endif
}
