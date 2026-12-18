#ifndef TOMB_SOUND_WIN_H
#define TOMB_SOUND_WIN_H
#include "sound.h"
#include <stddef.h>
#include "../../platform/windows/wave_output.h"
#include "../../platform/windows/audio_stream.h"
TombSoundOutput *tomb_sound_output_open(TombSoundMixer *);
/* All mixer access while the output is open must pass through this lock. */
void tomb_sound_output_event(TombSoundOutput *,const TombSoundEvent *,int camera_wet,const double listener[3]);
void tomb_sound_output_frame(TombSoundOutput *,const TombSoundEvent *,size_t count,int flipped,int camera_wet,const double listener[3]);
void tomb_sound_output_spatial_frame(TombSoundOutput *,const TombSoundEvent *,size_t,int,int,const double listener[3],const double origin[3],int yaw);
void tomb_sound_output_reset(TombSoundOutput *);
#endif
