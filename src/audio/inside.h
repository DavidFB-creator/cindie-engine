/**
 * @file inside.h
 * @brief What the files of this folder share. Nothing outside of it can use this. All of it is called with the sound held: from the
 * thread that plays, or between SDL_LockAudioStream() and SDL_UnlockAudioStream().
 */
#pragma once
#include "audio/audio.h"
#include <SDL3/SDL.h>

/** Moments a second. */
#define RATE 48000
/** What is played changes every so many moments: less than a thousandth of a second, which is not noticed. */
#define SLICE 32

/** @brief What a channel of a score has been told. */
typedef struct {
    int program; ///< which instrument
    float volume; ///< from 0 to 1
    float expression; ///< from 0 to 1
    float pan; ///< from -1, on the left, to 1, on the right
    float bend; ///< in semitones
    bool pedal; ///< the notes that are let go go on
} Channel;

/** @brief A note that somebody asks for. */
typedef struct {
    Instrument instrument; ///< which instrument
    int note; ///< which note
    float velocity; ///< how hard, from 0 to 1
    int song; ///< of which song, or -1 for note_play()
    int channel; ///< of which channel of that song
    int frames; ///< how long, or -1 until it is let go
} NoteAsked;

// ---------- instruments.c

bool instrument_load(Instrument which, const char *name); ///< reads one; false, and why in the log, if it cannot
void instruments_quit(void); ///< gives their memory back
void note_start(const NoteAsked *asked); ///< a note starts
void note_let_go(int song, int channel, int note); ///< whoever plays it lifts the finger
void notes_let_go(int song); ///< all those of a song
void notes_lift(int song); ///< the same as if whoever plays lifted all their fingers: a drum rings to its end
/** Adds one slice of all the notes. The volume of a note of a song is what songs_volume() says. */
void notes_render(float *out);

// ---------- songs.c

void songs_setup(const AudioSetup *setup); ///< which ones there are
void songs_load(void); ///< reads them; it holds the sound only for a moment, so it can be done meanwhile
bool song_reload(const char *name); ///< the file of a song has changed; false if it is of none of them
void songs_render(float *out, int frames); ///< adds the recordings, and plays the scores
void songs_quit(void); ///< gives their memory back
float songs_volume(int song, int part); ///< how loud a part of a song is now
bool songs_go_on(void); ///< false when the music is in a pause: its notes stay where they are
const Channel *songs_channel(int song, int channel); ///< what a channel has been told, or NULL for note_play()
int songs_shift(int song, int channel); ///< in semitones
float songs_key(void); ///< how much higher the tuned effects are now
extern SDL_AudioStream *audio_output; ///< where everything goes out, or NULL
bool rate_is_good(int rate); ///< can a recording have so many moments a second?
void audio_hold(void); ///< from here to audio_release(), nothing changes meanwhile
void audio_release(void); ///< see audio_hold()

// ---------- hall.c

void hall_forget(void); ///< nothing is left of what was heard
void hall_render(const float *in, float *out, int frames, float amount); ///< adds the echo of a place
