#include "game.h"

#define AUDIO_FREQ     44100
#define AUDIO_SAMPLES  1024
#define MAX_SOUNDS     8

typedef struct {
    float freq;
    float end_freq;
    float duration;
    float elapsed;
    int active;
    int waveform; /* 0=sine, 1=square, 2=saw */
    float volume;
} ActiveSound;

static ActiveSound sounds[MAX_SOUNDS];
static SDL_AudioDeviceID audio_dev;

static float gen_wave(float freq, float t, int type) {
    float phase = fmodf(freq * t, 1.0f);
    switch (type) {
    case 0: return sinf(6.2832f * freq * t);
    case 1: return phase < 0.5f ? 1.0f : -1.0f;
    case 2: return 2.0f * phase - 1.0f;
    default: return sinf(6.2832f * freq * t);
    }
}

static float envelope(float t, float dur) {
    float attack = 0.01f;
    float decay = dur * 0.3f;
    if (t < attack) return t / attack;
    if (t < attack + decay) return 1.0f;
    float rem = dur - t;
    return rem / (dur - attack - decay);
}

static void audio_cb(void *udata, Uint8 *stream, int len) {
    (void)udata;
    float *buf = (float *)stream;
    int samples = len / sizeof(float);

    for (int i = 0; i < samples; i++) {
        float s = 0.0f;
        int active_count = 0;
        for (int j = 0; j < MAX_SOUNDS; j++) {
            if (!sounds[j].active) continue;
            active_count++;
            float t = sounds[j].elapsed;
            float freq = lerpf(sounds[j].freq, sounds[j].end_freq, t / sounds[j].duration);
            float env = envelope(t, sounds[j].duration);
            s += env * gen_wave(freq, t, sounds[j].waveform) * sounds[j].volume;
            sounds[j].elapsed += 1.0f / AUDIO_FREQ;
            if (sounds[j].elapsed >= sounds[j].duration)
                sounds[j].active = 0;
        }
        buf[i] = s * 0.25f;
    }
}

void audio_init(void) {
    SDL_AudioSpec want, have;
    memset(&want, 0, sizeof(want));
    want.freq = AUDIO_FREQ;
    want.format = AUDIO_F32;
    want.channels = 1;
    want.samples = AUDIO_SAMPLES;
    want.callback = audio_cb;

    audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (audio_dev) SDL_PauseAudioDevice(audio_dev, 0);
}

static void queue_sound(float freq, float end_freq, float dur, int wave, float vol) {
    for (int i = 0; i < MAX_SOUNDS; i++) {
        if (!sounds[i].active) {
            sounds[i].freq = freq;
            sounds[i].end_freq = end_freq;
            sounds[i].duration = dur;
            sounds[i].elapsed = 0;
            sounds[i].active = 1;
            sounds[i].waveform = wave;
            sounds[i].volume = vol;
            return;
        }
    }
}

void audio_play(SoundType t) {
    switch (t) {
    case SND_JUMP:
        queue_sound(300, 600, 0.12f, 0, 0.5f);
        break;
    case SND_COLLECT:
        queue_sound(880, 880, 0.10f, 0, 0.4f);
        queue_sound(1320, 1320, 0.10f, 0, 0.3f);
        break;
    case SND_DIE:
        queue_sound(440, 80, 0.4f, 2, 0.5f);
        break;
    case SND_STOMP:
        queue_sound(200, 80, 0.08f, 1, 0.4f);
        break;
    case SND_WIN:
        queue_sound(523, 523, 0.15f, 0, 0.4f);
        queue_sound(659, 659, 0.15f, 0, 0.4f);
        queue_sound(784, 784, 0.15f, 0, 0.4f);
        queue_sound(1047, 1047, 0.3f, 0, 0.5f);
        break;
    }
}

void audio_update(void) {
    /* Sounds are updated in the audio callback; this is a no-op */
}

void audio_quit(void) {
    if (audio_dev) SDL_CloseAudioDevice(audio_dev);
}
