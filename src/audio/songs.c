/**
 * @file songs.c
 * @brief The songs: recordings, which are unpacked as they play, and scores, which are played note by note. One fades into the other,
 * whatever each of them is.
 */
#include "audio/inside.h"
#include "audio/score.h"
#include "platform/asset.h"
#include <math.h>
#include <string.h>
#define STB_VORBIS_HEADER_ONLY
#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_NO_STDIO
#include "stb_vorbis.c"

/** How much closer the volume of a song gets to its place in each slice: when it comes in, and when it leaves. */
#define COMES .0038f
/** See COMES. */
#define LEAVES .0019f
/** Under this it is not heard. */
#define SILENT .0005f

/** @brief A song. */
typedef struct {
    stb_vorbis *decoder[MAX_PARTS]; ///< what unpacks each part of a recording
    void *file[MAX_PARTS]; ///< the files, which stay in memory: they are unpacked from there
    int parts; ///< how many there are
    Score score; ///< if it is a score, what it says
    Channel channels[MAX_PARTS]; ///< and what each channel has been told
    int next; ///< the next thing to happen in it
    float tempo; ///< beats a second
    double beat; ///< which beat it is on
    float volume; ///< how loud it is now, from 0 to 1
    bool ready; ///< it can be heard
} Track;

static const AudioSetup *setup; ///< what the game has
static Track tracks[MAX_SONGS]; ///< the songs, in the order of the game
static float part_level[MAX_PARTS]; ///< how loud each part is now
static SDL_AtomicInt wanted; ///< the song that has to play
static SDL_AtomicInt paused; ///< the music is stopped, to go on later from where it was
static float part_wanted[MAX_PARTS]; ///< how loud each part has to be
static float speed = 1; ///< see music_speed()
static int shift; ///< see music_shift()
static float gate =
    1; ///< how open the door is that all of them go through: it closes in the pause, but without a click

/** @brief Which song is playing: the first one, if the one asked for is not there. */
static int current(void) {
    int k = SDL_GetAtomicInt(&wanted);
    return tracks[k].ready ? k : 0;
}

/** @brief Gets the songs ready to be read. */
void songs_setup(const AudioSetup *with) {
    setup = with;
    for (int i = 0; i < MAX_PARTS; i++) {
        part_level[i] = part_wanted[i] = 1;
    }
}

/** @brief All the channels as they are before the score says anything. */
static void reset_channels(Track *t) {
    for (int i = 0; i < MAX_PARTS; i++) {
        t->channels[i] = (Channel){.program = i == 9 ? DRUMS : 0, .volume = .79f, .expression = 1};
    }
}

/** @brief Reads one of the files of a recording. */
static bool load_part(Track *t, const char *path) {
    size_t size;
    int error;
    void *file = asset_load(path, &size);
    stb_vorbis *decoder = file ? stb_vorbis_open_memory(file, (int)size, &error, NULL) : NULL;
    if (decoder && stb_vorbis_get_info(decoder).sample_rate != RATE) {
        SDL_Log("Not at 48 kHz: %s", path);
        stb_vorbis_close(decoder);
        decoder = NULL;
    } else if (!decoder) {
        SDL_Log("No song %s", path);
    }
    if (!decoder) {
        SDL_free(file);
        return false;
    }
    t->file[t->parts] = file;
    t->decoder[t->parts++] = decoder;
    return true;
}

/** @brief The file of a song, or of one of its parts, which are counted from 0. */
static void song_path(const SongFile *song, int part, char *path, size_t room) {
    if (song->score) {
        SDL_snprintf(path, room, "music/%s.mid", song->name);
    } else if (song->parts) {
        SDL_snprintf(path, room, "music/%s%d.ogg", song->name, part + 1);
    } else {
        SDL_snprintf(path, room, "music/%s.ogg", song->name);
    }
}

/** @brief Is this file of this song? */
static bool is_of(const SongFile *song, const char *name) {
    char path[120];
    for (int i = 0; i < SDL_clamp(song->parts, 1, MAX_PARTS); i++) {
        song_path(song, i, path, sizeof path);
        if (!strcmp(path, name)) {
            return true;
        }
    }
    return false;
}

/** @brief Reads a song. */
static bool load_song(Track *t, const SongFile *song) {
    char path[120];
    *t = (Track){.tempo = song->tempo > 0 ? song->tempo / 60 : 2};
    if (song->score) {
        size_t size = 0;
        song_path(song, 0, path, sizeof path);
        unsigned char *file = asset_load(path, &size);
        bool ok = score_read(&t->score, file, size);
        if (!ok) {
            SDL_Log("No score %s", path);
        }
        SDL_free(file);
        reset_channels(t);
        return ok;
    }
    for (int i = 0; i < SDL_clamp(song->parts, 1, MAX_PARTS); i++) {
        song_path(song, i, path, sizeof path);
        if (!load_part(t, path)) {
            break;
        }
    }
    return t->parts > 0;
}

/** @brief Reads all of them. */
void songs_load(void) {
    for (int k = 0; k < SDL_min(setup->song_count, MAX_SONGS); k++) {
        Track t;
        t.ready = load_song(&t, &setup->songs[k]);
        audio_hold();
        tracks[k] = t;
        audio_release();
    }
}

/** @brief Gives back what a song has. */
static void free_track(Track *t) {
    for (int i = 0; i < t->parts; i++) {
        stb_vorbis_close(t->decoder[i]);
        SDL_free(t->file[i]);
    }
    score_free(&t->score);
    *t = (Track){0};
}

/** @brief Gives their memory back. */
void songs_quit(void) {
    for (int k = 0; k < MAX_SONGS; k++) {
        free_track(&tracks[k]);
    }
}

/** @brief The file of a song has changed: it starts again with the new one. If it cannot be read, the one that there was goes on. */
bool song_reload(const char *name) {
    for (int k = 0; k < SDL_min(setup->song_count, MAX_SONGS); k++) {
        if (!is_of(&setup->songs[k], name)) {
            continue;
        }
        Track fresh, old;
        fresh.ready = load_song(&fresh, &setup->songs[k]);
        if (!fresh.ready) {
            free_track(&fresh);
            return true;
        }
        audio_hold();
        notes_let_go(k);
        old = tracks[k];
        fresh.volume = old.volume;
        tracks[k] = fresh;
        audio_release();
        free_track(&old);
        return true;
    }
    return false;
}

/** @brief Back to the beginning, or to where it repeats. */
static void rewind_score(Track *t, double beat) {
    t->beat = beat;
    t->next = 0;
    while (t->next < t->score.count && t->score.events[t->next].beat < beat) {
        t->next++;
    }
}

/** @brief The instrument that plays a program: the one of the game with that number or, if there is none, the first one. */
static Instrument who_plays(int program) {
    for (int i = 0; i < setup->instrument_count; i++) {
        if (setup->instruments[i].program == program) {
            return i;
        }
    }
    return program == DRUMS ? -1 : 0;
}

/** @brief A control of a channel. */
static void control(Channel *c, int what, int value) {
    if (what == 7) {
        c->volume = (float)value / 127;
    } else if (what == 11) {
        c->expression = (float)value / 127;
    } else if (what == 10) {
        c->pan = SDL_clamp(((float)value - 64) / 63, -1, 1);
    } else if (what == 64) {
        c->pedal = value >= 64;
    }
}

/** @brief Something happens in a score. */
static void happen(int song, const ScoreEvent *e) {
    Track *t = &tracks[song];
    Channel *c = &t->channels[e->channel];
    switch (e->kind) {
        case SCORE_ON:
            note_let_go(song, e->channel, e->a); // the same key cannot be pressed twice
            note_start(&(NoteAsked){who_plays(c->program), e->a, (float)e->b / 127, song, e->channel, -1});
            break;
        case SCORE_OFF:
            note_let_go(song, e->channel, e->a);
            break;
        case SCORE_CONTROL:
            control(c, e->a, e->b);
            break;
        case SCORE_PROGRAM:
            c->program = e->channel == 9 ? DRUMS : e->a;
            break;
        case SCORE_BEND:
            c->bend = e->value * 2;
            break;
        case SCORE_TEMPO:
            t->tempo = e->value;
            break;
        default:
            break;
    }
}

/** @brief One slice more of a score. */
static void play_score(int song) {
    Track *t = &tracks[song];
    t->beat += (double)t->tempo * speed * SLICE / RATE;
    for (int turns = 0; turns < 2; turns++) {
        while (t->next < t->score.count && t->score.events[t->next].beat <= t->beat &&
               t->score.events[t->next].beat < t->score.length) {
            happen(song, &t->score.events[t->next++]);
        }
        if (t->beat < t->score.length) {
            return;
        }
        notes_lift(song); // whatever was left held at the end; a drum rings on
        double beyond = t->beat - t->score.length;
        rewind_score(t, t->score.loop);
        t->beat += beyond; // what there is from there to here comes in the next turn
    }
}

/** @brief Adds a slice of a recording. All its parts are unpacked, even those that are not heard: they have to go together. */
static void play_recording(Track *t, float *out, float from, float to) {
    float unpacked[2 * SLICE];
    t->beat += (double)t->tempo * SLICE / RATE;
    for (int p = 0; p < t->parts; p++) {
        int got = 0;
        for (int tries = 0; got < SLICE && tries < 4; tries++) {
            got += stb_vorbis_get_samples_float_interleaved(t->decoder[p], 2, unpacked + got * 2, (SLICE - got) * 2);
            if (got < SLICE) { // it is over: again
                stb_vorbis_seek_start(t->decoder[p]);
                t->beat = 0;
            }
        }
        if (stb_vorbis_get_info(t->decoder[p]).channels == 1) { // its other side comes empty
            for (int i = 0; i < got; i++) {
                unpacked[i * 2 + 1] = unpacked[i * 2];
            }
        }
        float level = t->parts > 1 ? part_level[p] : 1;
        for (int i = 0; i < got; i++) {
            float loud = (from + (to - from) * (float)i / SLICE) * level;
            out[i * 2] += unpacked[i * 2] * loud;
            out[i * 2 + 1] += unpacked[i * 2 + 1] * loud;
        }
    }
}

/** @brief Do the songs go on, or are they in a pause? */
bool songs_go_on(void) {
    return gate >= .001f;
}

/** @brief One slice of all the songs. */
static void render_slice(float *out) {
    float before = gate;
    gate += ((SDL_GetAtomicInt(&paused) ? 0.f : 1.f) - gate) * .12f;
    if (!songs_go_on()) {
        return; // nothing goes on: it all stays where it is
    }
    for (int p = 0; p < MAX_PARTS; p++) {
        part_level[p] += (part_wanted[p] - part_level[p]) * .0025f;
    }
    int now = current();
    for (int k = 0; k < SDL_min(setup->song_count, MAX_SONGS); k++) {
        Track *t = &tracks[k];
        if (!t->ready || (k != now && t->volume == 0)) {
            continue;
        }
        if (k == now && t->volume == 0 && k != 0) { // another song always starts from its beginning
            t->beat = 0;
            for (int p = 0; p < t->parts; p++) {
                stb_vorbis_seek_start(t->decoder[p]);
            }
            if (t->score.count) {
                reset_channels(t);
                rewind_score(t, 0);
                t->volume = 1; // its first note is not cut
            }
        }
        float from = t->volume * before;
        t->volume += k == now ? (1 - t->volume) * COMES : -t->volume * LEAVES;
        if (k != now && t->volume < SILENT) {
            t->volume = 0;
            notes_let_go(k);
        } else if (t->score.count) {
            play_score(k);
        } else {
            play_recording(t, out, from, t->volume * gate);
        }
    }
}

/** @brief Adds the songs. */
void songs_render(float *out, int frames) {
    for (int i = 0; i + SLICE <= frames; i += SLICE) {
        render_slice(out + i * 2);
        notes_render(out + i * 2 + frames * 2);
    }
}

/** @brief How loud a part of a song is now. */
float songs_volume(int song, int part) {
    return song < 0 ? 1 : tracks[song].volume * part_level[part] * gate;
}

/** @brief What a channel has been told. */
const Channel *songs_channel(int song, int channel) {
    return song < 0 ? NULL : &tracks[song].channels[channel];
}

/** @brief How much higher a channel is played: the drums stay as they are. */
int songs_shift(int song, int channel) {
    return song >= 0 && tracks[song].channels[channel].program != DRUMS ? shift : 0;
}

/** @brief How much higher the tuned effects are. */
float songs_key(void) {
    int k = current();
    if (!setup || k >= setup->song_count) {
        return 1;
    }
    float key = setup->songs[k].key > 0 ? setup->songs[k].key : 1;
    return setup->songs[k].score ? key * SDL_powf(2, (float)shift / 12) : key;
}

/** @brief The song that has to play. */
void music_play(Song song) {
    SDL_SetAtomicInt(&wanted, song >= 0 && song < MAX_SONGS ? song : 0);
}

/** @brief Stops the music at once, or goes on with it from where it was. */
void music_pause(bool on) {
    SDL_SetAtomicInt(&paused, on);
}

/** @brief Brings in or takes out a part. */
void music_part(int part, float level) {
    if (part >= 0 && part < MAX_PARTS) {
        audio_hold();
        part_wanted[part] = isfinite(level) ? SDL_clamp(level, 0, 1) : part_wanted[part];
        audio_release();
    }
}

/** @brief How fast scores are played. */
void music_speed(float how) {
    if (!isfinite(how)) {
        return;
    }
    audio_hold();
    speed = SDL_clamp(how, .1f, 4);
    audio_release();
}

/** @brief How much higher scores are played. */
void music_shift(int semitones) {
    audio_hold();
    shift = SDL_clamp(semitones, -24, 24);
    audio_release();
}

/** @brief Which beat is being heard. */
double music_beat(void) {
    audio_hold();
    double beat = tracks[current()].beat;
    audio_release();
    return beat;
}
