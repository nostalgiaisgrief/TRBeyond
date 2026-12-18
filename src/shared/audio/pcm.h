#ifndef BEYOND_PCM_H
#define BEYOND_PCM_H
#include <stddef.h>
#include <stdint.h>

#define TOMB_SOUND_RATE 44100
typedef struct TombSoundSample { const unsigned char *pcm; size_t frames; unsigned rate,bits,channels; } TombSoundSample;
int tomb_sound_sample(TombSoundSample *,const unsigned char *,size_t);

/* Playback position belongs to the game session and survives device changes. */
typedef struct TombMusic {
    TombSoundSample sample;
    double position;
    int active,loop;
} TombMusic;
void pcm_render_music(TombMusic *,int16_t *stereo,size_t frames,double gain);
void pcm_accumulate(const TombSoundSample *,double position,const int gains[2],double sum[2]);
#endif
