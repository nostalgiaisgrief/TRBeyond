#include "pcm.h"
#include <math.h>
#include <string.h>

static unsigned word(const unsigned char *p){return p[0]|(unsigned)p[1]<<8;}
static uint32_t dword(const unsigned char *p){return (uint32_t)word(p)|(uint32_t)word(p+2)<<16;}
int tomb_sound_sample(TombSoundSample *out,const unsigned char *p,size_t bytes) {
    if(bytes<12 || memcmp(p,"RIFF",4) || memcmp(p+8,"WAVE",4))return 0;
    size_t end=(size_t)dword(p+4)+8;if(end>bytes || end<12)return 0;
    unsigned align=0;const unsigned char *pcm=NULL;size_t pcm_bytes=0;
    for(size_t at=12;at+8<=end;) {
        size_t n=dword(p+at+4);if(n>end-at-8)return 0;
        if(!memcmp(p+at,"fmt ",4)) {
            if(n<16 || word(p+at+8)!=1)return 0;
            out->channels=word(p+at+10);out->rate=dword(p+at+12);align=word(p+at+20);out->bits=word(p+at+22);
        } else if(!memcmp(p+at,"data",4)){pcm=p+at+8;pcm_bytes=n;}
        at+=8+n+(n&1);
    }
    if(!pcm || !out->rate || out->rate>192000 || (out->bits!=8 && out->bits!=16) || !out->channels || out->channels>2 || align!=out->channels*out->bits/8 || pcm_bytes%align)return 0;
    out->pcm=pcm;out->frames=pcm_bytes/align;return out->frames>0;
}
static double value(const TombSoundSample *s,size_t frame,unsigned channel) {
    const unsigned char *p=s->pcm+(frame*s->channels+(s->channels==1?0:channel))*s->bits/8;
    return s->bits==8?((int)p[0]-128)*256:(int16_t)word(p);
}

void pcm_accumulate(const TombSoundSample *s,double position,const int gains[2],double sum[2]){
    size_t a=(size_t)position,b=a+1<s->frames?a+1:a;
    double t=position-a;
    for(unsigned c=0;c<2;c++)sum[c]+=(value(s,a,c)*(1-t)+value(s,b,c)*t)*gains[c]/32767.0;
}

/* Music was one full-volume, normal-pitch stereo voice in the effects mixer.
   Preserve interpolation, truncation and the fractional position on loop. */
void pcm_render_music(TombMusic *music,int16_t *out,size_t frames,double gain){
    const TombSoundSample *s=&music->sample;
    const int gains[2]={32767,32767};
    for(size_t f=0;f<frames;f++){
        if(!music->active || !s->frames){
            memset(out+2*f,0,(frames-f)*2*sizeof *out);
            break;
        }
        if(music->position>=s->frames){
            if(music->loop)music->position=fmod(music->position,s->frames);
            else{
                music->active=0;
                memset(out+2*f,0,(frames-f)*2*sizeof *out);
                break;
            }
        }
        double sum[2]={0,0};
        pcm_accumulate(s,music->position,gains,sum);
        music->position+=(double)s->rate*100/(100*TOMB_SOUND_RATE);
        for(int c=0;c<2;c++){
            double v=sum[c]*gain;
            out[f*2+c]=(int16_t)(v>32767?32767:v<-32768?-32768:v);
        }
    }
}
