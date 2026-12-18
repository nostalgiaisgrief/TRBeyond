#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <avrt.h>
#include <stdlib.h>
#include <string.h>
#include "wave_output.h"
#include "audio_stream.h"
#define BLOCKS 3
#define FRAMES 1024
struct TombSoundOutput {
    HWAVEOUT device; void *context; AudioRender render;
    WAVEHDR header[BLOCKS]; int16_t pcm[BLOCKS][FRAMES*2];
    CRITICAL_SECTION lock; HANDLE ready,stop,thread;
    int paused,failed,primed,volume,gain,unity;unsigned prepared;
    TombSoundOutputStats stats;
    uint64_t track_start;
};
static DWORD WINAPI pump(void *user) {
    TombSoundOutput *o=user;HANDLE events[2]={o->stop,o->ready};
    DWORD task=0;HANDLE scheduling=AvSetMmThreadCharacteristicsW(L"Audio",&task);
    while(WaitForMultipleObjects(2,events,FALSE,INFINITE)==WAIT_OBJECT_0+1) {
        EnterCriticalSection(&o->lock);
        if(!o->paused && !o->failed) {
            unsigned queued=0;for(int i=0;i<BLOCKS;i++)if(o->header[i].dwFlags&WHDR_INQUEUE)queued++;
            if(o->primed && !queued)o->stats.starvations++;
            for(int i=0;i<BLOCKS;i++)if(!(o->header[i].dwFlags&WHDR_INQUEUE)) {
                o->render(o->context,o->pcm[i],FRAMES,o->unity?1:.65);
                for(int s=0;s<FRAMES*2;s++)o->pcm[i][s]=(int16_t)((int64_t)o->pcm[i][s]*o->volume*o->gain/(10*32767));
                if(waveOutWrite(o->device,o->header+i,sizeof(WAVEHDR))!=MMSYSERR_NOERROR){o->failed=1;break;}
                o->stats.blocks++;o->primed=1;
            }
        }
        LeaveCriticalSection(&o->lock);
    }
    if(scheduling)AvRevertMmThreadCharacteristics(scheduling);
    return 0;
}
static void render_music(void *context,int16_t *pcm,size_t frames,double gain){
    pcm_render_music(context,pcm,frames,gain);
}
TombSoundOutput *music_stream_open(TombMusic *music,int gain){
    return audio_stream_open(music,render_music,gain);
}
void *audio_stream_lock(TombSoundOutput *o){
    EnterCriticalSection(&o->lock);
    return o->context;
}
void audio_stream_unlock(TombSoundOutput *o){LeaveCriticalSection(&o->lock);}
TombSoundOutput *audio_stream_open(void *context,AudioRender render,int gain){
    TombSoundOutput *o=calloc(1,sizeof *o);if(!o)return NULL;o->context=context;o->render=render;o->volume=10;o->gain=gain<0?0:gain>32767?32767:gain;
    InitializeCriticalSection(&o->lock);
    o->ready=CreateEventW(NULL,FALSE,FALSE,NULL);o->stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!o->ready || !o->stop){tomb_sound_output_close(o);return NULL;}
    unsigned output_device=tomb_sound_output_device();
    if(wave_open_pcm(&o->device,output_device,TOMB_SOUND_RATE,2,16,o->ready)!=MMSYSERR_NOERROR){
        o->device=NULL;
        if(output_device==WAVE_MAPPER || wave_open_pcm(&o->device,WAVE_MAPPER,TOMB_SOUND_RATE,2,16,o->ready)!=MMSYSERR_NOERROR){o->device=NULL;tomb_sound_output_close(o);return NULL;}
    }
    for(int i=0;i<BLOCKS;i++) {
        o->header[i].lpData=(LPSTR)o->pcm[i];o->header[i].dwBufferLength=sizeof o->pcm[i];
        if(waveOutPrepareHeader(o->device,o->header+i,sizeof(WAVEHDR))!=MMSYSERR_NOERROR){tomb_sound_output_close(o);return NULL;}
        o->prepared++;
    }
    o->thread=CreateThread(NULL,0,pump,o,0,NULL);
    if(!o->thread){tomb_sound_output_close(o);return NULL;}
    SetEvent(o->ready);return o;
}
int tomb_sound_output_update(TombSoundOutput *o,int paused) {
    if(!o)return 0;EnterCriticalSection(&o->lock);
    if(paused!=o->paused) {
        MMRESULT r=paused?waveOutPause(o->device):waveOutRestart(o->device);
        if(r!=MMSYSERR_NOERROR)o->failed=1;
        o->paused=paused;if(!paused)SetEvent(o->ready);
    }
    int ok=!o->failed;LeaveCriticalSection(&o->lock);return ok;
}
TombSoundOutputStats tomb_sound_output_stats(TombSoundOutput *o) {
    TombSoundOutputStats result={0};if(!o)return result;
    EnterCriticalSection(&o->lock);result=o->stats;MMTIME t={0};t.wType=TIME_SAMPLES;if(waveOutGetPosition(o->device,&t,sizeof t)==MMSYSERR_NOERROR && t.wType==TIME_SAMPLES)result.played_samples=t.u.sample;LeaveCriticalSection(&o->lock);return result;
}
void audio_stream_reset(TombSoundOutput *o,void (*clear)(void *)) {
    if(!o)return;EnterCriticalSection(&o->lock);
    if(waveOutReset(o->device)!=MMSYSERR_NOERROR)o->failed=1;
    if(o->paused && waveOutPause(o->device)!=MMSYSERR_NOERROR)o->failed=1;
    clear(o->context);o->primed=0;SetEvent(o->ready);LeaveCriticalSection(&o->lock);
}
void tomb_sound_output_track(TombSoundOutput *o,const TombSoundSample *sample,int loop,int gain,int volume){
    if(!o || o->render!=render_music)return;
    EnterCriticalSection(&o->lock);
    /* Already submitted buffers retain the old audio. The new track starts
       after them, so completion must use this boundary, not device lifetime. */
    o->track_start=(uint64_t)o->stats.blocks*FRAMES;
    TombMusic *music=o->context;
    *music=(TombMusic){.sample=*sample,.active=sample->pcm && sample->frames,.loop=!!loop};
    o->gain=gain<0?0:gain>32767?32767:gain;o->volume=volume<0?0:volume>10?10:volume;
    LeaveCriticalSection(&o->lock);SetEvent(o->ready);
}
unsigned tomb_sound_output_track_samples(TombSoundOutput *o){
    if(!o)return 0;
    EnterCriticalSection(&o->lock);
    MMTIME t={0};t.wType=TIME_SAMPLES;unsigned result=0;
    if(waveOutGetPosition(o->device,&t,sizeof t)==MMSYSERR_NOERROR && t.wType==TIME_SAMPLES && t.u.sample>o->track_start)
        result=(unsigned)(t.u.sample-o->track_start);
    LeaveCriticalSection(&o->lock);return result;
}
void tomb_sound_output_close(TombSoundOutput *o) {
    if(!o)return;
    if(o->thread){SetEvent(o->stop);WaitForSingleObject(o->thread,INFINITE);CloseHandle(o->thread);}
    if(o->device){waveOutReset(o->device);for(unsigned i=0;i<o->prepared;i++)waveOutUnprepareHeader(o->device,o->header+i,sizeof(WAVEHDR));waveOutClose(o->device);}
    if(o->ready)CloseHandle(o->ready);if(o->stop)CloseHandle(o->stop);
    DeleteCriticalSection(&o->lock);free(o);
}

void tomb_sound_output_volume(TombSoundOutput *o,int volume){if(!o)return;EnterCriticalSection(&o->lock);o->volume=volume<0?0:volume>10?10:volume;LeaveCriticalSection(&o->lock);}
void tomb_sound_output_gain(TombSoundOutput *o,int gain){if(!o)return;EnterCriticalSection(&o->lock);o->gain=gain<0?0:gain>32767?32767:gain;LeaveCriticalSection(&o->lock);}

void tomb_sound_output_unity(TombSoundOutput *o,int enabled){if(!o)return;EnterCriticalSection(&o->lock);o->unity=!!enabled;LeaveCriticalSection(&o->lock);}
