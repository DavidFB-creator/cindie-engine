/**
 * @file live.h
 * @brief While a game is being made: what is changed in its files is seen at once, with the game open.
 *
 * It is only so when it is opened with --live FOLDER, which is that of its assets. Images, texts, sounds and songs change on their own; of the
 * rest, such as a map, the game is told in Game.on_change.
 */
#pragma once

void live_start(const char *folder); ///< before anything is read
void live_look(void); ///< puts in what has changed since the last time
