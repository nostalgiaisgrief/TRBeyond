#ifndef BEYOND_AUDIO_STREAM_H
#define BEYOND_AUDIO_STREAM_H
#include "../../shared/audio/pcm.h"

typedef struct TombSoundOutput TombSoundOutput;
typedef struct TombSoundOutputStats { unsigned blocks,starvations,played_samples; } TombSoundOutputStats;

typedef void (*AudioRender)(void *context,int16_t *pcm,size_t frames,double gain);
TombSoundOutput *audio_stream_open(void *context,AudioRender render,int gain);
/* Access to the borrowed mixer must remain under the stream lock. */
void *audio_stream_lock(TombSoundOutput *);
void audio_stream_unlock(TombSoundOutput *);
void audio_stream_reset(TombSoundOutput *,void (*clear)(void *));
TombSoundOutput *music_stream_open(TombMusic *music,int gain);
/* Replacement borrows PCM until the next replacement or close. */
void tomb_sound_output_track(TombSoundOutput *,const TombSoundSample *,int loop,int gain,int volume);
unsigned tomb_sound_output_track_samples(TombSoundOutput *);
void tomb_sound_output_gain(TombSoundOutput *,int);
void tomb_sound_output_unity(TombSoundOutput *,int);
void tomb_sound_output_volume(TombSoundOutput *,int);
int tomb_sound_output_update(TombSoundOutput *,int paused);
TombSoundOutputStats tomb_sound_output_stats(TombSoundOutput *);
void tomb_sound_output_close(TombSoundOutput *);
#endif
