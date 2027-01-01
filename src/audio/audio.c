/**
 * @file audio.c
 * @brief Where all that is heard comes together, and the effects.
 */
#include "audio/audio.h"
#include "audio/inside.h"
#include "platform/asset.h"
#include <string.h>

/** How many effects can sound at once. */
#define MAX_VOICES 24
/** How many recordings an effect can have. */
#define MAX_TAKES 4
/** Least seconds between two of the same effect. */
#define TOO_SOON_S .04f
/** Seconds that it takes to forget that an effect has been played many times in a row. */
#define COOL_S .4f
/** The most moments that are worked out at once. */
#define BLOCK 512

/** @brief A loaded sound, in stereo at 48 kHz. */
typedef struct {
    float *samples; ///< left, right, left, right...
    int count; ///< how many, counting both ears as one
} Clip;

/** @brief An effect being played. */
typedef struct {
    Clip *clip; ///< what is playing; NULL if free
    double position; ///< which sample it is on
    float step; ///< how far it moves each time: this sets the pitch
    float volume; ///< volume
} Voice;

SDL_AudioStream *audio_output;
static const AudioSetup *setup; ///< what the game has
static Clip clips[MAX_SOUNDS][MAX_TAKES]; ///< the effects, already in memory
static Voice voices[MAX_VOICES]; ///< what is sounding now
static float effects_volume = .8f; ///< what the player has chosen, from 0 to 1
static float music_volume = .5f; ///< the same, for the music
static float music_lowered = 1; ///< see music_lower(): 1 is not lowered
static float music_now = -1; ///< how loud the music is at this moment: it goes to its place little by little
static float effects_level = 1; ///< see sound_level()
static float hall = .3f; ///< see music_hall()
static bool effects_loaded; ///< the effects are there: until then, nothing sounds
static bool by_hand; ///< nobody listens: it is only worked out in audio_render()
static Uint64 rendered; ///< frames that have been worked out: when nobody listens, this is the clock

/** @brief From here to audio_release(), nothing changes meanwhile. */
void audio_hold(void) {
    if (audio_output) {
        SDL_LockAudioStream(audio_output);
    }
}

/** @brief See audio_hold(). */
void audio_release(void) {
    if (audio_output) {
        SDL_UnlockAudioStream(audio_output);
    }
}

/** @brief Adds the effects. */
static void render_effects(float *out, int frames) {
    for (int k = 0; k < MAX_VOICES; k++) {
        Voice *voice = &voices[k];
        for (int i = 0; voice->clip && i < frames; i++) {
            int sample = (int)voice->position;
            if (sample + 1 >= voice->clip->count) {
                voice->clip = NULL;
                break;
            }
            float between = (float)(voice->position - sample);
            const float *s = &voice->clip->samples[sample * 2];
            for (int ear = 0; ear < 2; ear++) {
                out[i * 2 + ear] += (s[ear] * (1 - between) + s[ear + 2] * between) * voice->volume * effects_volume;
            }
            voice->position += voice->step;
        }
    }
}

/** @brief The next moments of all that is heard. */
void audio_render(float *out, int frames) {
    // the songs go on by slices: what is left over of one is for the next time
    static float ready[2 * BLOCK]; ///< recordings and instruments, already together
    static int at = BLOCK;
    memset(out, 0, (size_t)frames * 2 * sizeof *out);
    rendered += (Uint64)frames;
    render_effects(out, frames);
    for (int i = 0; i < frames; i++) {
        if (at == BLOCK) {
            static float both[4 * BLOCK]; ///< first the recordings, and then the instruments
            memset(both, 0, sizeof both);
            songs_render(both, BLOCK);
            if (setup->instrument_count) { // the echo is only for them
                hall_render(both + 2 * BLOCK, both, BLOCK, hall);
            }
            for (int k = 0; k < 2 * BLOCK; k++) {
                ready[k] = both[k] + both[k + 2 * BLOCK];
            }
            at = 0;
        }
        float to = music_volume * music_lowered;
        music_now = music_now < 0 ? to : music_now + (to - music_now) * .0004f;
        for (int ear = 0; ear < 2; ear++) {
            float x = out[i * 2 + ear] + ready[at * 2 + ear] * music_now;
            out[i * 2 + ear] = x / (1 + SDL_fabsf(x) * .25f); // when there is too much, it bends and does not break
        }
        at++;
    }
}

/** @brief SDL asks for more, from its own thread. */
static void SDLCALL fill(void *unused, SDL_AudioStream *stream, int need, int total) {
    float mixed[2 * BLOCK];
    (void)unused, (void)total;
    while (need > 0) {
        int frames = SDL_min((need + 7) / 8, BLOCK);
        audio_render(mixed, frames);
        SDL_PutAudioStreamData(stream, mixed, frames * 8);
        need -= frames * 8;
    }
}

/** @brief Loads an effect. */
static Clip load_effect(const char *path) {
    const SDL_AudioSpec WANT = {SDL_AUDIO_F32, 2, RATE};
    SDL_AudioSpec is;
    Uint8 *raw, *out;
    Uint32 bytes;
    int made;
    Clip clip = {0};
    size_t size = 0;
    void *file = asset_load(path, &size);
    if (!file || !SDL_LoadWAV_IO(SDL_IOFromConstMem(file, size), true, &is, &raw, &bytes)) {
        SDL_Log("No sound %s: %s", path, SDL_GetError());
        SDL_free(file);
        return clip;
    }
    SDL_free(file);
    if (SDL_ConvertAudioSamples(&is, raw, (int)bytes, &WANT, &out, &made)) {
        clip = (Clip){(float *)out, made / 8};
    }
    SDL_free(raw);
    return clip;
}

/** @brief Reads the instruments and the songs, in a thread apart, so that the game opens at once. */
static int SDLCALL load_music(void *unused) {
    (void)unused;
    for (int i = 0; i < SDL_min(setup->instrument_count, MAX_INSTRUMENTS); i++) {
        instrument_load(i, setup->instruments[i].name);
    }
    songs_load();
    return 0;
}

static SDL_Thread *loading; ///< the thread that reads the music

/** @brief The file of one of the recordings of an effect. */
static void effect_path(char *path, size_t room, const SoundFile *file, int take) {
    char number[8] = "";
    if (file->takes) {
        SDL_snprintf(number, sizeof number, "%d", take + 1);
    }
    SDL_snprintf(path, room, "sfx/%s%s.wav", file->name, number);
}

/** @brief A file has changed. If the new one cannot be read, the one that there was goes on. */
void audio_reload(const char *name) {
    if (!setup || song_reload(name)) {
        return;
    }
    for (int i = 0; i < SDL_min(setup->sound_count, MAX_SOUNDS); i++) {
        for (int k = 0; k < SDL_clamp(setup->sounds[i].takes, 1, MAX_TAKES); k++) {
            char path[120];
            effect_path(path, sizeof path, &setup->sounds[i], k);
            Clip fresh = strcmp(path, name) ? (Clip){0} : load_effect(path), old = clips[i][k];
            if (!fresh.samples) {
                continue;
            }
            audio_hold();
            for (int v = 0; v < MAX_VOICES; v++) {
                voices[v].clip = voices[v].clip == &clips[i][k] ? NULL : voices[v].clip;
            }
            clips[i][k] = fresh;
            audio_release();
            SDL_free(old.samples);
        }
    }
}

/** @brief Loads all that is heard. */
void audio_init(const AudioSetup *with, bool heard) {
    setup = with;
    by_hand = !heard;
    songs_setup(with);
    if (heard && !SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        return;
    }
    for (int i = 0; i < SDL_min(setup->sound_count, MAX_SOUNDS); i++) {
        const SoundFile *file = &setup->sounds[i];
        for (int k = 0; k < SDL_clamp(file->takes, 1, MAX_TAKES); k++) {
            char path[120];
            effect_path(path, sizeof path, file, k);
            clips[i][k] = load_effect(path);
        }
    }
    effects_loaded = true;
    if (by_hand) {
        load_music(NULL); // in a test, everything is there from the first moment
    } else {
        audio_plugged();
    }
}

/** @brief There is something to be heard through: at the start or, if there was nothing then, when it is plugged in. */
void audio_plugged(void) {
    if (audio_output || !effects_loaded || by_hand) {
        return; // it already sounds: SDL goes on by itself to whatever is the usual output
    }
    const SDL_AudioSpec WANT = {SDL_AUDIO_F32, 2, RATE};
    audio_output = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &WANT, fill, NULL);
    if (audio_output) {
        SDL_ResumeAudioStreamDevice(audio_output);
        loading = SDL_CreateThread(load_music, "music", NULL);
    }
}

/** @brief Stops everything, and gives its memory back. */
void audio_quit(void) {
    SDL_WaitThread(loading, NULL);
    loading = NULL;
    SDL_DestroyAudioStream(audio_output);
    audio_output = NULL;
    effects_loaded = false;
    songs_quit();
    instruments_quit();
    for (int i = 0; i < MAX_SOUNDS; i++) {
        for (int k = 0; k < MAX_TAKES; k++) {
            SDL_free(clips[i][k].samples);
            clips[i][k] = (Clip){0};
        }
    }
    memset(voices, 0, sizeof voices);
}

/** @brief Changes the volumes. */
void audio_volume(float effects, float music) {
    effects_volume = effects;
    music_volume = music * 1.1f;
}

/** @brief Turns the music down. */
void music_lower(bool on) {
    music_lowered = on ? .3f : 1;
}

/** @brief How big the place sounds. */
void music_hall(float amount) {
    hall = SDL_clamp(amount, 0, 1);
}

/** @brief How loud the effects that come next are. */
void sound_level(float level) {
    effects_level = SDL_clamp(level, 0, 1);
}

/** @brief Plays an effect. If there is no room, the oldest one goes. */
void sound_play(Sound sound, float volume, float pitch) {
    static Uint64 seed = 1; // its own, so that the games always come out the same with the same seed
    static int last_take[MAX_SOUNDS];
    if (!setup || sound < 0 || sound >= SDL_min(setup->sound_count, MAX_SOUNDS)) {
        return; // this game has none for this
    }
    const SoundFile *file = &setup->sounds[sound];
    int takes = SDL_clamp(file->takes, 1, MAX_TAKES);
    volume *= effects_level;
    if (takes > 1) { // never the same one twice in a row
        last_take[sound] = (last_take[sound] + 1 + SDL_rand_r(&seed, takes - 1)) % takes;
    }
    Clip *clip = &clips[sound][last_take[sound]];
    if ((!audio_output && !by_hand) || !clip->samples || effects_volume <= 0 || volume <= 0) {
        return;
    }
    if (file->vary > 0) { // a thing never sounds quite the same
        pitch *= 1 + file->vary * (SDL_randf_r(&seed) - .5f);
    }
    // the same thing many times in a row: never on top of itself, and quieter each time
    static Uint64 last_time[MAX_SOUNDS];
    static float repeats[MAX_SOUNDS];
    // in a test, time is that of the game and not that of the wall: the same steps have to be heard the same
    Uint64 now = 1 + (by_hand ? rendered * 1000 / 48000 : SDL_GetTicks());
    float gone = (float)(now - last_time[sound]) / 1000;
    if (last_time[sound] && gone < TOO_SOON_S && !by_hand) {
        return;
    }
    repeats[sound] = last_time[sound] ? repeats[sound] * SDL_expf(-gone / COOL_S) : 0;
    volume /= 1 + repeats[sound] * .2f;
    repeats[sound]++;
    last_time[sound] = now;
    audio_hold();
    if (file->tuned) {
        pitch *= songs_key();
    }
    int place = 0;
    double oldest = -1;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (!voices[i].clip) {
            place = i;
            break;
        }
        if (voices[i].position > oldest) {
            oldest = voices[i].position;
            place = i;
        }
    }
    voices[place] = (Voice){clip, 0, pitch, volume};
    audio_release();
}

/** @brief A note that goes with the music that is playing. */
float sound_note(int step) {
    static const float SCALE[5] = {1, 1.125f, 1.3333f, 1.5f, 1.6667f};
    step = SDL_abs(step);
    return SCALE[step % 5] * (step / 5 % 2 ? 2 : 1);
}

/** @brief Plays a note with an instrument. */
void note_play(Instrument instrument, int note, float volume, float seconds) {
    if (!setup || instrument < 0 || instrument >= setup->instrument_count) {
        return;
    }
    audio_hold();
    note_start(&(NoteAsked){instrument, note, SDL_clamp(volume, 0, 1), -1, 0, (int)(seconds * RATE)});
    audio_release();
}
