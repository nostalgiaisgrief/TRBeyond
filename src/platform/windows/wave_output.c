#define WIN32_LEAN_AND_MEAN
#include "wave_output.h"
#include <mmddk.h>
#include <stdlib.h>
#include <wchar.h>

static unsigned output_device=WAVE_MAPPER;
unsigned tomb_sound_output_device(void){return output_device;}
int tomb_sound_output_route(const wchar_t *endpoint){
    output_device=WAVE_MAPPER;if(!endpoint || !*endpoint)return 1;
    for(UINT i=0;i<waveOutGetNumDevs();i++){
        ULONG bytes=0;HWAVEOUT device=(HWAVEOUT)(UINT_PTR)i;
        if(waveOutMessage(device,DRV_QUERYFUNCTIONINSTANCEIDSIZE,(DWORD_PTR)&bytes,0)!=MMSYSERR_NOERROR || bytes<sizeof(wchar_t) || bytes>65536)continue;
        wchar_t *id=calloc(1,bytes+sizeof(wchar_t));if(!id)return 0;
        int match=waveOutMessage(device,DRV_QUERYFUNCTIONINSTANCEID,(DWORD_PTR)id,bytes)==MMSYSERR_NOERROR && wcscmp(id,endpoint)==0;
        free(id);if(match){output_device=i;return 1;}
    }
    return 0;
}

MMRESULT wave_open_pcm(HWAVEOUT *out,UINT device,unsigned rate,unsigned channels,unsigned bits,HANDLE ready){
    WAVEFORMATEX format={0};
    format.wFormatTag=WAVE_FORMAT_PCM;
    format.nChannels=(WORD)channels;
    format.nSamplesPerSec=rate;
    format.wBitsPerSample=(WORD)bits;
    format.nBlockAlign=(WORD)(channels*bits/8);
    format.nAvgBytesPerSec=rate*format.nBlockAlign;
    return waveOutOpen(out,device,&format,(DWORD_PTR)ready,0,ready?CALLBACK_EVENT:CALLBACK_NULL);
}

int wave_clip_open(WaveClip *clip,unsigned rate,unsigned channels,unsigned bits){
    *clip=(WaveClip){0};
    if(wave_open_pcm(&clip->device,tomb_sound_output_device(),rate,channels,bits,NULL)!=MMSYSERR_NOERROR){
        clip->device=NULL;
        return 0;
    }
    waveOutPause(clip->device);
    return 1;
}

int wave_clip_queue(WaveClip *clip,const unsigned char *data,unsigned bytes){
    WAVEHDR *buffer=&clip->buffer;
    buffer->lpData=(LPSTR)data;
    buffer->dwBufferLength=bytes;
    return waveOutPrepareHeader(clip->device,buffer,sizeof *buffer)==MMSYSERR_NOERROR &&
           waveOutWrite(clip->device,buffer,sizeof *buffer)==MMSYSERR_NOERROR;
}

void wave_clip_active(WaveClip *clip,int active){
    if(!clip->device)return;
    if(active)waveOutRestart(clip->device);
    else waveOutPause(clip->device);
}

void wave_clip_close(WaveClip *clip){
    if(!clip->device)return;
    waveOutReset(clip->device);
    if(clip->buffer.dwFlags&WHDR_PREPARED)
        waveOutUnprepareHeader(clip->device,&clip->buffer,sizeof clip->buffer);
    waveOutClose(clip->device);
    *clip=(WaveClip){0};
}
