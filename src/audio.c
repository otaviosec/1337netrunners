#include "audio.h"
#include "raylib.h"
#include <math.h>
#include <stdlib.h>

static bool  s_tried_init = false;
static bool  s_ready      = false;
static Sound s_sfx[SFX_COUNT];

static Sound make_tone(float freq_start, float freq_end, float duration_sec, float vol, int mode) {
    const int sample_rate = 22050;
    int frame_count = (int)(duration_sec * (float)sample_rate);
    if (frame_count < 64) frame_count = 64;

    short *samples = (short *)malloc((size_t)frame_count * sizeof(short));
    if (!samples) return (Sound){0};

    float phase = 0.0f;
    unsigned int noise = 0x91827364u;
    for (int i = 0; i < frame_count; i++) {
        float t = (float)i / (float)frame_count;
        float freq = freq_start + (freq_end - freq_start) * t;
        phase += 2.0f * 3.14159265f * freq / (float)sample_rate;
        float wave = 0.0f;
        if (mode == 0) {
            wave = sinf(phase);
        } else if (mode == 1) {
            wave = sinf(phase) >= 0.0f ? 1.0f : -1.0f;
        } else {
            /* Crunchy metallic slash / dismember impact */
            noise = noise * 1664525u + 1013904223u;
            float n = ((float)((noise >> 16) & 0x7FFF) / 16384.0f) - 1.0f;
            wave = 0.55f * (sinf(phase) >= 0.0f ? 1.0f : -1.0f) + 0.45f * n;
        }
        float env = (t < 0.06f) ? (t / 0.06f) : (1.0f - (t - 0.06f) / 0.94f);
        if (env < 0.0f) env = 0.0f;
        samples[i] = (short)(wave * env * vol * 32767.0f);
    }

    Wave w = {
        .frameCount = (unsigned int)frame_count,
        .sampleRate = (unsigned int)sample_rate,
        .sampleSize = 16,
        .channels   = 1,
        .data       = samples
    };

    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

void AudioInitLazy(void) {
    if (s_tried_init) return;
    s_tried_init = true;

    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        s_ready = false;
        return;
    }

    s_sfx[SFX_MOVE]        = make_tone(520.0f,  620.0f, 0.030f, 0.13f, 1);
    s_sfx[SFX_SELECT]      = make_tone(440.0f,  880.0f, 0.070f, 0.16f, 0);
    s_sfx[SFX_BACK]        = make_tone(380.0f,  220.0f, 0.065f, 0.15f, 0);
    s_sfx[SFX_DENY]        = make_tone(180.0f,  120.0f, 0.110f, 0.20f, 1);
    s_sfx[SFX_BREACH_OK]   = make_tone(523.0f, 1046.0f, 0.180f, 0.20f, 0);
    s_sfx[SFX_BREACH_FAIL] = make_tone(240.0f,   95.0f, 0.220f, 0.20f, 1);
    s_sfx[SFX_SCAN]        = make_tone(780.0f, 1180.0f, 0.090f, 0.15f, 0);
    s_sfx[SFX_SLASH]       = make_tone(920.0f,  210.0f, 0.110f, 0.22f, 2);
    s_sfx[SFX_CRIT]        = make_tone(660.0f, 1480.0f, 0.130f, 0.22f, 1);
    s_sfx[SFX_KNOCKOUT]    = make_tone(190.0f,   65.0f, 0.160f, 0.26f, 0);
    s_sfx[SFX_DISMEMBER]   = make_tone(420.0f,   85.0f, 0.210f, 0.26f, 2);

    s_ready = true;
}

void AudioShutdown(void) {
    if (!s_ready) return;
    for (int i = 0; i < SFX_COUNT; i++) {
        if (s_sfx[i].frameCount > 0) UnloadSound(s_sfx[i]);
    }
    CloseAudioDevice();
    s_ready = false;
}

void AudioPlay(SfxId id, bool enabled) {
    if (!enabled) return;
    if (!s_tried_init) AudioInitLazy();
    if (!s_ready) return;
    if (id < 0 || id >= SFX_COUNT) return;
    if (s_sfx[id].frameCount > 0) PlaySound(s_sfx[id]);
}
