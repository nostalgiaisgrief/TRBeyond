/* The classic PC assets contain one Escape 130 picture per ARMovie chunk.
   Codec description: FFmpeg libavcodec/escape130.c (Eli Friedman) and
   adpcm_ima_escape_expand_nibble. The block table encodes the format's
   luminance quadrants as four 2-bit values (-1,0,+1 stored as 0,1,2). */
#include "tr3_movie.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
typedef struct { int offset,video,audio; } MovieChunk;
typedef struct { int8_t y[4];uint8_t average,u,v; } MovieBlock;
struct Tr3Movie {
    FILE *cache;
    uint8_t *file,*rgb;
    MovieChunk *chunks;
    MovieBlock *blocks;
    int16_t *stereo;
    int width,height,count,next;
};
typedef struct { const uint8_t *data;size_t bit,end;int failed; } MovieBits;
static unsigned bits(MovieBits *b,unsigned n){
    if(b->bit+n>b->end){b->failed=1;return 0;}
    unsigned result=0;
    for(unsigned i=0;i<n;i++,b->bit++)result|=((b->data[b->bit/8]>>(b->bit%8))&1u)<<i;
    return result;
}
static int skip_run(MovieBits *b){
    if(bits(b,1))return 0;
    int n=(int)bits(b,3);if(n)return n;
    n=(int)bits(b,8);if(n)return n+7;
    n=(int)bits(b,15);return n?n+262:-1;
}
static int clamp(int x,int lo,int hi){return x<lo?lo:x>hi?hi:x;}
static const uint8_t patterns[64]={
    85,88,82,100,104,97,98,96,70,73,74,72,66,148,152,145,
    85,146,144,164,168,161,162,160,133,134,132,137,138,136,129,130,
    85,128,22,25,26,24,18,37,38,36,41,42,40,33,34,32,
    85,6,9,10,8,2,85,85,85,85,85,85,85,85,85,85
};
#include "tr3_movie_colour.h"
int tr3_movie_next(Tr3Movie *m){
    if(!m||m->next>=m->count)return 0;
    if(m->cache){size_t n=(size_t)m->width*m->height*3;if(fread(m->rgb,1,n,m->cache)!=n)return 0;m->next++;return 1;}
    MovieChunk c=m->chunks[m->next];
    MovieBits br={m->file+c.offset,128,(size_t)c.video*8,0};
    MovieBlock last={{0,0,0,0},0,16,16};
    int remaining=-1;
    for(int row=0;row<m->height;row+=2)for(int col=0;col<m->width;col+=2){
        MovieBlock *saved=m->blocks+(row/2)*(m->width/2)+(col/2);
        if(remaining<0){remaining=skip_run(&br);if(remaining<0)return 0;}
        if(remaining){last=*saved;remaining--;continue;}
        int patterned=(int)bits(&br,1);
        if(patterned){
            static const int scale[]={2,4,10,20};
            unsigned pattern=patterns[bits(&br,6)];int step=scale[bits(&br,2)];
            last.average=(uint8_t)(bits(&br,5)*2);
            for(int k=0;k<4;k++,pattern>>=2)last.y[k]=(int8_t)(last.average+((int)(pattern&3)-1)*step);
        }else{
            if(bits(&br,1)){
                if(bits(&br,1))last.average=(uint8_t)bits(&br,6);
                else{int delta=(int)bits(&br,3)-4;last.average=(uint8_t)((last.average+delta+(delta>=0))&63);}
            }
            memset(last.y,last.average,4);
        }
        if(bits(&br,1)){
            if(bits(&br,1)){last.u=(uint8_t)bits(&br,5);last.v=(uint8_t)bits(&br,5);}
            else{
                static const int8_t du[]={1,1,0,-1,-1,-1,0,1},dv[]={0,1,1,1,0,-1,-1,-1};
                unsigned k=bits(&br,3);last.u=(last.u+du[k])&31;last.v=(last.v+dv[k])&31;
            }
        }
        if(br.failed)return 0;
        *saved=last;
        for(int k=0;k<4;k++){
            int y=last.y[k];
            int r=clamp((y+(patterned?pattern_red:movie_red)[last.v][k])>>1,0,31);
            int g=clamp(y+(patterned?pattern_green:movie_green)[last.v*32+last.u][k],0,63);
            int b=clamp((y+(patterned?pattern_blue:movie_blue)[last.u][k])>>1,0,31);
            uint8_t *dst=m->rgb+3*((row+k/2)*m->width+col+k%2);
            dst[0]=(uint8_t)((r<<3)|(r>>2));dst[1]=(uint8_t)((g<<2)|(g>>4));dst[2]=(uint8_t)((b<<3)|(b>>2));
        }
        remaining=-1;
    }
    m->next++;return 1;
}
static int16_t audio_nibble(unsigned n,int *value,int *index){
    static const uint16_t step[]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
    static const int adjust[]={-1,-1,-1,-1,2,4,6,8};
    int delta=((int)(n&7)*step[*index])>>2;
    int next=*value+(n&8?-delta:delta);
    *value=next<=-32767?-32768:clamp(next,-32768,32767);
    *index=clamp(*index+adjust[n&7],0,88);return (int16_t)*value;
}
void tr3_movie_close(Tr3Movie *m){
    if(m){if(m->cache)fclose(m->cache);free(m->file);free(m->chunks);free(m->blocks);free(m->rgb);free(m->stereo);free(m);}
}
Tr3Movie *tr3_movie_open(const char *path,Tr3MovieInfo *info){
    FILE *f=fopen(path,"rb");if(!f)return NULL;
    Tr3Movie *m=calloc(1,sizeof *m);int h[18]={0};char line[256];long size;
    uint8_t magic[8];
    if(m && fread(magic,1,8,f)==8 && !memcmp(magic,"TRBMOV1\0",8)){
        uint32_t v[8];
        if(fread(v,4,8,f)!=8 || !v[0] || v[0]>1024 || !v[1] || v[1]>1024 || !v[3] || v[2]%v[3] ||
           v[2]/v[3]>60 || !v[2] || !v[4] || v[4]>90000 || v[5]!=44100 || v[6]!=2 || v[7]%4 || v[7]>256*1024*1024)goto fail;
        uint64_t video=(uint64_t)v[0]*v[1]*3*v[4],total=40+video+v[7];
        if(_fseeki64(f,0,SEEK_END) || (uint64_t)_ftelli64(f)!=total || _fseeki64(f,(int64_t)(40+video),SEEK_SET))goto fail;
        m->rgb=malloc((size_t)v[0]*v[1]*3);m->stereo=malloc(v[7]?v[7]:1);
        if(!m->rgb || !m->stereo || fread(m->stereo,1,v[7],f)!=v[7] || _fseeki64(f,40,SEEK_SET))goto fail;
        m->width=(int)v[0];m->height=(int)v[1];m->count=(int)v[4];m->cache=f;
        *info=(Tr3MovieInfo){m->width,m->height,m->count,(int)(v[2]/v[3]),44100,(int)(v[7]/4),m->stereo,m->rgb};return m;
    }
    if(fseek(f,0,SEEK_SET))goto fail;
    if(!m||fseek(f,0,SEEK_END)||(size=ftell(f))<=0||size>256*1024*1024||fseek(f,0,SEEK_SET))goto fail;
    for(int i=0;i<18;i++){
        if(!fgets(line,sizeof line,f)||!strchr(line,'\n'))goto fail;
        if(!i&&strcmp(line,"ARMovie\n"))goto fail;
        if(i>=4){char *end=NULL;long v=strtol(line,&end,10);if(end==line||v<0||v>INT_MAX)goto fail;h[i]=(int)v;}
    }
    if(h[4]!=130||h[5]!=320||(h[6]!=160&&h[6]!=240)||h[8]!=30||h[10]!=22050||h[11]!=2||h[13]!=1||
       !((h[9]==101&&h[12]==4)||(h[9]==1&&h[12]==16))||h[14]>90000||h[17]>=size)goto fail;
    m->count=h[14]+1;m->width=h[5];m->height=h[6];
    m->chunks=calloc((size_t)m->count,sizeof *m->chunks);m->file=malloc((size_t)size);
    m->blocks=calloc((size_t)m->width*m->height/4,sizeof *m->blocks);m->rgb=calloc((size_t)m->width*m->height,3);
    if(!m->file||!m->chunks||!m->rgb||!m->blocks||fseek(f,h[17],SEEK_SET))goto fail;
    size_t samples=0;long previous=0;
    for(int i=0;i<m->count;i++){
        MovieChunk *c=m->chunks+i;
        if(!fgets(line,sizeof line,f)||sscanf(line,"%d,%d;%d",&c->offset,&c->video,&c->audio)!=3||
           c->offset<previous||c->video<16||c->audio<0||(int64_t)c->offset+c->video+c->audio>h[17]||
           (h[9]==1&&c->audio%4))goto fail;
        previous=c->offset+c->video+c->audio;samples+=(size_t)c->audio/(h[9]==1?4:1);
    }
    if(samples>32*1024*1024||fseek(f,0,SEEK_SET)||fread(m->file,1,(size_t)size,f)!=(size_t)size)goto fail;
    m->stereo=calloc(samples,2*sizeof(int16_t));if(!m->stereo)goto fail;
    int pred[2]={0},index[2]={0};int16_t *out=m->stereo;
    for(int i=0;i<m->count;i++){
        MovieChunk c=m->chunks[i];const uint8_t *a=m->file+c.offset+c.video;
        if(h[9]==1){memcpy(out,a,(size_t)c.audio);out+=c.audio/2;}
        else for(int j=0;j<c.audio;j++){*out++=audio_nibble(a[j]>>4,pred,index);*out++=audio_nibble(a[j]&15,pred+1,index+1);}
    }
    for(int i=0;i<m->width*m->height/4;i++)m->blocks[i].u=m->blocks[i].v=16;
    *info=(Tr3MovieInfo){m->width,m->height,m->count,h[8],h[10],(int)samples,m->stereo,m->rgb};
    fclose(f);return m;
fail:
    fclose(f);tr3_movie_close(m);return NULL;
}
