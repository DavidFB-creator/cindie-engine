/**
 * @file main.c
 * @brief Where a game begins on an iPhone: the system has to open first, and then it calls the game. A game that already includes SDL_main.h
 * has its own, and that one is used.
 */
#include <SDL3/SDL.h>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#undef main

int SDL_main(int argc, char *argv[]);

/** @brief The system opens, and then the game. */
__attribute__((weak)) int main(int argc, char *argv[]) {
    return SDL_RunApp(argc, argv, SDL_main, NULL);
}
