/**
 * @file score.c
 * @brief Reads MIDI files, of one track or of several. Whatever the file says, it never reads outside of it.
 */
#include "audio/score.h"
#include <stdlib.h>
#include <string.h>

/** The most things that can happen in a score. */
#define MAX_EVENTS 1000000

/** @brief A place in the file. */
typedef struct {
    const unsigned char *at; ///< what comes next
    const unsigned char *end; ///< where it ends
    bool cut; ///< something was not there
} Reader;

/** @brief A score that is being read. */
typedef struct {
    Score *score; ///< where it goes
    int room; ///< how many events fit before asking for more memory
    double division; ///< how many ticks there are in a beat
    double stop; ///< the beat of the marker loopEnd, or -1
} Reading;

/** @brief One byte. */
static unsigned take(Reader *r) {
    if (r->at >= r->end) {
        r->cut = true;
        return 0;
    }
    return *r->at++;
}

/** @brief A number of several bytes, with the biggest one first. */
static unsigned take_number(Reader *r, int bytes) {
    unsigned n = 0;
    while (bytes--) {
        n = n << 8 | take(r);
    }
    return n;
}

/** @brief A number that takes as many bytes as it needs: the last one is under 128. */
static unsigned take_length(Reader *r) {
    unsigned n = 0, byte = 128;
    for (int i = 0; i < 4 && byte & 128; i++) {
        byte = take(r);
        n = n << 7 | (byte & 127);
    }
    return n;
}

/** @brief A piece of the file as a place on its own. */
static Reader take_piece(Reader *r, size_t size) {
    if (size > (size_t)(r->end - r->at)) {
        r->cut = true;
        size = (size_t)(r->end - r->at);
    }
    Reader piece = {r->at, r->at + size, false};
    r->at += size;
    return piece;
}

/** @brief Notes something down. False if there is no memory, or if there is too much. */
static bool add(Reading *reading, ScoreEvent event) {
    Score *s = reading->score;
    if (s->count == reading->room) {
        int room = reading->room ? reading->room * 2 : 1024;
        ScoreEvent *more = room > MAX_EVENTS ? NULL : realloc(s->events, (size_t)room * sizeof *more);
        if (!more) {
            return false;
        }
        s->events = more;
        reading->room = room;
    }
    event.order = s->count;
    s->events[s->count++] = event;
    return true;
}

/** @brief Is this text this word, without minding capital letters? */
static bool is_word(Reader text, const char *word) {
    size_t n = strlen(word);
    if ((size_t)(text.end - text.at) != n) {
        return false;
    }
    for (size_t i = 0; i < n; i++) {
        if ((text.at[i] | 32) != (word[i] | 32)) {
            return false;
        }
    }
    return true;
}

/** @brief What is not for a channel: the tempo and the markers. */
static bool read_meta(Reading *reading, Reader *r, double beat) {
    unsigned kind = take(r);
    Reader inside = take_piece(r, take_length(r));
    if (kind == 0x51) {
        unsigned microseconds = take_number(&inside, 3);
        return inside.cut || !microseconds ||
               add(reading, (ScoreEvent){.beat = beat, .kind = SCORE_TEMPO, .value = 1e6f / (float)microseconds});
    }
    if (kind == 0x06 && is_word(inside, "loopstart")) {
        reading->score->loop = beat;
    } else if (kind == 0x06 && is_word(inside, "loopend")) {
        reading->stop = beat;
    }
    return true;
}

/** @brief Something for a channel. */
static bool read_channel(Reading *reading, Reader *r, double beat, unsigned status) {
    ScoreEvent e = {.beat = beat, .channel = status & 15};
    e.a = take(r) & 127;
    unsigned what = status >> 4;
    if (what != 0xC && what != 0xD) { // these two only have one number
        e.b = take(r) & 127;
    }
    switch (what) {
        case 0x8:
            e.kind = SCORE_OFF;
            return add(reading, e);
        case 0x9: // one that starts without any force is one that ends
            e.kind = e.b ? SCORE_ON : SCORE_OFF;
            return add(reading, e);
        case 0xB:
            e.kind = SCORE_CONTROL;
            return add(reading, e);
        case 0xC:
            e.kind = SCORE_PROGRAM;
            return add(reading, e);
        case 0xE:
            e.kind = SCORE_BEND;
            e.value = ((float)(e.b << 7 | e.a) - 8192) / 8192;
            return add(reading, e);
        default: // how hard the keys are held: it is not used
            return true;
    }
}

/** @brief A track, from beginning to end. */
static bool read_track(Reading *reading, Reader r) {
    double ticks = 0;
    unsigned status = 0;
    while (r.at < r.end) {
        ticks += take_length(&r);
        double beat = ticks / reading->division;
        if (r.at < r.end && *r.at & 128) {
            status = take(&r); // otherwise, the same as the one before
        }
        bool ok = true;
        if (status == 0xFF) {
            if (r.at < r.end && *r.at == 0x2F) { // the end of the track
                reading->score->length = beat > reading->score->length ? beat : reading->score->length;
                return true;
            }
            ok = read_meta(reading, &r, beat);
        } else if (status == 0xF0 || status == 0xF7) {
            take_piece(&r, take_length(&r));
        } else if (status >= 0x80 && status < 0xF0) {
            ok = read_channel(reading, &r, beat, status);
        } else {
            return false;
        }
        if (!ok || r.cut) {
            return false;
        }
        reading->score->length = beat > reading->score->length ? beat : reading->score->length;
    }
    return true;
}

/** @brief Which one goes first. */
static int by_time(const void *a, const void *b) {
    const ScoreEvent *x = a, *y = b;
    return x->beat < y->beat ? -1 : x->beat > y->beat ? 1 : x->order - y->order;
}

/** @brief Reads all the pieces of the file. */
static bool read_all(Reading *reading, Reader r) {
    if (take_number(&r, 4) != 0x4D546864) { // MThd
        return false;
    }
    Reader head = take_piece(&r, take_number(&r, 4));
    unsigned kind = take_number(&head, 2);
    take_number(&head, 2);
    unsigned division = take_number(&head, 2);
    if (r.cut || head.cut || kind > 1 || !division ||
        division & 0x8000) { // those that go by film pictures are not for music
        return false;
    }
    reading->division = division;
    while (r.end - r.at >= 8) {
        unsigned name = take_number(&r, 4);
        Reader piece = take_piece(&r, take_number(&r, 4));
        if (r.cut || (name == 0x4D54726B && !read_track(reading, piece))) { // MTrk
            return false;
        }
    }
    return true;
}

/** @brief Reads a MIDI file. */
bool score_read(Score *score, const unsigned char *data, size_t size) {
    *score = (Score){0};
    Reading reading = {.score = score, .stop = -1};
    bool ok = data && read_all(&reading, (Reader){data, data + size, false}) && score->count;
    if (ok && reading.stop > 0) {
        score->length = reading.stop;
    }
    if (!ok || score->length <= 0) {
        score_free(score);
        return false;
    }
    if (score->loop >= score->length) {
        score->loop = 0;
    }
    qsort(score->events, (size_t)score->count, sizeof *score->events, by_time);
    return true;
}

/** @brief Gives its memory back. */
void score_free(Score *score) {
    free(score->events);
    *score = (Score){0};
}
