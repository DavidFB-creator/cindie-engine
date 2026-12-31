/**
 * @file score.h
 * @brief Reads scores: MIDI files. It does not know anything about sound, so it can be tested on its own.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>

/** @brief What can happen in a score. */
typedef enum {
    SCORE_OFF, ///< a note is let go
    SCORE_ON, ///< a note starts: a is which one, and b how hard, from 1 to 127
    SCORE_CONTROL, ///< something of the channel changes: a is what, and b how much, from 0 to 127
    SCORE_PROGRAM, ///< the channel changes to another instrument: a is which one
    SCORE_BEND, ///< the channel is bent: value, from -1 to 1
    SCORE_TEMPO ///< how fast it goes: value, in beats a second
} ScoreKind;

/** @brief Something that happens at a moment of a score. */
typedef struct {
    double beat; ///< when, in beats from the start
    int order; ///< what happens at the same time keeps the order of the file
    unsigned char kind; ///< one of ScoreKind
    unsigned char channel; ///< from 0 to 15
    unsigned char a; ///< see ScoreKind
    unsigned char b; ///< see ScoreKind
    float value; ///< see ScoreKind
} ScoreEvent;

/** @brief A whole score. */
typedef struct {
    ScoreEvent *events; ///< in order
    int count; ///< how many
    double length; ///< in beats: here it goes back
    double loop; ///< to this beat: the one of a marker called loopStart, or 0. One called loopEnd changes the length
} Score;

/**
 * @brief Reads a MIDI file.
 * @param score where it goes
 * @param data the file
 * @param size how many bytes
 * @return false if it is not one, or it is cut or wrong; then there is nothing to free
 */
bool score_read(Score *score, const unsigned char *data, size_t size);
void score_free(Score *score); ///< gives its memory back
