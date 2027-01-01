/**
 * @file audio.h
 * @brief All that is heard: effects, songs that are recordings, and songs that the game plays by itself with instruments.
 *
 * Effects are WAV, because they have to sound at once. Recorded songs are Ogg Vorbis, which takes ten times less. And a score is a MIDI
 * file, of a few kilobytes, with instruments in SFZ: a text that says which recording is heard for each note. A game can use any of
 * them, and all at the same time.
 */
#pragma once
#include <stdbool.h>

/** The number of an effect: its place in the list of the game. */
typedef int Sound;

/** The number of a song: its place in the list of the game. The first one plays when there is no other. */
typedef int Song;

/** The number of an instrument: its place in the list of the game. */
typedef int Instrument;

/** The most effects in a game. */
#define MAX_SOUNDS 128
/** The most songs in a game. */
#define MAX_SONGS 32
/** The most instruments in a game. */
#define MAX_INSTRUMENTS 32
/** The most parts of a song: the channels of a score. */
#define MAX_PARTS 16
/** The program of the instrument that plays the drums of a score, which are always on channel 10. */
#define DRUMS 128

/** @brief An effect of the game: assets/sfx/NAME.wav */
typedef struct {
    const char *name; ///< of the file, without its folder nor .wav
    int takes; ///< if it is not 0, there are several, NAME1.wav, NAME2.wav..., and each time another one; 4 at most
    float vary; ///< how much its pitch changes by chance, such as .08, or 0
    bool tuned; ///< it is played in the key of the song: for notes, and not for noises
} SoundFile;

/** @brief A song of the game: a recording, assets/music/NAME.ogg at 48 kHz, or a score, assets/music/NAME.mid. */
typedef struct {
    const char *name; ///< of the file, without its folder nor its ending
    float key; ///< how much higher the tuned effects are with it, or 0 for as they are
    bool score; ///< it is a score, and the instruments of the game play it
    int parts; ///< if it is not 0, a recording in several parts that play together, NAME1.ogg, NAME2.ogg...: see music_part()
    float tempo; ///< beats a minute of a recording, for music_beat(); a score already says it
} SongFile;

/** @brief An instrument of the game: assets/instruments/NAME.sfz */
typedef struct {
    const char *name; ///< of the file, without its folder nor .sfz
    int program; ///< its number in the scores, from 0 to 127 as in General MIDI, or DRUMS
} InstrumentFile;

// ---------- effects

/**
 * @brief Plays an effect.
 * @param sound which one; if the game does not have it, nothing happens
 * @param volume volume, from 0 to 1
 * @param pitch 1 is its own; 2, an octave higher
 */
void sound_play(Sound sound, float volume, float pitch);
/**
 * @brief Plays an effect in a place of the world: it is heard on its side, and less the farther it is. If the ears move, it follows.
 * @param sound which one
 * @param x where it is, in the units of sound_ears()
 * @param y the same, downwards
 * @param volume volume right there, from 0 to 1
 * @param pitch 1 is its own
 */
void sound_play_at(Sound sound, float x, float y, float volume, float pitch);
/**
 * @brief A sound that lasts, such as an engine, a fire or an alarm: it goes on while this is called in every picture, and fades when it is not.
 * Its recording is joined with itself without a click, whatever it is.
 * @param sound which one
 * @param which any number, so that there can be several of the same sound: one for each fire
 * @param x where it is
 * @param y the same, downwards
 * @param volume volume right there, from 0 to 1; it can change
 * @param pitch 1 is its own; it can change, such as with the speed of a car
 */
void sound_stay(Sound sound, int which, float x, float y, float volume, float pitch);
/**
 * @brief From where it is heard: once per picture, nearly always what the camera looks at. If it is not called, the middle of the screen.
 * @param x the middle
 * @param y the same, downwards
 * @param reach from here on nothing is heard; at the start, 1400
 */
void sound_ears(float x, float y, float reach);
float sound_note(int step); ///< a pitch for sound_play(): the notes of a scale that always goes well, from 0 and up
void sound_level(float level); ///< how loud the effects that come next are: 1 as usual, 0 not at all

/**
 * @brief Plays a note with an instrument, over whatever is being heard.
 * @param instrument which one
 * @param note as in MIDI: 60 is the middle C, and each one more, a semitone
 * @param volume from 0 to 1
 * @param seconds how long it is held; after that, it dies away as that instrument does
 */
void note_play(Instrument instrument, int note, float volume, float seconds);

// ---------- songs

void music_play(Song song); ///< the song that has to play: one fades into the other. It can be called in every picture
void music_pause(bool on); ///< stops the music, to go on later from the same place
void music_lower(bool on); ///< turns the music down, such as in the pause

/**
 * @brief Brings in or takes out a part of the songs, little by little: the drums when there is danger, for example.
 * @param part from 0: in a score, its channel, which is one less than the number that music programs show; in a recording, its file
 * @param level from 0, not heard, to 1, as usual
 */
void music_part(int part, float level);
void music_speed(float speed); ///< how fast scores are played: 1 as they are written; recordings do not change
void music_shift(int semitones); ///< how much higher scores are played; the drums stay as they are
double music_beat(
    void); ///< which beat of the song is being heard, from 0, with decimals: to move things with the music
void music_hall(float amount); ///< how big the place where the instruments play sounds, from 0 to 1. At the start, .3

// ---------- everything

void audio_volume(float effects, float music); ///< what the player has chosen, from 0 to 1
void audio_mono(bool on); ///< the same in both ears, for whoever only hears with one

/** @brief What a game can be heard with. The lists have to stay where they are. */
typedef struct {
    const SoundFile *sounds; ///< the effects
    int sound_count; ///< how many
    const SongFile *songs; ///< the songs
    int song_count; ///< how many
    const InstrumentFile *instruments; ///< the instruments
    int instrument_count; ///< how many
} AudioSetup;

// ---------- only for src/run

void audio_init(
    const AudioSetup *setup, bool heard); ///< loads it all; if heard is false, it only sounds in audio_render()
void audio_reload(const char *name); ///< a file of a sound or of a song has changed
void audio_plugged(void); ///< a new sound output has appeared
void audio_render(float *out, int frames); ///< the next moments, left and right, at 48 kHz: 512 at most each time
void audio_quit(void); ///< stops everything
