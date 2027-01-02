/**
 * @file audio.c
 * @brief Where all that is heard comes together, and the effects.
 */
#include "audio/audio.h"
#include "audio/inside.h"
#include "platform/asset.h"
#include <math.h>
#include <string.h>

/** How many effects can sound at once. */
#define MAX_VOICES 24
/** How many recordings an effect can have. */
#define MAX_TAKES 4
/** Least seconds between two of the same effect. */
#define TOO_SOON_S .04f
/** Seconds that it takes to forget that an effect has been played many times in a row. */
#define COOL_S .4f
/** What a sound that lasts takes to join its end with its beginning, in moments. */
#define JOIN 960
/** Seconds without being asked for until a sound that lasts starts to go. */
#define FORGOTTEN_S .12f
/** How far to a side a sound can go: with 1, the other ear hears nothing, which is tiring with headphones. */
#define MOST_SIDE .85f
/** How near a sound has to be to be heard whole, of all that is heard. */
#define NEAR_PART .12f
/** The most moments that are worked out at once. */
#define BLOCK 512

/** The longest note that can be asked for, in seconds. */
#define LONGEST_NOTE_S 600.f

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
    bool placed; ///< it is somewhere: if not, it is heard the same on both sides
    float x; ///< where
    float y; ///< the same, downwards
    bool stays; ///< it lasts: see sound_stay()
    int which; ///< its number, if it does
    Uint64 asked; ///< when it was last asked for, in milliseconds
    float left; ///< how loud it is now on each side: it goes to its place little by little
    float right; ///< the same
    bool started; ///< the two of before are already good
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
static float ears_x = 640; ///< see sound_ears()
static float ears_y = 360; ///< the same, downwards
static float ears_reach = 1400; ///< how far they hear
static bool mono; ///< see audio_mono()
static bool effects_loaded; ///< the effects are there: until then, nothing sounds
static bool by_hand; ///< nobody listens: it is only worked out in audio_render()
static Uint64 rendered; ///< frames that have been worked out: when nobody listens, this is the clock

/** @brief Are all of them numbers? One that is not would get into the echo, and nothing would be heard any more. */
static bool all_real(float a, float b, float c, float d) {
    return isfinite(a) && isfinite(b) && isfinite(c) && isfinite(d);
}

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

/** @brief What time it is, in milliseconds. In a test it is that of the game and not that of the wall: the same steps have to be heard the same. */
static Uint64 now_ms(void) {
    return 1 + (by_hand ? rendered * 1000 / RATE : SDL_GetTicks());
}

/** @brief How loud a voice has to be on each side. */
static void loud_of(const Voice *v, float *left, float *right) {
    float loud = v->volume * effects_volume;
    *left = *right = loud;
    if (!v->placed) {
        return;
    }
    float x = v->x - ears_x, y = v->y - ears_y, far = SDL_sqrtf(x * x + y * y) / ears_reach,
          near_ = SDL_clamp(1 - (far - NEAR_PART) / (1 - NEAR_PART), 0, 1),
          side = SDL_clamp(x / (ears_reach * .5f), -1, 1) * MOST_SIDE;
    loud *= near_ * near_;
    // as strong on a side as in the middle, where each ear has what it always had
    *left = loud * SDL_cosf((side + 1) * .785398f) * 1.414214f;
    *right = loud * SDL_sinf((side + 1) * .785398f) * 1.414214f;
}

/** @brief A moment of a recording, between two of its numbers. */
static void moment_of(const Clip *clip, double position, float out[2]) {
    int sample = (int)position;
    float between = (float)(position - sample);
    const float *s = &clip->samples[sample * 2];
    out[0] = s[0] * (1 - between) + s[2] * between;
    out[1] = s[1] * (1 - between) + s[3] * between;
}

/** @brief The next moment of a voice. False if it is over. */
static bool next_of(Voice *v, float out[2]) {
    const Clip *clip = v->clip;
    int last = clip->count - 1, join = SDL_min(JOIN, last / 2), turn = last - join;
    if (v->stays && v->position >= turn) { // its end is over its beginning, one going and the other coming
        v->position -= turn * SDL_floor(v->position / turn);
    }
    if (v->position >= last) {
        return false;
    }
    moment_of(clip, v->position, out);
    if (v->stays && v->position < join) {
        float end[2], comes = (float)(v->position / join);
        moment_of(clip, v->position + turn, end);
        out[0] = out[0] * comes + end[0] * (1 - comes);
        out[1] = out[1] * comes + end[1] * (1 - comes);
    }
    v->position += v->step;
    return true;
}

/** @brief Adds the effects. */
static void render_effects(float *out, int frames) {
    Uint64 now = now_ms();
    for (int k = 0; k < MAX_VOICES; k++) {
        Voice *v = &voices[k];
        if (!v->clip) {
            continue;
        }
        float left, right;
        bool forgotten = v->stays && (float)(now - v->asked) / 1000 > FORGOTTEN_S;
        loud_of(v, &left, &right);
        left = forgotten ? 0 : left;
        right = forgotten ? 0 : right;
        if (!v->started) { // what starts, starts at its place; but what lasts comes in softly
            v->left = v->stays ? 0 : left;
            v->right = v->stays ? 0 : right;
            v->started = true;
        }
        for (int i = 0; i < frames; i++) {
            float s[2];
            if (!next_of(v, s)) {
                v->clip = NULL;
                break;
            }
            v->left += (left - v->left) * .002f;
            v->right += (right - v->right) * .002f;
            if (v->placed) { // towards a side, each ear hears more of both
                float middle = (s[0] + s[1]) / 2, part = SDL_fabsf(v->left - v->right) / (v->left + v->right + 1e-6f);
                s[0] += (middle - s[0]) * part;
                s[1] += (middle - s[1]) * part;
            }
            out[i * 2] += s[0] * v->left;
            out[i * 2 + 1] += s[1] * v->right;
        }
        if (forgotten && v->left + v->right < .0005f) {
            v->clip = NULL;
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
    for (int i = 0; mono && i < frames; i++) {
        out[i * 2] = out[i * 2 + 1] = (out[i * 2] + out[i * 2 + 1]) / 2;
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

/** @brief Is it a number of moments a second that a recording can have? One that says a single one would be made enormous. */
bool rate_is_good(int rate) {
    return rate >= 4000 && rate <= 384000;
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
    if (rate_is_good(is.freq) && SDL_ConvertAudioSamples(&is, raw, (int)bytes, &WANT, &out, &made)) {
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
    hall_forget();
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
    if (!all_real(effects, music, 0, 0)) {
        return;
    }
    audio_hold();
    effects_volume = effects;
    music_volume = music * 1.1f;
    audio_release();
}

/** @brief Turns the music down. */
void music_lower(bool on) {
    audio_hold();
    music_lowered = on ? .3f : 1;
    audio_release();
}

/** @brief How big the place sounds. */
void music_hall(float amount) {
    if (!isfinite(amount)) {
        return;
    }
    audio_hold();
    hall = SDL_clamp(amount, 0, 1);
    audio_release();
}

/** @brief How loud the effects that come next are. */
void sound_level(float level) {
    effects_level = isfinite(level) ? SDL_clamp(level, 0, 1) : effects_level;
}

/** @brief The same in both ears. */
void audio_mono(bool on) {
    audio_hold();
    mono = on;
    audio_release();
}

/** @brief From where it is heard. */
void sound_ears(float x, float y, float reach) {
    if (!all_real(x, y, reach, 0)) {
        return;
    }
    audio_hold();
    ears_x = x;
    ears_y = y;
    ears_reach = SDL_max(reach, 1);
    audio_release();
}

/** @brief A place for another voice. If there is none, the oldest one goes; but not one that lasts, while there is another. */
static Voice *free_voice(void) {
    Voice *oldest = NULL;
    for (int i = 0; i < MAX_VOICES; i++) {
        Voice *v = &voices[i];
        if (!v->clip) {
            return v;
        }
        if (!oldest || (oldest->stays && !v->stays) || (oldest->stays == v->stays && v->position > oldest->position)) {
            oldest = v;
        }
    }
    return oldest;
}

/** @brief Is there an effect with this number, and somebody to hear it? */
static bool can_sound(Sound sound, float volume) {
    return setup && sound >= 0 && sound < SDL_min(setup->sound_count, MAX_SOUNDS) && (audio_output || by_hand) &&
           effects_volume > 0 && volume > 0;
}

/** @brief Plays an effect, as the voice says it has to be. */
static void play(Sound sound, Voice how) {
    static Uint64 seed = 1; // its own, so that the games always come out the same with the same seed
    static int last_take[MAX_SOUNDS];
    how.volume *= effects_level;
    how.step = SDL_clamp(how.step, .01f, 16);
    if (!all_real(how.volume, how.step, how.x, how.y) || !can_sound(sound, how.volume)) {
        return; // this game has none for this
    }
    const SoundFile *file = &setup->sounds[sound];
    int takes = SDL_clamp(file->takes, 1, MAX_TAKES);
    if (takes > 1) { // never the same one twice in a row
        last_take[sound] = (last_take[sound] + 1 + SDL_rand_r(&seed, takes - 1)) % takes;
    }
    how.clip = &clips[sound][last_take[sound]];
    if (!how.clip->samples) {
        return;
    }
    if (file->vary > 0) { // a thing never sounds quite the same
        how.step *= 1 + file->vary * (SDL_randf_r(&seed) - .5f);
    }
    // the same thing many times in a row: never on top of itself, and quieter each time
    static Uint64 last_time[MAX_SOUNDS];
    static float repeats[MAX_SOUNDS];
    Uint64 now = now_ms();
    float gone = (float)(now - last_time[sound]) / 1000;
    if (last_time[sound] && gone < TOO_SOON_S && !by_hand) {
        return;
    }
    repeats[sound] = last_time[sound] ? repeats[sound] * SDL_expf(-gone / COOL_S) : 0;
    how.volume /= 1 + repeats[sound] * .2f;
    repeats[sound]++;
    last_time[sound] = now;
    audio_hold();
    if (file->tuned) {
        how.step *= songs_key();
    }
    *free_voice() = how;
    audio_release();
}

/** @brief Plays an effect. */
void sound_play(Sound sound, float volume, float pitch) {
    play(sound, (Voice){.step = pitch, .volume = volume});
}

/** @brief Plays an effect in a place. */
void sound_play_at(Sound sound, float x, float y, float volume, float pitch) {
    play(sound, (Voice){.step = pitch, .volume = volume, .placed = true, .x = x, .y = y});
}

/** @brief A sound that goes on while it is asked for. */
void sound_stay(Sound sound, int which, float x, float y, float volume, float pitch) {
    if (!all_real(volume, pitch, x, y) || !can_sound(sound, volume) || clips[sound][0].count < 100) {
        return;
    }
    audio_hold();
    Voice *mine = NULL;
    for (int i = 0; i < MAX_VOICES && !mine; i++) {
        Voice *v = &voices[i];
        mine = v->clip == &clips[sound][0] && v->stays && v->which == which ? v : NULL;
    }
    if (!mine) {
        mine = free_voice();
        *mine = (Voice){.clip = &clips[sound][0], .stays = true, .which = which, .placed = true};
    }
    mine->x = x;
    mine->y = y;
    mine->volume = volume * effects_level;
    mine->step = SDL_clamp(pitch, .05f, 8);
    mine->asked = now_ms();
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
    if (!setup || instrument < 0 || instrument >= setup->instrument_count || !all_real(volume, seconds, 0, 0)) {
        return;
    }
    audio_hold();
    note_start(&(NoteAsked){
        instrument, note, SDL_clamp(volume, 0, 1), -1, 0, (int)(SDL_clamp(seconds, 0, LONGEST_NOTE_S) * RATE)});
    audio_release();
}
