/* TR3 PC 486ba0/4866e0. World-space light coefficients; no shared TR1/TR2 assumptions. */
#ifndef TR3_VISUAL_MATH_H
#define TR3_VISUAL_MATH_H
#include "../data/tr3_level.h"
#include <math.h>
#include <string.h>
typedef struct {int direction[9];unsigned char colour[12];} Tr3LightCache;
typedef struct {int direction[3][3],colour[3][3],ambient[3];} Tr3LightState;
typedef struct {int x,y,z;uint16_t falloff,pad;uint8_t on,r,g,b;} Tr3DynamicLight;
static Tr3DynamicLight tr3_dynamic_lights[32];static unsigned tr3_dynamic_count;
/* Room vertex pass 48dbdd; lookup construction 485de5 simplifies to this
   integer expression for the in-range entries actually read by the renderer. */
static int tr3_dynamic_room_colour(int x,int y,int z,int colour){
    int c[3]={(colour>>10)&31,(colour>>5)&31,colour&31};
    for(unsigned i=0;i<tr3_dynamic_count;i++){
        const Tr3DynamicLight *p=tr3_dynamic_lights+i;if(!p->on)continue;
        int dx=(p->x-x)>>7,dy=(p->y-y)>>7,dz=(p->z-z)>>7;
        if(abs(dx)>=32 || abs(dy)>=32 || abs(dz)>=32)continue;
        int square=dx*dx+dy*dy+dz*dz;if(square>=1024)continue;
        int distance=(int)sqrt(square),radius=p->falloff>>8;if(distance>=radius)continue;
        const uint8_t *rgb=&p->r;for(int k=0;k<3;k++)c[k]+=(radius-1-distance)*rgb[k]/radius;
    }
    for(int k=0;k<3;k++)if(c[k]>31)c[k]=31;
    return (c[0]<<10)|(c[1]<<5)|c[2];
}
/* Prelit mesh ambient 487590/487550. The original base shade stores red in
   the low five bits, unlike the room vertex colour representation. */
static void tr3_static_light(int x,int y,int z,int shade,Tr3LightState *out){
    memset(out,0,sizeof *out);
    for(unsigned i=0;i<tr3_dynamic_count;i++){
        const Tr3DynamicLight *p=tr3_dynamic_lights+i;
        int dx=p->x-x,dy=p->y-y,dz=p->z-z;
        if(abs(dx)>8192 || abs(dy)>8192 || abs(dz)>8192)continue;
        int distance=(int)sqrt((double)dx*dx+(double)dy*dy+(double)dz*dz),radius=p->falloff>>1;
        if(!radius || distance>radius)continue;
        int strength=8191-distance*8191/radius;const uint8_t *rgb=&p->r;
        for(int k=0;k<3;k++)out->ambient[k]+=rgb[k]*strength>>10;
    }
    for(int k=0;k<3;k++){out->ambient[k]+=((shade>>(k*5))&31)*8;if(out->ambient[k]>255)out->ambient[k]=255;}
}
static void tr3_light_normalize(int v[3]){
    while((int16_t)v[0]!=v[0] || (int16_t)v[1]!=v[1] || (int16_t)v[2]!=v[2])for(int i=0;i<3;i++)v[i]>>=2;
    int length=(int)sqrt((double)v[0]*v[0]+(double)v[1]*v[1]+(double)v[2]*v[2]);
    if(length)for(int i=0;i<3;i++)v[i]=v[i]*16384/length;
}
static void tr3_object_light(const Tr3Level *l,int room,int x,int y,int z,Tr3LightCache *cache,Tr3LightState *out){
    memset(out,0,sizeof *out);if((unsigned)room>=l->room_count)return;
    Tr3LightCache fresh={0};if(!cache)cache=&fresh;
    const Tr3Room *r=l->rooms+room;const uint8_t *sun=NULL,*point=NULL;
    int ambient=((8191-r->ambient)>>5)+1,best=-1,vector[3]={0};
    for(unsigned i=0;i<r->lights.count;i++){
        const uint8_t *p=r->lights.data+24*i;if(p[15]){sun=p;continue;}
        int v[3]={(tr3_i32(p)-x)>>2,(tr3_i32(p+4)-y)>>2,(tr3_i32(p+8)-z)>>2};
        int distance=(int)sqrt((double)v[0]*v[0]+(double)v[1]*v[1]+(double)v[2]*v[2]);
        int radius=tr3_i32(p+20),strength=tr3_i32(p+16);if(radius<=0 || distance>radius)continue;
        strength-=distance*strength/radius;ambient+=strength>>7;
        if(strength>best){best=strength;point=p;memcpy(vector,v,sizeof vector);}
    }
    unsigned char fallback[24]={0};
    if(!sun && (cache->colour[3]&1)){
        for(int i=0;i<3;i++){int16_t v=(int16_t)cache->direction[i];memcpy(fallback+16+2*i,&v,2);fallback[12+i]=(unsigned char)((8191-r->ambient)>>5);}sun=fallback;
    }
    if(sun){
        for(int i=0;i<3;i++){
            int v=tr3_i16(sun+16+2*i),c=sun[12+i];
            if(cache->colour[3]&1){cache->direction[i]+=(v-cache->direction[i])>>3;cache->colour[i]+=(c-cache->colour[i])>>3;}
            else{cache->direction[i]=v;cache->colour[i]=(unsigned char)c;}
            out->direction[0][i]=cache->direction[i]*4;out->colour[0][i]=cache->colour[i]*16;
        }cache->colour[3]|=1;
    }
    if(!point && (cache->colour[3]&2)){
        best=8191;memcpy(vector,cache->direction+3,sizeof vector);
        for(int i=0;i<3;i++)fallback[12+i]=(unsigned char)((8191-r->ambient)>>5);point=fallback;
    }
    if(point){
        tr3_light_normalize(vector);
        for(int i=0;i<3;i++){
            int c=(point[12+i]*best)>>13;
            if(cache->colour[3]&2){cache->direction[3+i]+=(vector[i]-cache->direction[3+i])>>3;cache->colour[4+i]+=(c-cache->colour[4+i])>>3;}
            else{cache->direction[3+i]=vector[i];cache->colour[4+i]=(unsigned char)c;}
            out->direction[1][i]=(cache->direction[3+i]>>2)*4;out->colour[1][i]=cache->colour[4+i]*16;
        }cache->colour[3]|=2;
    }
    const Tr3DynamicLight *dynamic=NULL;best=-1;
    for(unsigned i=0;i<tr3_dynamic_count;i++){
        const Tr3DynamicLight *p=tr3_dynamic_lights+i;int v[3]={p->x-x,p->y-y,p->z-z};
        if(abs(v[0])>8192 || abs(v[1])>8192 || abs(v[2])>8192)continue;
        int distance=(int)sqrt((double)v[0]*v[0]+(double)v[1]*v[1]+(double)v[2]*v[2]),radius=p->falloff>>1;
        if(!radius || distance>radius)continue;
        int strength=8191-distance*8191/radius;ambient+=strength>>8;
        if(strength>best){best=strength;dynamic=p;memcpy(vector,v,sizeof vector);}
    }
    if(dynamic){
        tr3_light_normalize(vector);const uint8_t *rgb=&dynamic->r;
        for(int i=0;i<3;i++){
            int c=(rgb[i]*best)>>10;
            if(cache->colour[3]&4){cache->direction[6+i]+=(vector[i]-cache->direction[6+i])>>1;cache->colour[8+i]+=(c-cache->colour[8+i])>>1;}
            else{cache->direction[6+i]=vector[i];cache->colour[8+i]=(uint8_t)c;}
            out->direction[2][i]=(cache->direction[6+i]>>2)*4;out->colour[2][i]=cache->colour[8+i]*16;
        }cache->colour[3]|=4;
    }
    if((unsigned short)ambient>255)ambient=255;
    if(cache->colour[3]&8)cache->colour[7]+=(ambient-cache->colour[7])>>3;else cache->colour[7]=(unsigned char)ambient;
    cache->colour[3]|=8;for(int i=0;i<3;i++)out->ambient[i]=cache->colour[7];
}
static int tr3_normal_colour(const int16_t normal[3],const int matrix[9],const Tr3LightState *s){
    int strength[3];
    for(int light=0;light<3;light++){
        int v[3];for(int col=0;col<3;col++){uint32_t sum=0;for(int row=0;row<3;row++)sum+=(uint32_t)s->direction[light][row]*(uint32_t)matrix[row*3+col];v[col]=(int32_t)sum>>14;}
        int64_t dot=0;for(int i=0;i<3;i++)dot+=(int64_t)normal[i]*v[i];strength[light]=(int32_t)dot>>16;if(strength[light]<0)strength[light]=0;
    }
    int rgb=0;for(int c=0;c<3;c++){uint32_t sum=0;for(int i=0;i<3;i++)sum+=(uint32_t)s->colour[i][c]*(uint32_t)strength[i];int value=s->ambient[c]+((int32_t)sum>>16);if(value<0)value=0;if(value>255)value=255;rgb=(rgb<<5)|(value>>3);}return rgb;
}
/* Original 485ab0 table construction, 48dd34 displacement/shading. */
static uint8_t tr3_surface_table[21][64][4];
static int tr3_visual_sin(int angle){unsigned phase=(unsigned)angle&32767; if(phase>16384)phase=32768-phase;int v=(int)lround(sin((phase&~15u)*0.00009587379924285257)*16384);return ((unsigned)angle&32768)?-v:v;}
static void tr3_surface_init(void){
    /* Exact 64 samples from the owned EXE table at 4c8848 (not an ideal sine). */
    static const int16_t waves[64]={0,401,799,1189,1567,1931,2276,2598,2896,3166,3406,3612,3784,3920,4017,4076,4096,4076,4016,3918,3782,3609,3402,3162,2892,2594,2270,1925,1562,1183,793,395,0,-401,-799,-1189,-1567,-1931,-2276,-2598,-2896,-3166,-3406,-3612,-3784,-3920,-4017,-4076,-4096,-4076,-4016,-3918,-3782,-3609,-3402,-3162,-2892,-2594,-2270,-1925,-1562,-1183,-793,-395};
    uint32_t seed=121197;
    for(int i=0;i<64;i++)for(int scheme=0;scheme<21;scheme++){
        int s=waves[i],a=0,c=0,base=0;
        if(scheme<5){const int scale[]={63,32,64,96,127},bias[]={0,-3,0,4,8};a=(s*scale[scheme])>>15;c=scheme?0:(16*s)>>12;base=bias[scheme];}
        else{const int shimmer[]={31,63,95,127},chop[]={16,53,90,127};int k=scheme-5;a=-((s*shimmer[k%4])>>15);c=(s*chop[k/4])>>12;base=(k%4+1)*4;}
        unsigned phase;int duplicate;do{seed=seed*214013u+2531011u;phase=(seed>>16)&252;duplicate=0;for(int j=0;j<i;j++)if(tr3_surface_table[scheme][j][2]==phase)duplicate=1;}while(duplicate);
        uint8_t *t=tr3_surface_table[scheme][i];t[0]=(uint8_t)a;t[1]=(uint8_t)c;t[2]=(uint8_t)phase;t[3]=(uint8_t)base;
    }
}
static int tr3_surface_colour(int colour,int delta){int result=0;for(int shift=0;shift<=10;shift+=5){int v=((colour>>shift)&31)+delta;if(v<0)v=0;if(v>31)v=31;result|=v<<shift;}return result;}
static int tr3_surface(int scheme,int flags,int x,int y,int z,int tick,int colour,int *displacement){
    *displacement=0;if((unsigned)scheme>=21)return colour;
    int phase=(((x>>6)+(y>>6)+(z>>7))&252)&63;
    const uint8_t *t=tr3_surface_table[scheme][(tr3_surface_table[scheme][phase][2]+(tick>>2))&63];
    if(flags&0x2000){*displacement=(int8_t)t[1];colour=tr3_surface_colour(colour,(-*displacement)>>4);}
    if(flags&0x4000)colour=tr3_surface_colour(colour,(int8_t)t[0]+t[3]);return colour;
}
static int tr3_room_fog(int colour,int depth){
    if(depth<=12288)return colour;if(depth>20480)depth=20480;
    int scale=2048-((depth-12288)>>2),result=0;
    for(int shift=10;shift>=0;shift-=5)result=(result<<5)|(((((colour>>shift)&31)*8+7)*scale)>>14);return result;
}
/* Object vertices (486a45 / 486b30) omit the room path's +7 bias.
   Original defaults at 4b2bec: start 0x3000, far plane 0x5000. */
static int tr3_object_fog(int colour,int depth){
    if(depth<=12288)return colour;if(depth>=20480)return 0;
    int scale=2048-((depth-12288)>>2),result=0;
    for(int shift=10;shift>=0;shift-=5)result=(result<<5)|(((((colour>>shift)&31)*8)*scale)>>14);return result;
}



#endif
