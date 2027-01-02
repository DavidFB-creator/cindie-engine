/**
 * @file instruments.c
 * @brief Instruments, and the notes that they are playing.
 *
 * An instrument is an SFZ file: a text that says, for each range of notes, which recording is heard and how it starts and ends. Only the
 * usual words of that format are understood; the others are skipped.
 */
#include "audio/inside.h"
#include "platform/asset.h"
#include <math.h>
#include <string.h>

/** The most notes at once. When there are more, the one that is dying away goes. */
#define MAX_NOTES 64
/** How loud a note is: several together have to be about as loud as a recorded song. */
#define NOTE_GAIN 2.6f
/** The most recordings in an instrument. */
#define MAX_REGIONS 256

/** @brief A recording, as it came in its file. */
typedef struct {
    char name[96]; ///< of its file, so that it is not read twice
    Sint16 *data; ///< one after the other or, if there are two sides, left, right, left, right...
    int count; ///< how many moments
    int sides; ///< 1 or 2
    int rate; ///< moments a second
} Recording;

/** @brief When a recording is heard, and how. */
typedef struct {
    char sample[96]; ///< the file
    int recording; ///< its place in the list
    int low; ///< the lowest note
    int high; ///< the highest one
    int soft; ///< how hard at least, from 0 to 127
    int hard; ///< how hard at most
    float root; ///< the note at which it is heard as it is
    float volume; ///< times
    float pan; ///< from -1 to 1
    float attack; ///< seconds that it takes to start
    float decay; ///< seconds that it takes to go down to sustain
    float sustain; ///< how loud it is while it is held, from 0 to 1
    float release; ///< seconds that it takes to end when it is let go
    int loop_from; ///< to where it goes back while it is held
    int loop_to; ///< from where, or 0 if it does not
    bool no_loop; ///< it does not go back, whatever its loop says
    bool whole; ///< it is heard to the end, even if it is let go: a drum
    int turn; ///< of those that take turns, which one it is, from 1
    int turns; ///< how many there are
    int group; ///< which group it is in, or 0
    int silences; ///< which group it silences, or 0: a closed cymbal, the open one
} Region;

/** @brief An instrument. */
typedef struct {
    Region *regions; ///< what can be heard
    int region_count; ///< how many
    Recording *recordings; ///< the files
    int recording_count; ///< how many
    unsigned char turn[128]; ///< how many times each note has been played: for those that take turns
} Played;

/** @brief What a note is doing. */
typedef enum { NOTE_FREE, NOTE_ATTACK, NOTE_HELD, NOTE_ENDING } NoteState;

/** @brief A note that is being heard. */
typedef struct {
    NoteState state; ///< what it is doing
    NoteAsked asked; ///< what it was asked for
    const Region *region; ///< how it is heard
    const Recording *recording; ///< what is heard
    double at; ///< which moment of the recording it is on
    float level; ///< how far it has got in what it is doing, from 0 to 1
    float left; ///< how loud it is on the left, now
    float right; ///< and on the right
    int frames; ///< how many are left before it is let go, or -1
    bool waits; ///< it has been let go, but the pedal holds it
    bool fresh; ///< it has not been heard yet
} Note;

static Played played[MAX_INSTRUMENTS]; ///< the instruments
static Note notes[MAX_NOTES]; ///< the notes

// ---------- reading them

/** @brief A number of the file. What is not one is 0: with a single one that is not, all the music would be silent for ever. */
static float number(const char *s) {
    double n = SDL_atof(s);
    return n > -1e6 && n < 1e6 ? (float)n : 0;
}

/** @brief The number of a note that is written as a number or as c4, f#3 or eb5. */
static float note_number(const char *s) {
    static const int STEP[7] = {9, 11, 0, 2, 4, 5, 7}; // a, b, c...
    int letter = SDL_tolower((unsigned char)*s) - 'a';
    if (letter < 0 || letter > 6) {
        return number(s);
    }
    int note = STEP[letter];
    s++;
    if (*s == '#' || *s == 'b') {
        note += *s == '#' ? 1 : -1;
        s++;
    }
    return (float)(note + 12 * (SDL_atoi(s) + 1));
}

/** @brief One word of the file, such as lokey=60. */
static void set_word(Region *r, const char *word, const char *value) {
    float n = number(value);

    const struct {
        const char *word;
        float *to;
        float times; ///< it is multiplied by this
        float low; ///< the least that it can be, once multiplied
        float high; ///< and the most
    } NUMBERS[] = {{"ampeg_attack", &r->attack, 1, 0, 100}, {"ampeg_decay", &r->decay, 1, 0, 100},
        {"ampeg_release", &r->release, 1, 0, 100}, {"ampeg_sustain", &r->sustain, .01f, 0, 1},
        {"pan", &r->pan, .01f, -1, 1}};

    for (size_t i = 0; i < SDL_arraysize(NUMBERS); i++) {
        if (!strcmp(word, NUMBERS[i].word)) {
            *NUMBERS[i].to = SDL_clamp(n * NUMBERS[i].times, NUMBERS[i].low, NUMBERS[i].high);
            return;
        }
    }

    const struct {
        const char *word;
        int *to;
    } WHOLE[] = {{"lovel", &r->soft}, {"hivel", &r->hard}, {"loop_start", &r->loop_from}, {"loop_end", &r->loop_to},
        {"seq_position", &r->turn}, {"seq_length", &r->turns}, {"group", &r->group}, {"off_by", &r->silences}};

    for (size_t i = 0; i < SDL_arraysize(WHOLE); i++) {
        if (!strcmp(word, WHOLE[i].word)) {
            *WHOLE[i].to = SDL_max(SDL_atoi(value), 0);
            return;
        }
    }
    if (!strcmp(word, "sample")) {
        SDL_strlcpy(r->sample, value, sizeof r->sample);
        for (char *c = r->sample; *c; c++) {
            *c = *c == '\\' ? '/' : *c;
        }
    } else if (!strcmp(word, "key")) {
        r->low = r->high = (int)note_number(value);
        r->root = note_number(value);
    } else if (!strcmp(word, "lokey")) {
        r->low = (int)note_number(value);
    } else if (!strcmp(word, "hikey")) {
        r->high = (int)note_number(value);
    } else if (!strcmp(word, "pitch_keycenter")) {
        r->root = note_number(value);
    } else if (!strcmp(word, "tune")) {
        r->root -= SDL_clamp(n, -9600, 9600) / 100;
    } else if (!strcmp(word, "volume")) {
        r->volume = SDL_powf(10, SDL_clamp(n, -144, 12) / 20);
    } else if (!strcmp(word, "loop_mode")) {
        r->whole = !strcmp(value, "one_shot");
        r->no_loop = r->whole || !strcmp(value, "no_loop"); // where the loop is can be said before or after
    }
}

/** @brief The words of a line. The value of one of them can have spaces: it goes on until the next word. */
static void read_words(Region *r, char *s) {
    while (*(s += strspn(s, " \t"))) {
        char *equals = strchr(s, '=');
        if (!equals) {
            return;
        }
        char *value = equals + 1, *next = strchr(value, '='), *end = next ? next : value + strlen(value);
        while (next && end > value && end[-1] != ' ' && end[-1] != '\t') { // back to where the next word starts
            end--;
        }
        char *rest = end;
        while (end > value && (end[-1] == ' ' || end[-1] == '\t')) {
            end--;
        }
        *equals = *end = 0;
        set_word(r, s, value);
        s = rest;
    }
}

/** @brief Reads the file of a recording, or finds it if it is already there. -1 if it cannot. */
static int find_recording(Played *p, const char *name) {
    for (int i = 0; i < p->recording_count; i++) {
        if (!strcmp(p->recordings[i].name, name)) {
            return i;
        }
    }
    char path[160];
    size_t size;
    SDL_AudioSpec is;
    Uint8 *raw = NULL, *out = NULL;
    Uint32 bytes;
    int made = 0;
    SDL_snprintf(path, sizeof path, "instruments/%s", name);
    void *file = asset_load(path, &size);
    if (file && SDL_LoadWAV_IO(SDL_IOFromConstMem(file, size), true, &is, &raw, &bytes) && rate_is_good(is.freq)) {
        SDL_AudioSpec want = {SDL_AUDIO_S16, SDL_min(is.channels, 2), is.freq};
        SDL_ConvertAudioSamples(&is, raw, (int)bytes, &want, &out, &made);
        is.channels = want.channels;
    }
    SDL_free(file);
    SDL_free(raw);
    Recording *more = out ? SDL_realloc(p->recordings, (size_t)(p->recording_count + 1) * sizeof *more) : NULL;
    if (!more) {
        SDL_Log("No recording %s: %s", path, SDL_GetError());
        SDL_free(out);
        return -1;
    }
    p->recordings = more;
    Recording *r = &p->recordings[p->recording_count];
    *r = (Recording){.data = (Sint16 *)out, .count = made / (2 * is.channels), .sides = is.channels, .rate = is.freq};
    SDL_strlcpy(r->name, name, sizeof r->name);
    return p->recording_count++;
}

/** @brief A region is finished: it is only kept if its recording can be heard. */
static void keep_region(Played *p, Region *r) {
    if (!r->sample[0] || p->region_count == MAX_REGIONS) {
        return;
    }
    r->recording = find_recording(p, r->sample);
    if (r->recording < 0) {
        return;
    }
    int count = p->recordings[r->recording].count;
    r->loop_to = r->no_loop ? 0 : r->loop_to;
    if (r->loop_to >= count || r->loop_from >= r->loop_to) {
        r->loop_to = r->loop_to && r->loop_from < count - 1 ? count - 1 : 0;
    }
    Region *more = SDL_realloc(p->regions, (size_t)(p->region_count + 1) * sizeof *more);
    if (more) {
        p->regions = more;
        p->regions[p->region_count++] = *r;
    }
}

/** @brief Reads the text of an instrument. */
static void read_sfz(Played *p, char *text) {
    const Region usual = {.high = 127, .hard = 127, .root = 60, .volume = 1, .sustain = 1, .release = .12f};
    Region global = usual, group = usual, region = usual, *now = &global;
    char *rest;
    for (char *line = SDL_strtok_r(text, "\r\n", &rest); line; line = SDL_strtok_r(NULL, "\r\n", &rest)) {
        char *note = strstr(line, "//");
        if (note) {
            *note = 0;
        }
        while (*line) {
            char *head = strchr(line, '<'), *close = head ? strchr(head, '>') : NULL;
            if (head) {
                *head = 0;
            }
            read_words(now, line);
            if (!close) {
                break;
            }
            *close = 0;
            if (now == &region) {
                keep_region(p, &region);
            }
            if (!strcmp(head + 1, "global")) {
                global = usual;
                now = &global;
            } else if (!strcmp(head + 1, "group")) {
                group = global;
                now = &group;
            } else if (!strcmp(head + 1, "region")) {
                if (now == &global) {
                    group = global;
                }
                region = group;
                now = &region;
            } else { // <control> and others: what they say is not used
                static Region nowhere;
                now = &nowhere;
            }
            line = close + 1;
        }
    }
    if (now == &region) {
        keep_region(p, &region);
    }
}

/** @brief Gives back the memory of one of them. */
static void forget(Played *p) {
    for (int i = 0; i < p->recording_count; i++) {
        SDL_free(p->recordings[i].data);
    }
    SDL_free(p->recordings);
    SDL_free(p->regions);
    *p = (Played){0};
}

/** @brief Reads an instrument. It is read apart, and it is only put in its place when it is finished. */
bool instrument_load(Instrument which, const char *name) {
    char path[160];
    SDL_snprintf(path, sizeof path, "instruments/%s.sfz", name);
    char *text = asset_load(path, NULL);
    Played p = {0};
    if (text) {
        read_sfz(&p, text);
        SDL_free(text);
    }
    if (!p.region_count) {
        SDL_Log("No instrument %s: %s", path, text ? "there is nothing to be heard in it" : "it is not there");
        forget(&p);
        return false;
    }
    audio_hold();
    played[which] = p;
    audio_release();
    return true;
}

/** @brief Gives their memory back. */
void instruments_quit(void) {
    memset(notes, 0, sizeof notes);
    for (int i = 0; i < MAX_INSTRUMENTS; i++) {
        forget(&played[i]);
    }
}

// ---------- playing them

/** @brief A place for another note: a free one or, if there is none, that of the one that is heard the least. */
static Note *free_note(void) {
    Note *best = &notes[0];
    float least = 1e9f;
    for (int i = 0; i < MAX_NOTES; i++) {
        if (notes[i].state == NOTE_FREE) {
            return &notes[i];
        }
        float loud = (notes[i].left + notes[i].right) * (notes[i].state == NOTE_ENDING ? .1f : 1.f) +
                     (notes[i].fresh ? 9.f : 0.f);
        if (loud < least) {
            least = loud;
            best = &notes[i];
        }
    }
    return best;
}

/** @brief Starts one of the recordings of an instrument. */
static void start_region(Played *p, const Region *region, const NoteAsked *asked) {
    if (region->silences) {
        for (int i = 0; i < MAX_NOTES; i++) {
            if (notes[i].state != NOTE_FREE && notes[i].asked.instrument == asked->instrument &&
                notes[i].region->group == region->silences) {
                notes[i].state = NOTE_ENDING;
            }
        }
    }
    *free_note() = (Note){.state = NOTE_ATTACK,
        .asked = *asked,
        .region = region,
        .recording = &p->recordings[region->recording],
        .frames = asked->frames,
        .fresh = true};
}

/** @brief A note starts. */
void note_start(const NoteAsked *asked) {
    if (asked->instrument < 0 || asked->instrument >= MAX_INSTRUMENTS || asked->note < 0 || asked->note > 127) {
        return;
    }
    Played *p = &played[asked->instrument];
    int hard = SDL_clamp((int)(asked->velocity * 127 + .5f), 1, 127);
    for (int i = 0; i < p->region_count; i++) {
        const Region *r = &p->regions[i];
        if (asked->note >= r->low && asked->note <= r->high && hard >= r->soft && hard <= r->hard &&
            (r->turns < 2 || p->turn[asked->note] % r->turns == r->turn - 1)) {
            start_region(p, r, asked);
        }
    }
    p->turn[asked->note]++;
}

/** @brief A note is let go, unless it is a drum or the pedal holds it. */
static void let_go(Note *n) {
    const Channel *channel = songs_channel(n->asked.song, n->asked.channel);
    n->frames = -1;
    if (channel && channel->pedal) {
        n->waits = true;
    } else if (!n->region->whole) {
        n->state = NOTE_ENDING;
        n->waits = false;
    }
}

/** @brief Whoever plays it lifts the finger. */
void note_let_go(int song, int channel, int note) {
    for (int i = 0; i < MAX_NOTES; i++) {
        Note *n = &notes[i];
        if ((n->state == NOTE_ATTACK || n->state == NOTE_HELD) && !n->waits && n->asked.song == song &&
            n->asked.channel == channel && n->asked.note == note) {
            let_go(n);
        }
    }
}

/** @brief All those of a song. */
void notes_let_go(int song) {
    for (int i = 0; i < MAX_NOTES; i++) {
        if (notes[i].state != NOTE_FREE && notes[i].asked.song == song) {
            notes[i].state = NOTE_ENDING;
        }
    }
}

/** @brief All the fingers of a song are lifted: what is heard to its end goes on. */
void notes_lift(int song) {
    for (int i = 0; i < MAX_NOTES; i++) {
        if ((notes[i].state == NOTE_ATTACK || notes[i].state == NOTE_HELD) && notes[i].asked.song == song) {
            let_go(&notes[i]);
        }
    }
}

/** @brief One slice more of how a note starts and ends. */
static void move_on(Note *n) {
    const Region *r = n->region;
    const float slice = (float)SLICE / RATE;
    if (n->frames >= 0 && (n->frames -= SLICE) < 0) {
        let_go(n);
    }
    const Channel *channel = songs_channel(n->asked.song, n->asked.channel);
    if (n->waits && !(channel && channel->pedal)) {
        n->waits = false;
        n->state = r->whole ? n->state : NOTE_ENDING;
    }
    if (n->state == NOTE_ATTACK) {
        n->level += r->attack > slice ? slice / r->attack : 1;
        if (n->level >= 1) {
            n->level = 1;
            n->state = NOTE_HELD;
        }
    } else if (n->state == NOTE_HELD) {
        n->level = r->sustain + (n->level - r->sustain) * SDL_expf(-slice * 4 / SDL_max(r->decay, .001f));
    } else {
        n->level *= SDL_expf(-slice * 6.9f / SDL_max(r->release, .005f)); // after that time, a thousandth is left
        if (n->level < .0005f) {
            n->state = NOTE_FREE;
        }
    }
}

/** @brief What is heard between four moments of a recording, on a curve that goes through the two in the middle. */
static inline float between(float a, float b, float c, float d, float t) {
    float turn = (c - a) * .5f, next = (d - b) * .5f, drop = b - c;
    return ((2 * drop + turn + next) * t - 3 * drop - 2 * turn - next) * t * t + turn * t + b;
}

/** @brief Adds one slice of a note. */
static void render_note(Note *n, float *out) {
    move_on(n);
    const Region *r = n->region;
    const Recording *rec = n->recording;
    const Channel *channel = songs_channel(n->asked.song, n->asked.channel);
    float higher = (float)n->asked.note - r->root + (float)songs_shift(n->asked.song, n->asked.channel) +
                   (channel ? channel->bend : 0),
          loud = NOTE_GAIN * n->level * r->volume * n->asked.velocity * n->asked.velocity *
                 songs_volume(n->asked.song, n->asked.channel) *
                 (channel ? channel->volume * channel->volume * channel->expression * channel->expression : 1),
          pan = SDL_clamp(r->pan + (channel ? channel->pan : 0), -1, 1);
    double step = SDL_pow(2, SDL_clamp(higher, -120, 120) / 12) * rec->rate / RATE;
    // the same strength all the way from one side to the other
    float left = loud * SDL_cosf((pan + 1) * .785398f), right = loud * SDL_sinf((pan + 1) * .785398f);
    if (n->fresh) { // it starts as loud as it has to be, and not from silence
        n->left = left;
        n->right = right;
        n->fresh = false;
    }
    float more_left = (left - n->left) / SLICE, more_right = (right - n->right) / SLICE;
    const int sides = rec->sides, last = rec->count - 1;
    bool loops = r->loop_to > 0;
    for (int i = 0; i < SLICE; i++) {
        int k = (int)n->at;
        if (loops && k >= r->loop_to) {
            // a very high note can go on more than a whole turn at once
            n->at = r->loop_from + SDL_fmod(n->at - r->loop_from, r->loop_to - r->loop_from);
            k = (int)n->at;
        } else if (k >= last) {
            n->state = NOTE_FREE;
            return;
        }
        int k2 = loops && k + 2 >= r->loop_to ? k + 2 - (r->loop_to - r->loop_from) : SDL_min(k + 2, last);
        int k1 = loops && k + 1 >= r->loop_to ? k + 1 - (r->loop_to - r->loop_from) : k + 1, k0 = SDL_max(k - 1, 0);
        float t = (float)(n->at - k);
        const Sint16 *d = rec->data;
        float a = between(d[k0 * sides], d[k * sides], d[k1 * sides], d[k2 * sides], t),
              b = sides == 1 ? a : between(d[k0 * 2 + 1], d[k * 2 + 1], d[k1 * 2 + 1], d[k2 * 2 + 1], t);
        n->left += more_left;
        n->right += more_right;
        out[i * 2] += a * n->left / 32768;
        out[i * 2 + 1] += b * n->right / 32768;
        n->at += step;
    }
}

/** @brief Adds one slice of all the notes. */
void notes_render(float *out) {
    for (int i = 0; i < MAX_NOTES; i++) {
        if (notes[i].state != NOTE_FREE && (notes[i].asked.song < 0 || songs_go_on())) {
            render_note(&notes[i], out);
        }
    }
}
