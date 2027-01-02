/**
 * @file engine.c
 * @brief Start-up and the main loop, for any game.
 */
#include "run/engine.h"
#include "base/own_texts.h"
#include "base/settings.h"
#include "base/window.h"
#include "draw/ui.h"
#include "graphics/images.h"
#include "platform/arguments.h"
#include "platform/asset.h"
#include "platform/single_copy.h"
#include "run/input.h"
#include "run/inside.h"
#include "run/live.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** @brief Options that a game is opened with. All of them are for tests. */
typedef struct {
    bool another; ///< it opens though there is one already open
    bool door; ///< somebody from outside gives the orders: see door.h
    bool shown; ///< with a window, when it is opened by the door or to measure
    int unsafe[4]; ///< what cannot be used of the screen: see gfx_safe()
    const char *live; ///< the files are read from this folder, and can change
    const char *shot; ///< saves a picture to this file, without opening a window
    const char *sound; ///< saves what is heard to this file, without opening a window
    const char *keys; ///< what to press; see input_script()
    float at; ///< second of the picture
    float bench; ///< measures the frames per second for this long
    int w; ///< width of the window
    int h; ///< its height
} Options;

bool game_quit;
static const Game *game; ///< the one that is running

static Uint64 frame_last; ///< when the last picture was drawn
static double frame_clock; ///< seconds since the start: with more decimals than fit in a float after some hours
static bool dragging; ///< Windows has taken over the loop, because the window is being moved
static float bench_ms[100000]; ///< how long each picture of the measurement took
static int bench_count; ///< how many there are

/** Pictures between two looks at the files, when they can change: more or less three each second. */
#define LOOK_EVERY 20
/** The least that a window measures, in pixels. */
#define LEAST_SIDE 360

/** @brief Compares two numbers, for sorting. */
int floats_by_size(const void *a, const void *b) {
    float x = *(const float *)a, y = *(const float *)b;
    return x < y ? -1 : x > y;
}

/** @brief Reads the options. */
static Options read_options(int argc, char **argv) {
    Options o = {.at = 2, .w = 1280, .h = 720};
    for (int i = 1; i < argc; i += 2) {
        const char *name = argv[i], *value = i + 1 < argc ? argv[i + 1] : "";
        if (!strcmp(name, "--door")) { // --door hidden, or --door shown
            o.door = true;
            o.shown = !strcmp(value, "shown");
        } else if (!strcmp(name, "--shown")) {
            o.shown = !strcmp(value, "yes");
        } else if (!strcmp(name, "--another")) {
            o.another = !strcmp(value, "yes");
        } else if (!strcmp(name, "--live")) {
            o.live = value;
        } else if (!strcmp(name, "--shot")) {
            o.shot = value;
        } else if (!strcmp(name, "--sound")) {
            o.sound = value;
        } else if (!strcmp(name, "--keys")) {
            o.keys = value;
        } else if (!strcmp(name, "--at")) {
            o.at = SDL_clamp(strtof(value, NULL), 0, 3600);
        } else if (!strcmp(name, "--bench")) {
            o.bench = SDL_clamp(strtof(value, NULL), 0, 600);
        } else if (!strcmp(name, "--safe")) { // as if the screen had a notch
            sscanf(value, "%d,%d,%d,%d", &o.unsafe[0], &o.unsafe[1], &o.unsafe[2], &o.unsafe[3]);
        } else if (!strcmp(name, "--size")) {
            sscanf(value, "%dx%d", &o.w, &o.h);
        }
    }
    o.w = SDL_clamp(o.w, LEAST_SIDE, 7680);
    o.h = SDL_clamp(o.h, LEAST_SIDE, 7680);
    return o;
}

/**
 * @brief Something that the player has to know before the texts of the game can be read, or when they cannot be
 * drawn.
 */
static void warn(Uint32 kind, const char *what) {
    SDL_Log("%s", what);
    if (!game_testing) {
        SDL_ShowSimpleMessageBox(kind, game->name, what, main_window);
    }
}

/** @brief Tells the game that one of its files has changed. */
void game_changed(const char *name) {
    if (game->on_change) {
        game->on_change(name);
    }
}

/** @brief The game, once: what happens and what is drawn. */
static void play(void) {
    static int since_look;
    if (++since_look >= LOOK_EVERY) {
        since_look = 0;
        live_look();
    }
    ui_begin();
    game->frame();
    ui_end();
}

/** @brief The colour behind everything. */
static Color behind(void) {
    return game->background ? game->background() : COLOR_WHITE;
}

/** @brief Counts the frames per second and, if the setting is on, shows them. */
static void draw_fps(float dt) {
    static float time;
    static int frames, shown;
    time += dt;
    frames++;
    if (time > .5f) {
        shown = (int)((float)frames / time + .5f);
        time = 0;
        frames = 0;
    }
    if (settings.show_fps) {
        char s[16];
        SDL_snprintf(s, sizeof s, "%d", shown);
        text_draw(FONT_BOLD, 18, 0, view_area.x + view_area.w - 14, view_area.y + 18, ALIGN_RIGHT, COLOR_INK, s);
    }
}

/** @brief What the system says that cannot be used of the window, such as where the notch of a phone is. */
static void keep_safe(int w, int h) {
    SDL_Rect safe;
    int wide, high;
    if (SDL_GetWindowSafeArea(main_window, &safe) && SDL_GetWindowSize(main_window, &wide, &high) && wide > 0 &&
        high > 0) {
        float x = (float)w / (float)wide, y = (float)h / (float)high;
        gfx_safe((int)((float)safe.x * x), (int)((float)safe.y * y), w - (int)((float)(safe.x + safe.w) * x),
            h - (int)((float)(safe.y + safe.h) * y));
    }
}

/** @brief Is there a window for somebody to look at? The tests do not put any in front of whoever is using the computer. */
static bool is_seen(const Options *o) {
    return !o->shot && !o->sound && (o->shown || (!o->door && o->bench <= 0));
}

/**
 * @brief One picture: how much time has gone by, what happens, and drawing it.
 * @param o options
 * @return seconds since the one before
 */
static float run_frame(const Options *o) {
    Uint64 now = SDL_GetTicksNS();
    float dt = (float)((double)(now - frame_last) / 1e9);
    frame_last = now;
    input.dt = SDL_min(dt, .05f); // if it stalls, the game slows down instead of jumping
    frame_clock += input.dt;
    input.time = (float)SDL_fmod(frame_clock, 36000);
    input_repeat(dt);
    if (o->bench > 0) {
        input_script(o->keys, input.time - input.dt, input.time);
    }
    int w, h;
    SDL_GetWindowSizeInPixels(main_window, &w, &h);
    keep_safe(w, h);
    gfx_moment(input.time, settings.calm);
    if (!gfx_frame_begin(SDL_max(w, LEAST_SIDE), SDL_max(h, LEAST_SIDE))) {
        SDL_Delay(15);
        return dt;
    }
    play();
    if (SDL_GetWindowFlags(main_window) & SDL_WINDOW_MINIMIZED) { // nobody sees it
        SDL_Delay(15);
        return dt;
    }
    draw_fps(dt);
    if (is_seen(o)) {
        gfx_frame_end(behind(), NULL);
    } else {
        gfx_frame_unseen(behind());
    }
    return dt;
}

/** @brief While the window is dragged, Windows does not give the loop back: the pictures are drawn from here. */
static bool SDLCALL while_dragged(void *o, SDL_Event *e) {
    if (e->type == SDL_EVENT_WINDOW_EXPOSED && dragging && SDL_IsMainThread()) {
        dragging = false; // not one inside another
        input_clear();
        run_frame(o);
        dragging = true;
    }
    return true;
}

/** @brief Everything that has happened since the picture before. */
static bool read_events(void) {
    SDL_Event e;
    bool on = true;
    input_before();
    while (on && SDL_PollEvent(&e)) {
        on = input_event(&e);
    }
    input.now_ms = (double)SDL_GetTicksNS() / 1e6;
    return on;
}

/** @brief The loop, until the game closes. */
static void run_window(const Options *o) {
    double total = 0;
    frame_last = SDL_GetTicksNS();
    SDL_AddEventWatch(while_dragged, (void *)o);
    while (!game_quit) {
        if (gfx_lost()) {
            warn(SDL_MESSAGEBOX_WARNING, text_own(OWN_CARD_GONE));
            break;
        }
        gfx_wait();
        window_pace(); // before reading what the player does, so that it is the latest
        input_clear();
        dragging = true;
        bool on = read_events();
        dragging = false;
        if (!on) {
            break;
        }
        float dt = run_frame(o);
        total += dt;
        if (o->bench > 0) {
            if (total > 1 && bench_count < (int)SDL_arraysize(bench_ms)) { // the first second does not count
                bench_ms[bench_count++] = dt * 1000;
            }
            if (total > o->bench + 1) {
                break;
            }
        }
    }
    SDL_RemoveEventWatch(while_dragged, (void *)o);
}

/** @brief Saves what has been heard as a WAV of 16 bits. */
static bool save_sound(const char *path, const float *heard, int frames) {
    Uint32 bytes = (Uint32)frames * 4;
    Uint8 *file = SDL_calloc(1, 44 + (size_t)bytes);
    if (!file) {
        return false;
    }
    const Uint32 RATE = 48000, NUMBERS[][2] = {{4, 36 + bytes}, {16, 16}, {20, 2 << 16 | 1}, {24, RATE}, {28, RATE * 4},
                                   {32, 16 << 16 | 4}, {40, bytes}};
    memcpy(file, "RIFF", 4);
    memcpy(file + 8, "WAVEfmt ", 8);
    memcpy(file + 36, "data", 4);
    for (size_t i = 0; i < SDL_arraysize(NUMBERS); i++) {
        for (int k = 0; k < 4; k++) {
            file[NUMBERS[i][0] + k] = (Uint8)(NUMBERS[i][1] >> (8 * k));
        }
    }
    for (int i = 0; i < frames * 2; i++) {
        int v = (int)(SDL_clamp(heard[i], -1, 1) * 32767);
        file[44 + i * 2] = (Uint8)v;
        file[45 + i * 2] = (Uint8)(v >> 8);
    }
    bool ok = SDL_SaveFile(path, file, 44 + (size_t)bytes);
    SDL_free(file);
    return ok;
}

/** Moments of sound in a step, which is a sixtieth of a second. */
#define STEP_SOUND 800
/** The most sound that is kept for the door, in steps: two minutes. What is older goes. */
#define KEPT_STEPS 7200

static const Options *options; ///< what the game was opened with
static int step_count; ///< how many steps there have been
static bool by_steps = true; ///< the last picture was a step, and not one of a window
static float *heard; ///< what has been heard in them, round and round, or NULL if nobody wants it
static int heard_steps; ///< how many there have been since it was asked for the last time
static int heard_room; ///< how many fit

/** @brief What is heard between a picture and the next one. It is always worked out, also if nobody keeps it: the music is a clock. */
static void hear_step(void) {
    static float nobody[STEP_SOUND * 2];
    float *to = heard ? heard + (size_t)(heard_steps % heard_room) * STEP_SOUND * 2 : nobody;
    audio_render(to, STEP_SOUND / 2);
    audio_render(to + STEP_SOUND, STEP_SOUND / 2);
    heard_steps += heard != NULL;
}

/** @brief A sixtieth of a second more, without its sound. Time does not depend on the clock, so the same orders always give the same. */
static bool silent_step(void) {
    by_steps = true;
    const float dt = 1 / 60.f;
    float t = (float)step_count * dt;
    input_clear();
    input.dt = dt;
    input.time = t;
    input.now_ms = t * 1000.;
    input_script(
        options->keys, t, (float)(step_count + 1) * dt); // the same number as the next t: there is no gap in between
    input_pending();
    gfx_moment(input.time, settings.calm);
    int w = options->w, h = options->h;
    if (options->shown) {
        SDL_GetWindowSizeInPixels(main_window, &w, &h);
    }
    if (!gfx_frame_begin(SDL_max(w, LEAST_SIDE), SDL_max(h, LEAST_SIDE))) {
        return false;
    }
    play();
    step_count++;
    if (options->shown) {
        gfx_frame_end(behind(), NULL);
    }
    return !game_quit;
}

/** @brief The same, with what is heard from the picture before up to this one. So after a second there is exactly a second of sound. */
static bool fixed_step(void) {
    if (step_count && !options->shown) { // with a window, it is the speakers that ask for it
        hear_step();
    }
    return silent_step();
}

/** @brief The door asks for a picture. */
static bool door_shot(const char *png) {
    return gfx_frame_end(behind(), png);
}

/** @brief The door asks for what has been heard since the last time, or for the last two minutes of it. */
static int door_sound(const char *wav) {
    int steps = heard ? SDL_min(heard_steps, heard_room) : -1, first = heard ? heard_steps % heard_room : 0;
    if (steps < 0) {
        return -1;
    }
    if (heard_steps > heard_room && first) { // it has gone round: the oldest goes first again
        size_t step = STEP_SOUND * 2 * sizeof *heard;
        float *turned = SDL_malloc((size_t)heard_room * step);
        if (!turned) {
            return -1;
        }
        memcpy(turned, heard + (size_t)first * STEP_SOUND * 2, (size_t)(heard_room - first) * step);
        memcpy(turned + (size_t)(heard_room - first) * STEP_SOUND * 2, heard, (size_t)first * step);
        SDL_free(heard);
        heard = turned;
    }
    heard_steps = 0;
    return save_sound(wav, heard, steps * STEP_SOUND) ? steps * STEP_SOUND : -1;
}

/** @brief The door asks for how long a step takes: what the game does, and then drawing it, one after the other. False if it has closed. */
static bool door_measure(float *thinks, float *draws) {
    hear_step(); // it is not counted: when it is really played, the sound is mixed apart
    Uint64 start = SDL_GetTicksNS();
    bool on = silent_step();
    *thinks = (float)(SDL_GetTicksNS() - start) / 1e6f;
    *draws = gfx_frame_measure(behind());
    return on;
}

/** @brief One picture of the window, at its pace, while the door is open. */
static bool door_live(void) {
    if (by_steps) { // from where it was left
        frame_last = SDL_GetTicksNS();
        frame_clock = input.time;
        by_steps = false;
    }
    gfx_wait();
    input_clear();
    input_pending();
    if (!read_events()) {
        return false;
    }
    run_frame(options);
    step_count = (int)(input.time * 60);
    return !game_quit && !gfx_lost();
}

/** @brief Somebody from outside gives the orders. */
static bool run_door(void) {
    heard_room = KEPT_STEPS;
    heard = options->shown ? NULL : SDL_calloc((size_t)heard_room * STEP_SOUND * 2, sizeof *heard);
    input.mouse = (Vec2){-999, -999};
    input.using_keys = !options->shown; // as with --shot: what is selected is seen
    door_run(&(DoorHost){fixed_step, door_live, door_shot, door_sound, door_measure, options->shown});
    SDL_free(heard);
    heard = NULL;
    return true;
}

/** @brief Plays without a window, until the moment that was asked for. */
static bool run_shot(const Options *o) {
    int last = (int)(o->at * 60 + .5f);
    heard_room = SDL_max(last, 1); // all of it, however long it is
    heard = o->sound ? SDL_calloc((size_t)heard_room * STEP_SOUND * 2, sizeof *heard) : NULL;
    input.mouse = (Vec2){-999, -999};
    input.using_keys = true;
    bool ok = !o->sound || heard;
    for (int k = 0; k <= last && ok; k++) {
        ok = fixed_step();
    }
    ok = ok || game_quit; // to close is not to fail
    if (ok && o->shot) {
        ok = door_shot(o->shot);
    }
    if (ok && heard) {
        ok = door_sound(o->sound) >= 0;
    }
    SDL_free(heard);
    heard = NULL;
    return ok;
}

/** @brief Where the settings and the saved games go: on Windows, next to the program, so that the game can be taken anywhere whole. */
static const char *player_folder(const char *base) {
#ifdef SDL_PLATFORM_WINDOWS
    if (game_testing || player_folder_writes(base)) { // in Program Files, for example, it cannot
        return base;
    }
#endif
    const char *own = SDL_GetPrefPath(NULL, game->id); // ~/.local/share/ID/, or its equal in Windows
    return own ? own : base;
}

/** @brief Writes the result of the measurement to bench.txt, where the settings are. */
static void bench_save(const char *folder) {
    if (!bench_count) {
        return;
    }
    double sum = 0;
    for (int i = 0; i < bench_count; i++) {
        sum += bench_ms[i];
    }
    qsort(bench_ms, (size_t)bench_count, sizeof *bench_ms, floats_by_size);
    char path[1200], text[256];
    int w, h;
    SDL_GetWindowSizeInPixels(main_window, &w, &h);
    SDL_snprintf(path, sizeof path, "%sbench.txt", folder);
    int n = SDL_snprintf(text, sizeof text,
        "%dx%d%s: %.0f fps on average, %.0f in the worst 1%%, worst picture %.2f ms, %d vertices, %s\n", w, h,
        is_seen(options) ? "" : " without a window", bench_count * 1000 / sum,
        1000 / bench_ms[(int)(bench_count * .99)], bench_ms[bench_count - 1], gfx_vertices(),
        SDL_GetGPUDeviceDriver(gfx_device()));
    SDL_SaveFile(path, text, (size_t)n);
    SDL_Log("%s", text);
}

/** @brief The files of the game, the window and the graphics card. If something fails, it says so. */
static bool open_all(const Options *o) {
    if (!asset_ready()) {
        warn(SDL_MESSAGEBOX_ERROR, text_own(OWN_FILES_MISSING));
        return false;
    }
    if (!game->gfx.tall) { // a phone is held as the game is
        SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    }
    main_window = SDL_CreateWindow(game->name, o->w, o->h,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (is_seen(o) ? 0 : SDL_WINDOW_HIDDEN));
    if (!main_window || !gfx_init(main_window, &game->gfx)) {
        const char *why = SDL_GetError();
        warn(SDL_MESSAGEBOX_ERROR, why);
        return false;
    }
    SDL_SetWindowMinimumSize(main_window, game->gfx.tall ? LEAST_SIDE : 640, LEAST_SIDE);
#if !defined SDL_PLATFORM_ANDROID && !defined SDL_PLATFORM_IOS // there it is that of the package
    if (game->icon) {
        image_icon(main_window, game->icon);
    }
#endif
    return true;
}

int engine_run(const Game *g, int argc, char **argv) {
    argv = arguments_utf8(&argc, argv);
    Options o = read_options(argc, argv);
    game = g;
    options = &o;
    gfx_safe(o.unsafe[0], o.unsafe[1], o.unsafe[2], o.unsafe[3]);
    input_game(g);
    game_testing = o.shot || o.sound || o.bench > 0 || o.door;
    input_by_person = o.door && o.shown;
    if (o.door) {
        door_hears();
    }
    gfx_wait_letters(game_testing);
    SDL_SetAppMetadata(g->name, g->version, g->id);
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        warn(SDL_MESSAGEBOX_ERROR, SDL_GetError());
        return 1;
    }
    const char *base = SDL_GetBasePath();
    base = base ? base : "";
    if (!game_testing && !o.another && !is_only_copy(base, g->id, g->name)) {
        return 0; // the other one is already in front
    }
    SDL_srand(game_testing ? 7 : 0); // in tests, chance is always the same
    controls_setup(g->controls, g->control_count);
    if (o.live) {
        live_start(o.live); // before the texts, which come with the settings
    }
    const char *folder = player_folder(base);
    settings_load(folder);
    if (!open_all(&o)) {
        gfx_quit();
        SDL_Quit();
        return 1;
    }
    if (o.bench > 0) {
        gfx_set_vsync(false);
        settings.fps_limit = 0;
    } else {
        bool window = is_seen(&o);
        audio_init(&g->audio, window); // without one it is also worked out: what is seen can go with the music
        settings_apply();
        if (window) {
            window_apply();
        }
    }
#if defined SDL_PLATFORM_ANDROID || defined SDL_PLATFORM_IOS
    input.using_finger = true; // until something else is used
#endif
    if (g->start) {
        g->start();
    }
    bool ok = true;
    if (o.door) {
        ok = run_door();
    } else if (o.shot || o.sound) {
        ok = run_shot(&o);
    } else {
        run_window(&o);
        bench_save(folder);
    }
    if (g->stop) {
        g->stop();
    }
    audio_quit();
    gfx_quit();
    SDL_Quit();
    return ok ? 0 : 1;
}
