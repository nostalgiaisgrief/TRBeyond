#define WIN32_LEAN_AND_MEAN
#include "sound_win.h"

static void render_effects(void *context,int16_t *pcm,size_t frames,double gain){
    tomb_sound_mix_scaled(context,pcm,frames,gain);
}
static void clear_effects(void *context){tomb_sound_clear(context);}
TombSoundOutput *tomb_sound_output_open(TombSoundMixer *m){
    return audio_stream_open(m,render_effects,32767);
}
void tomb_sound_output_reset(TombSoundOutput *o){audio_stream_reset(o,clear_effects);}
void tomb_sound_output_event(TombSoundOutput *o,const TombSoundEvent *event,int wet,const double listener[3]) {
    if(!o)return;
    TombSoundMixer *m=audio_stream_lock(o);
    tomb_sound_event(m,event,wet,listener);
    audio_stream_unlock(o);
}
void tomb_sound_output_frame(TombSoundOutput *o,const TombSoundEvent *events,size_t count,int flipped,int wet,const double listener[3]){
    if(!o)return;
    TombSoundMixer *m=audio_stream_lock(o);
    tomb_sound_frame(m,events,count,flipped,wet,listener);
    audio_stream_unlock(o);
}
void tomb_sound_output_spatial_frame(TombSoundOutput *o,const TombSoundEvent *events,size_t count,int flipped,int wet,const double listener[3],const double origin[3],int yaw){
    if(!o)return;
    TombSoundMixer *m=audio_stream_lock(o);
    tomb_sound_listener(m,origin,yaw);
    tomb_sound_frame(m,events,count,flipped,wet,listener);
    audio_stream_unlock(o);
}
