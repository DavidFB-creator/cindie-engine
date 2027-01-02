/**
 * @file sound_test.c
 * @brief Tests of what is heard, without playing it: scores that repeat, pauses, recordings with one side, and instruments with
 * nonsense in their files. The files are written in a folder that is read as assets.
 */
#include "audio/audio.h"
#include "check.h"
#include "platform/asset.h"
#include <SDL3/SDL.h>
#include <string.h>

/** The folder of the files of this test. */
#define FOLDER "sound_test_files"
/** Moments a second. */
#define RATE 48000

/** @brief The loudest of each side. */
typedef struct {
    float left; ///< from 0
    float right; ///< the same
    bool good; ///< all of them are numbers
} Heard;

/** @brief Writes a file. */
static void put(const char *name, const void *data, size_t size) {
    char path[200];
    SDL_snprintf(path, sizeof path, FOLDER "/%s", name);
    SDL_SaveFile(path, data, size);
}

/** @brief Writes the recording of the instrument, which is a second of the same note if it says how many moments it has in each one. */
static void put_tone(Uint32 rate) {
    static struct {
        char riff[4];
        Uint32 rest;
        char wave[8];
        Uint32 sixteen;
        Uint16 kind, sides;
        Uint32 rate, bytes;
        Uint16 block, bits;
        char data[4];
        Uint32 size;
        Sint16 of[RATE];
    } wav = {{'R', 'I', 'F', 'F'}, 36 + 2 * RATE, {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '}, 16, 1, 1, RATE, 2 * RATE, 2,
        16, {'d', 'a', 't', 'a'}, 2 * RATE, {0}};

    wav.rate = rate;
    for (int i = 0; i < RATE; i++) {
        wav.of[i] = (Sint16)(12000 * SDL_sinf(6.2831853f * 261.6f * (float)i / RATE));
    }
    put("instruments/tone.wav", &wav, sizeof wav);
    put("sfx/tone.wav", &wav, sizeof wav);
}

/** @brief Listens for a while. */
static Heard listen(float seconds) {
    static float out[1024];
    Heard h = {0, 0, true};
    for (int i = 0; i < (int)(seconds * RATE / 512); i++) {
        audio_render(out, 512);
        for (int k = 0; k < 1024; k++) {
            float loud = SDL_fabsf(out[k]);
            h.good = h.good && loud < 100; // what is not a number is not less than anything
            *(k % 2 ? &h.right : &h.left) = SDL_max(k % 2 ? h.right : h.left, loud);
        }
    }
    return h;
}

static const InstrumentFile INSTRUMENTS[] = {{"i", 0}}; ///< the only one

/** @brief A score with a note at its beginning, and another one two beats later, in turns of two seconds. */
static void test_score(void) {
    static const Uint8 SCORE[] = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96, 'M', 'T', 'r', 'k', 0, 0, 0, 22, 0,
        0x90, 60, 100, 48, 0x80, 60, 0, 0x81, 0x10, 0x90, 72, 100, 48, 0x80, 72, 0, 0x81, 0x10, 0xFF, 0x2F, 0};
    static const char SFZ[] = "<region> sample=tone.wav pitch_keycenter=60 ampeg_release=0.05";
    static const SongFile SONGS[] = {{"s", .score = true}};
    static const AudioSetup SETUP = {
        .songs = SONGS, .song_count = 1, .instruments = INSTRUMENTS, .instrument_count = 1};
    put("music/s.mid", SCORE, sizeof SCORE);
    put("instruments/i.sfz", SFZ, sizeof SFZ - 1);
    audio_init(&SETUP, false);
    audio_volume(1, 1);
    music_hall(0);
    music_play(0);
    bool first = true, second = true;
    for (int turn = 0; turn < 4; turn++) {
        first = first && listen(.5f).left > .05f;
        listen(.5f);
        second = second && listen(.5f).left > .05f;
        listen(.5f);
    }
    check(second && first, "each time that a score repeats, all its notes are heard, also the first one");
    audio_quit();
}

/** @brief A long note, with a pause in the middle. */
static void test_pause(void) {
    static const Uint8 SCORE[] = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96, 'M', 'T', 'r', 'k', 0, 0, 0, 14, 0,
        0x90, 60, 100, 0x81, 0x40, 0x80, 60, 0, 0x81, 0x40, 0xFF, 0x2F, 0};
    static const SongFile SONGS[] = {{"s", .score = true}};
    static const AudioSetup SETUP = {
        .songs = SONGS, .song_count = 1, .instruments = INSTRUMENTS, .instrument_count = 1};
    put("music/s.mid", SCORE, sizeof SCORE);
    audio_init(&SETUP, false);
    audio_volume(1, 1);
    music_hall(0);
    music_play(0);
    listen(.1f);
    music_pause(true);
    listen(.5f);
    float paused = listen(3).left;
    music_pause(false);
    check(paused < .001f && listen(.3f).left > .05f,
        "a note that is held goes on after a pause, and is silent during it");
    audio_quit();
}

/** @brief A recording with only one side. */
static void test_one_side(void) {
    static const SongFile SONGS[] = {{"mono"}};
    static const AudioSetup SETUP = {.songs = SONGS, .song_count = 1};
    size_t size = 0;
    void *file = SDL_LoadFile("mono.ogg", &size);
    put("music/mono.ogg", file, size);
    SDL_free(file);
    audio_init(&SETUP, false);
    audio_volume(1, 1);
    music_play(0);
    Heard h = listen(1);
    check(h.left > .02f && SDL_fabsf(h.left - h.right) < .001f, "a recording with one side is heard on both");
    audio_quit();
}

/** @brief A note with an instrument, and then a good one: whatever the file says, nothing breaks for ever. */
static void test_nonsense(void) {
    static const struct {
        const char *sfz;
        int note;
        const char *name;
    } FILES[] = {{"<region> sample=tone.wav pitch_keycenter=48 loop_start=1000 loop_end=1040", 120,
                     "a loop shorter than a step"},
        {"<region> sample=tone.wav pitch_keycenter=48 loop_start=1000 loop_end=1001", 120, "a loop of nothing"},
        {"<region> sample=tone.wav pitch_keycenter=-400 loop_start=1 loop_end=40000", 60,
            "a note that is far too high"},
        {"<region> sample=tone.wav tune=400000000 loop_start=1 loop_end=40000", 60, "one that is out of tune for ever"},
        {"<region> sample=tone.wav pan=nan pitch_keycenter=60", 60, "a side that is not a number"},
        {"<region> sample=tone.wav ampeg_sustain=1e38 ampeg_attack=inf ampeg_decay=-7", 60, "one that is too loud"},
        {"<region> sample=tone.wav volume=1e30 pitch_keycenter=nan", 60, "and one with everything wrong"}};

    static const AudioSetup SETUP = {.instruments = INSTRUMENTS, .instrument_count = 1};
    for (size_t i = 0; i < SDL_arraysize(FILES); i++) {
        put("instruments/i.sfz", FILES[i].sfz, strlen(FILES[i].sfz));
        audio_init(&SETUP, false);
        audio_volume(1, 1);
        note_play(0, FILES[i].note, 1, .5f);
        check(listen(3).good, FILES[i].name);
        audio_quit();
    }
}

static const SoundFile SOUNDS[] = {{"tone"}}; ///< the only effect

/** @brief Where each thing is heard from. */
static void test_places(void) {
    static const AudioSetup SETUP = {.sounds = SOUNDS, .sound_count = 1};
    audio_init(&SETUP, false);
    audio_volume(1, 1);
    sound_ears(0, 0, 1000);
    sound_play(0, .5f, 1);
    Heard usual = listen(1.1f);
    sound_play_at(0, 0, 0, .5f, 1);
    Heard here = listen(1.1f);
    check(SDL_fabsf(usual.left - here.left) < .01f && SDL_fabsf(here.left - here.right) < .01f,
        "what is right there is heard as always");
    sound_play_at(0, -400, 0, .5f, 1);
    Heard left = listen(1.1f);
    sound_play_at(0, 400, 0, .5f, 1);
    Heard right = listen(1.1f);
    check(left.left > 2 * left.right && right.right > 2 * right.left && left.right > .005f,
        "each thing is heard on its side, but not only there");
    sound_play_at(0, 0, 700, .5f, 1);
    Heard far = listen(1.1f);
    sound_play_at(0, 0, 1200, .5f, 1);
    check(far.left < here.left * .4f && far.left > .01f && listen(1.1f).left == 0,
        "less the farther it is, until nothing");
    sound_play_at(0, -400, 0, .5f, 1);
    listen(.2f);
    sound_ears(-800, 0, 1000); // now it is on the other side
    listen(.1f);
    Heard moved = listen(.3f);
    check(moved.right > 2 * moved.left, "if the ears move, it changes its side");
    listen(1);
    audio_mono(true);
    sound_play_at(0, -1100, 0, .5f, 1);
    Heard one = listen(1.1f);
    audio_mono(false);
    check(one.left == one.right && one.left > .05f, "whoever hears with only one ear misses nothing");
    audio_quit();
}

/** @brief A sound that lasts. */
static void test_stay(void) {
    static const AudioSetup SETUP = {.sounds = SOUNDS, .sound_count = 1};
    static float out[2 * 512];
    audio_init(&SETUP, false);
    audio_volume(1, 1);
    sound_ears(0, 0, 1000);
    float before = 0, jump = 0, least = 1;
    for (int i = 0; i < 6 * RATE / 512; i++) { // it is a second long, and it is asked for during six
        sound_stay(0, 7, 0, 0, .5f, 1);
        audio_render(out, 512);
        float loudest = 0;
        for (int k = 0; k < 512; k++) {
            jump = SDL_max(jump, SDL_fabsf(out[2 * k] - before));
            loudest = SDL_max(loudest, SDL_fabsf(out[2 * k]));
            before = out[2 * k];
        }
        least = i > 20 ? SDL_min(least, loudest) : least;
    }
    check(least > .05f, "a sound that lasts goes on longer than its recording");
    check(jump < .02f, "and where it starts again there is no click");
    Heard gone = listen(.5f);
    check(gone.left > .05f && listen(.5f).left == 0, "when it is not asked for, it fades and ends");
    audio_quit();
}

/** @brief Everything that the game changes while another thread is mixing, which is how it is really played. With -fsanitize=thread, it says who races. */
static void test_device(void) {
    static const AudioSetup SETUP = {.sounds = SOUNDS, .sound_count = 1};
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy"); // one that nobody hears, and that every computer has
    audio_init(&SETUP, true);
    Uint64 end = SDL_GetTicks() + 300;
    int turns = 0;
    for (; SDL_GetTicks() < end; turns++) {
        float much = (float)(turns % 11) / 10;
        audio_volume(much, 1 - much);
        audio_mono(turns % 2);
        music_hall(much);
        music_lower(turns % 3 == 0);
        sound_ears(much * 100, 0, 500);
        sound_level(.5f + much / 2);
        sound_play_at(0, 50, 50, much, 1 + much);
        sound_stay(0, turns % 4, 10, 10, much, 1);
        music_speed(.5f + much);
        music_part(turns % 4, much);
        SDL_Delay(1);
    }
    audio_quit();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    SDL_ResetHint(SDL_HINT_AUDIO_DRIVER);
    check(turns > 20, "all of it can be changed while it is being heard");
}

/** @brief Numbers that are not one: who asks for them is not heard, but all the others are. */
static void test_not_numbers(void) {
    static const AudioSetup SETUP = {
        .sounds = SOUNDS, .sound_count = 1, .instruments = INSTRUMENTS, .instrument_count = 1};
    static const char SFZ[] = "<region> sample=tone.wav pitch_keycenter=60 ampeg_release=0.05";
    const float no = SDL_sqrtf(-1);
    put("instruments/i.sfz", SFZ, strlen(SFZ));
    for (int i = 0; i < 9; i++) {
        audio_init(&SETUP, false);
        audio_volume(1, 1);
        switch (i) {
            case 0:
                note_play(0, 60, no, .1f);
                break;
            case 1:
                note_play(0, 60, 1, no);
                break;
            case 2:
                sound_stay(0, 1, no, 0, 1, 1);
                break;
            case 3:
                sound_play(0, 1, no);
                break;
            case 4:
                music_hall(no);
                break;
            case 5:
                music_speed(no);
                break;
            case 6:
                audio_volume(no, no);
                break;
            case 7:
                sound_ears(no, 0, 1);
                break;
            default:
                music_part(0, no);
                break;
        }
        bool good = listen(.5f).good;
        note_play(0, 60, 1, .2f);
        Heard note = listen(.3f);
        listen(1);
        sound_play(0, 1, 1);
        Heard effect = listen(.3f);
        audio_quit();
        audio_init(&SETUP, false);
        audio_volume(1, 1);
        note_play(0, 60, 1, .2f);
        Heard later = listen(.3f);
        audio_quit();
        check(good && note.good && note.left > .01f && effect.good && effect.left > .01f && later.good &&
                  later.left > .01f,
            "after something that is not a number, all is heard as always");
    }
}

/** @brief Notes that have to end, and drums that do not have to be cut. */
static void test_ends(void) {
    static const char *const ONCE[] = {
        "<region> sample=tone.wav pitch_keycenter=60 loop_start=0 loop_end=40000 loop_mode=one_shot",
        "<region> sample=tone.wav pitch_keycenter=60 loop_mode=one_shot loop_start=0 loop_end=40000",
        "<region> sample=tone.wav pitch_keycenter=60 loop_mode=no_loop loop_start=0 loop_end=40000",
        "<group> loop_mode=one_shot <region> sample=tone.wav pitch_keycenter=60 loop_start=0 loop_end=40000",
        "<region> sample=tone.wav pitch_keycenter=60 loop_start=0 loop_end=40000 ampeg_release=0.05"};
    static const AudioSetup SETUP = {.instruments = INSTRUMENTS, .instrument_count = 1};
    for (int i = 0; i < 5; i++) {
        put("instruments/i.sfz", ONCE[i], strlen(ONCE[i]));
        audio_init(&SETUP, false);
        audio_volume(1, 1);
        music_hall(0);
        note_play(0, 60, 1, i == 2 ? 5 : i == 4 ? -.01f : .1f);
        bool heard = listen(.4f).left > .01f;
        listen(2);
        check((heard || i == 4) && listen(.5f).left < .001f,
            i == 4 ? "a note that lasts less than nothing ends"
                   : "a recording that is heard once ends, wherever that is said");
        audio_quit();
    }
    // a drum at the end of a score of two beats: it goes on ringing when the score begins again
    static const Uint8 DRUM[] = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96, 'M', 'T', 'r', 'k', 0, 0, 0, 13,
        0x81, 0x20, 0x99, 40, 100, 12, 0x89, 40, 0, 4, 0xFF, 0x2F, 0};
    static const InstrumentFile DRUMMER[] = {{"i", DRUMS}};
    static const SongFile SCORE[] = {{"s", .score = true}};
    static const AudioSetup BAND = {.songs = SCORE, .song_count = 1, .instruments = DRUMMER, .instrument_count = 1};
    static const char SFZ[] = "<region> sample=tone.wav pitch_keycenter=40 loop_mode=one_shot";
    put("instruments/i.sfz", SFZ, strlen(SFZ));
    put("music/s.mid", DRUM, sizeof DRUM);
    audio_init(&BAND, false);
    audio_volume(1, 1);
    music_hall(0);
    music_play(0);
    bool turned = false, rings = true;
    double before = 0;
    for (int i = 0; i < 300 && !turned; i++) {
        listen(.0108f);
        turned = music_beat() < before;
        before = music_beat();
    }
    for (int i = 0; i < 20; i++) { // a fifth of a second after it begins again
        rings = rings && listen(.0108f).left > .005f;
    }
    check(turned && rings, "a drum rings to its end, though the score begins again");
    audio_quit();
}

/** @brief A small file that says that it lasts half a day. */
static void test_slow_file(void) {
    static const AudioSetup SETUP = {
        .sounds = SOUNDS, .sound_count = 1, .instruments = INSTRUMENTS, .instrument_count = 1};
    put_tone(1);
    Uint64 from = SDL_GetTicks();
    audio_init(&SETUP, false);
    audio_volume(1, 1);
    sound_play(0, 1, 1);
    note_play(0, 60, 1, .2f);
    Heard h = listen(.3f);
    check(h.good && h.left == 0 && SDL_GetTicks() - from < 1000,
        "a recording with one moment a second is not read, instead of asking for all the memory");
    audio_quit();
    put_tone(RATE);
}

/** @brief All the tests of the sound. */
int main(int argc, char **argv) {
    (void)argc, (void)argv;
    SDL_CreateDirectory(FOLDER "/instruments");
    SDL_CreateDirectory(FOLDER "/music");
    SDL_CreateDirectory(FOLDER "/sfx");
    asset_live(FOLDER);
    put_tone(RATE);
    test_score();
    test_pause();
    test_one_side();
    test_nonsense();
    test_places();
    test_stay();
    test_not_numbers();
    test_ends();
    test_slow_file();
    test_device();
    static const char *const FILES[] = {"/sfx/tone.wav", "/sfx", "/instruments/tone.wav", "/instruments/i.sfz",
        "/instruments", "/music/s.mid", "/music/mono.ogg", "/music", ""};
    for (size_t i = 0; i < SDL_arraysize(FILES); i++) {
        char path[200];
        SDL_snprintf(path, sizeof path, FOLDER "%s", FILES[i]);
        SDL_RemovePath(path);
    }
    return bad != 0;
}
