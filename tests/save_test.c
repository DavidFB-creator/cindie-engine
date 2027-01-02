/**
 * @file save_test.c
 * @brief Tests of the saved games: that what is read is what was written, and what happens when the file is not whole.
 */
#include "base/save.h"
#include "base/settings.h"
#include "check.h"
#include <string.h>

/** The folder of the files of this test. */
#define FOLDER "save_test_files"

static int coins; ///< what a game could keep
static float place[2]; ///< the same
static bool doors[5]; ///< the same
static char name[24]; ///< the same
static int bag[4]; ///< the same

static const SaveField KEPT[] = {SAVE_WHOLE("coins", &coins, 0, 999), SAVE_NUMBERS("place", place, -1000, 1000),
    SAVE_FLAGS("doors", doors), SAVE_TEXT("name", name), SAVE_WHOLES("bag", bag, 0, 9)}; ///< all of it

/** @brief Puts something in all of it. */
static void fill(int with) {
    coins = with;
    place[0] = (float)with + .125f;
    place[1] = -1.f / 3;
    for (int i = 0; i < 5; i++) {
        doors[i] = (with >> i) & 1;
    }
    SDL_snprintf(name, sizeof name, "Zoë \\ \n%d", with);
    for (int i = 0; i < 4; i++) {
        bag[i] = (with + i) % 10;
    }
}

/** @brief Is all of it as fill() left it? */
static bool is(int with) {
    char text[24];
    SDL_snprintf(text, sizeof text, "Zoë \\ \n%d", with);
    bool ok = coins == with && place[0] == (float)with + .125f && place[1] == -1.f / 3 && !strcmp(name, text);
    for (int i = 0; i < 5; i++) {
        ok = ok && doors[i] == (((with >> i) & 1) != 0) && (i > 3 || bag[i] == (with + i) % 10);
    }
    return ok;
}

/** @brief Saves with that. */
static bool put(int slot, int with) {
    fill(with);
    return save_write(slot, "Cave 3 \xC2\xB7 24", KEPT, SDL_arraysize(KEPT));
}

/** @brief Reads, starting from something else. */
static bool get(int slot) {
    fill(1);
    return save_read(slot, KEPT, SDL_arraysize(KEPT));
}

/** @brief What works as it should: the same in a test and with files. */
static void test_good(const char *where) {
    printf("     %s\n", where);
    check(!save_info(3).here && !save_info(3).broken && !get(3) && is(1), "where there is nothing, nothing changes");
    SDL_Time now = SDL_SECONDS_TO_NS(SAVE_TEST_DAY);
    if (!game_testing) {
        SDL_GetCurrentTime(&now);
    }
    check(put(3, 213) && get(3) && is(213), "what is read is what was written, with all its letters and decimals");
    SaveInfo info = save_info(3);
    check(info.here && !strcmp(info.says, "Cave 3 \xC2\xB7 24") &&
              SDL_abs((int)((info.when - now) / SDL_NS_PER_SECOND)) < 3,
        "and it is known which one it is, and of when: in a test, always the same day");
    check(put(4, 77) && get(3) && is(213) && get(4) && is(77), "each one has its place");
    check(save_erase(3) && !save_info(3).here && !get(3) && get(4), "one goes, and not the others");
    check(!put(-1, 5) && !put(SAVE_SLOTS, 5) && !get(SAVE_SLOTS) && !save_erase(-1),
        "a place that does not exist is not one");
    save_erase(4);
}

/** @brief What has been broken. */
static void test_broken(void) {
    put(2, 10);
    put(2, 20);
    char *whole = player_file_read("save2.txt");
    size_t size = strlen(whole);
    int wrong = 0;
    for (size_t cut = 0; cut < size; cut += 3) { // as if the power had gone off at each moment
        char *part = SDL_strdup(whole);
        part[cut] = 0;
        player_file_write("save2.txt", part);
        SDL_free(part);
        wrong += !get(2) || !is(10);
    }
    check(!wrong, "if it is cut anywhere, the one before is read");
    for (size_t at = 0; at < size; at += 3) {
        char *other = SDL_strdup(whole);
        other[at] ^= 1;
        player_file_write("save2.txt", other);
        SDL_free(other);
        wrong += !get(2) || !(is(10) || is(20));
    }
    check(!wrong, "and if a single letter has changed");
    player_file_write("save2.txt", "rubbish");
    put(2, 30);
    player_file_write("save2.txt", "rubbish");
    check(get(2) && is(10), "a broken one never takes the place of its copy");
    player_file_write("save2.old.txt", "");
    check(!get(2) && is(1) && save_info(2).broken && !save_info(2).here,
        "without any of the two, it is said, and nothing changes");
    check(put(2, 40) && get(2) && is(40), "and it can be saved again there");
    SDL_CreateDirectory(FOLDER "/save2.txt.tmp"); // now it cannot be written, as with a full disk
    SDL_CreateDirectory(FOLDER "/save2.txt.tmp/full");
    check(!put(2, 50) && get(2) && is(40),
        "if it cannot be written it is said, and the one that there was is still there");
    SDL_RemovePath(FOLDER "/save2.txt.tmp/full");
    SDL_RemovePath(FOLDER "/save2.txt.tmp");
    check(put(2, 60) && get(2) && is(60), "and when it can be again, it is");
    SDL_free(whole);
    save_erase(2);
}

/** @brief Each step of saving fails, one after the other: what there was is never lost. */
static void test_fails(void) {
    static const char *const STEPS[] = {"", "with the disk full", "if it does not get to the disk",
        "if it cannot be closed", "if somebody has it open", "if there can be no copy"};
    for (PlayerFileStep step = PLAYER_FILE_WRITE; step <= PLAYER_FILE_ROTATE; step++) {
        put(5, 100);
        put(5, 200);
        player_file_breaks = step;
        bool said = !put(5, 300);
        player_file_breaks = PLAYER_FILE_FINE;
        char what[120], *tmp = player_file_read("save5.txt.tmp"), *copy = player_file_read("save5.old.txt"),
                        *main_one = player_file_read("save5.txt");
        SDL_snprintf(what, sizeof what, "%s, it is said, and the last good one is still there", STEPS[step]);
        check(said && !tmp && (copy || main_one) && get(5) && is(200), what);
        SDL_free(tmp);
        SDL_free(copy);
        SDL_free(main_one);
        check(put(5, 400) && get(5) && is(400), "and then it can be saved again");
        save_erase(5);
    }
    settings.music_volume = 3;
    settings_save();
    for (PlayerFileStep step = PLAYER_FILE_WRITE; step <= PLAYER_FILE_REPLACE; step++) {
        player_file_breaks = step;
        settings.music_volume = 9;
        settings_save();
        player_file_breaks = PLAYER_FILE_FINE;
        settings_load(FOLDER "/");
        check(settings.music_volume == 3, "the options of before are also still there");
    }
    player_file_erase("settings.txt");
}

/** @brief If a game cannot be taken away whole, an older one does not come back. */
static void test_erase(void) {
    put(7, 100);
    player_file_erase("save7.old.txt");
    SDL_CreateDirectory(FOLDER "/save7.old.txt");
    player_file_write("save7.old.txt/held", ""); // a folder with something inside cannot be taken away
    check(!save_erase(7) && get(7) && is(100),
        "if its copy cannot be taken away, it is said, and the game is still the last one");
    player_file_erase("save7.old.txt/held");
    check(save_erase(7) && !save_info(7).here, "and then it can");
}

/** @brief A folder is asked if it can be written in, and it stays as it was. */
static void test_folder(void) {
    int before = 0, after = 0;
    player_file_write("can_write.tmp", "mine");
    SDL_free(SDL_GlobDirectory(FOLDER, NULL, 0, &before));
    bool can = player_folder_writes(FOLDER "/"), cannot = player_folder_writes(FOLDER "/not/there/");
    SDL_free(SDL_GlobDirectory(FOLDER, NULL, 0, &after));
    char *mine = player_file_read("can_write.tmp");
    check(can && !cannot && before == after && mine && !strcmp(mine, "mine"),
        "asking a folder if it can be written in changes nothing of what is there");
    SDL_free(mine);
    player_file_erase("can_write.tmp");
}

/** @brief Texts that do not fit are cut between two letters, and not in the middle of one. */
static void test_letters(void) {
    static const char *const LETTERS[] = {"\xC3\xA9", "\xE6\x97\xA5", "\xF0\x9F\x90\xA6"}; // of 2, 3 and 4 bytes
    int wrong = 0;
    for (int l = 0; l < 3; l++) {
        for (int room = 70; room < SAVE_SAYS + 2; room++) { // from where it fits to where it does not
            char says[120], *at = says;
            SDL_memset(says, 'a', (size_t)room);
            SDL_strlcpy(at + room, LETTERS[l], sizeof says - (size_t)room);
            save_write(6, says, KEPT, 1);
            SaveInfo info = save_info(6);
            size_t whole = strlen(says), fits = whole < SAVE_SAYS ? whole : (size_t)SDL_min(room, SAVE_SAYS - 1);
            wrong += strlen(info.says) != fits || strncmp(info.says, says, fits) != 0;
        }
        static char longer[40], shorter[10];
        static const SaveField LONGER[] = {SAVE_TEXT("nick", longer)}, SHORTER[] = {SAVE_TEXT("nick", shorter)};
        for (int room = 4; room < 12; room++) { // another version of the game gives it less room
            SDL_memset(longer, 0, sizeof longer);
            SDL_memset(longer, '\\', (size_t)room); // each one is two in the file
            SDL_strlcat(longer, LETTERS[l], sizeof longer);
            save_write(6, "", LONGER, 1);
            save_read(6, SHORTER, 1);
            size_t whole = strlen(longer), fits = whole < sizeof shorter ? whole : (size_t)SDL_min(room, 9);
            wrong += strlen(shorter) != fits || strncmp(shorter, longer, fits) != 0;
        }
    }
    check(!wrong, "no letter is cut in two, of any size, in what it says nor in a text with less room");
    save_erase(6);
}

/** @brief A file of another version, or that somebody has written by hand. */
static void test_believed(void) {
    static int more = 5;
    static const SaveField LATER[] = {
        SAVE_WHOLE("coins", &coins, 0, 99), SAVE_WHOLE("more", &more, 0, 9), SAVE_WHOLES("bag", bag, 0, 3)};
    put(1, 215);
    fill(1);
    check(save_read(1, LATER, 3) && coins == 99 && more == 5 && bag[0] == 3 && place[0] == 1.125f,
        "what is new stays as it was, and nothing goes out of its limits");
    static float odd = 0;
    static const SaveField NUMBER[] = {SAVE_NUMBER("odd", &odd, -5, 5)};
    odd = SDL_sqrtf(-1);
    save_write(1, "", NUMBER, 1);
    odd = 2;
    check(save_read(1, NUMBER, 1) && odd == 2, "and what is not a number is not believed");
    static float some[4] = {1, 0, 3, 4};
    static const SaveField FOUR[] = {SAVE_NUMBERS("some", some, -9, 9)};
    some[1] = odd - odd + SDL_sqrtf(-1);
    save_write(1, "", FOUR, 1);
    some[0] = some[1] = some[2] = some[3] = 7;
    check(save_read(1, FOUR, 1) && some[0] == 1 && some[1] == 7 && some[2] == 3 && some[3] == 4,
        "nor does it take away the ones that come after it");
    save_erase(1);
}

/** @brief All the tests of the saved games. */
int main(int argc, char **argv) {
    (void)argc, (void)argv;
    game_testing = true;
    test_good("in a test, without files");
    test_letters();
    SDL_CreateDirectory(FOLDER);
    settings_load(FOLDER "/");
    game_testing = false;
    test_good("with files");
    test_broken();
    test_believed();
    test_fails();
    test_folder();
    test_erase();
    test_letters();
    check(SDL_RemovePath(FOLDER), "and nothing is left behind");
    return bad != 0;
}
