#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

typedef enum {
    SFX_MOVE = 0,
    SFX_SELECT,
    SFX_BACK,
    SFX_DENY,
    SFX_BREACH_OK,
    SFX_BREACH_FAIL,
    SFX_SCAN,
    SFX_SLASH,
    SFX_CRIT,
    SFX_KNOCKOUT,
    SFX_DISMEMBER,
    SFX_COUNT
} SfxId;

void AudioInitLazy(void);
void AudioShutdown(void);
void AudioPlay(SfxId id, bool enabled);

#endif /* AUDIO_H */
