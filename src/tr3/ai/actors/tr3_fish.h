/* Home tropical fish: owned PC 430050, 4302b0, 4303e0 and 4775c0.
   The two 14-byte records deliberately preserve the executable's wrapping. */
#include "../../render/tr3_visual_tables.h"
#include "tr3_fish_angle.h"
typedef struct {int16_t x,y,z,angle,target_y;int8_t turn;uint8_t speed,pad,swim;} Tr3Fish;
typedef struct {int16_t angle;uint8_t speed,on;int16_t angle_time,speed_time,xrange,zrange,yrange;} Tr3Shoal;
typedef struct {Tr3Fish fish[200];Tr3Shoal shoal[8];} Tr3FishSchool;
static int fish_random(uint32_t *seed){*seed=*seed*0x41c64e6d+0x3039;return (*seed>>10)&32767;}
static void fish_setup(Tr3FishSchool *s,int n){static const int16_t ranges[8][3]={{1536,1536,256},{4608,2560,512},{6656,2560,512},{2560,4608,512},{2560,3584,256},{5632,2560,512},{4608,2560,256},{512,512,0}};s->shoal[n].xrange=ranges[n][0];s->shoal[n].zrange=ranges[n][1];s->shoal[n].yrange=ranges[n][2];}
static void fish_setup_level(Tr3FishSchool *s,int n,int level){
    fish_setup(s,n);
    if(level==1 && n==0){s->shoal[n].xrange=2560;s->shoal[n].zrange=5632;s->shoal[n].yrange=768;}
    /* SetupShoal 4300a4, owned table 4c5570. Temple uses slots 0..2. */
    if(level==2 && n<3){static const int16_t ranges[3][3]={{1536,1536,512},{1536,4608,512},{1536,7680,1024}};s->shoal[n].xrange=ranges[n][0];s->shoal[n].zrange=ranges[n][1];s->shoal[n].yrange=ranges[n][2];}
    /* SetupShoal 4300f3: all eight River Ganges entries at 4c5580. */
    if(level==3 && n<8){static const uint8_t ranges[8][3]={{4,12,1},{0,12,2},{8,4,2},{4,8,1},{4,16,2},{4,24,1},{12,4,1},{16,4,1}};s->shoal[n].xrange=(ranges[n][0]+2)*256;s->shoal[n].zrange=(ranges[n][1]+2)*256;s->shoal[n].yrange=ranges[n][2]*256;}
    /* Crash's one shoal: owned SetupShoal table 4c55bc = {20,4,6}. */
    if(level==6 && n==0){s->shoal[n].xrange=5632;s->shoal[n].zrange=1536;s->shoal[n].yrange=1536;}
    /* Madubu's two shoals, owned SetupShoal 43022e/table 4c55c0. */
    if(level==7 && n<2){static const uint8_t ranges[2][3]={{16,16,8},{4,8,5}};s->shoal[n].xrange=(ranges[n][0]+2)*256;s->shoal[n].zrange=(ranges[n][1]+2)*256;s->shoal[n].yrange=ranges[n][2]*256;}
}
static void fish_init(Tr3FishSchool *s,int n,uint32_t *seed){
    Tr3Shoal *l=s->shoal+n;Tr3Fish *f=s->fish+n;
    f->x=f->y=f->z=f->angle=0;f->speed=(fish_random(seed)&63)+8;f->swim=fish_random(seed)&63;
    for(int i=0;i<24;i++){
        f=s->fish+8+24*n+i;f->x=fish_random(seed)%(2*l->xrange)-l->xrange;
        f->y=fish_random(seed)%l->yrange;f->target_y=fish_random(seed)%l->yrange;
        f->z=fish_random(seed)%(2*l->zrange)-l->zrange;f->angle=fish_random(seed)&4095;
        f->speed=(fish_random(seed)&31)+32;f->swim=fish_random(seed)&63;
    }
    l->on=1;l->angle=0;l->speed=(fish_random(seed)&127)+32;l->angle_time=l->speed_time=0;
}
static void fish_turn(Tr3Fish *f,int wanted,int limit){
    int d=(uint16_t)f->angle-wanted;if(d>2048)d-=4096;else if(d< -2048)d+=4096;
    if(d>128){f->turn-=4;if(f->turn< -limit)f->turn=-limit;}
    else if(d< -128){f->turn+=4;if(f->turn>limit)f->turn=limit;}
    else{f->turn-=f->turn>>2;if(abs(f->turn)<4)f->turn=0;}
    f->angle=(f->angle+f->turn+(d>1024?(f->turn>>2):0))&4095;
}
static void fish_bounce(Tr3Shoal *l,Tr3Fish *f,int negative,uint32_t *seed){
    int offset=(fish_random(seed)&127)+128;l->angle=f->angle+(negative?-offset:offset);
    l->angle_time=(fish_random(seed)&15)+8;l->speed_time=0;
}
typedef struct {int aggressive,attack,x,y,z,enemy_x,enemy_y,enemy_z,damage,cooldown;void (*blood)(void *,int,int,int,uint32_t *);void *user;} Tr3FishTarget;
static void fish_tick_target(Tr3FishSchool *s,int n,uint32_t *seed,Tr3FishTarget *target){
    Tr3Shoal *l=s->shoal+n;Tr3Fish *f=s->fish+n;if(!l->on)fish_init(s,n,seed);
    int attack=target && target->attack;
    if(target && target->cooldown)target->cooldown--;
    if(attack){f->angle=l->angle=((-fish_angle(target->enemy_x-target->x-f->x,target->enemy_z-target->z-f->z)-16384)>>4)&4095;l->speed=(fish_random(seed)&63)-64;}
    fish_turn(f,l->angle,120);
    int delta=f->speed-l->speed;
    if(delta< -4)f->speed+=(fish_random(seed)&3)+1;else if(delta>4)f->speed-=(fish_random(seed)&3)+1;
    f->swim=(f->swim+(f->speed>>4))&63;
    int x=f->x-((tr3_visual_trig[f->angle*2]*f->speed)>>13),z=f->z+((tr3_visual_trig[f->angle*2+1]*f->speed)>>13);
    if(!attack){
    if(z< -l->zrange){z=-l->zrange;fish_bounce(l,f,f->angle<2048,seed);}
    else if(z>l->zrange){z=l->zrange;fish_bounce(l,f,f->angle>3072,seed);}
    if(x< -l->xrange){x=-l->xrange;fish_bounce(l,f,f->angle<1024,seed);}
    else if(x>l->xrange){x=l->xrange;fish_bounce(l,f,f->angle<3072,seed);}
    if(!(fish_random(seed)&15))l->angle_time=0;
    if(l->angle_time)--l->angle_time;
    else{l->angle_time=(fish_random(seed)&15)+8;int offset=(fish_random(seed)&63)-24;if(!(fish_random(seed)&3))offset*=32;l->angle=(l->angle+offset)&4095;}
    if(l->speed_time)--l->speed_time;
    else{
        l->speed_time=(fish_random(seed)&31)+32;
        if(!(fish_random(seed)&7))l->speed=(fish_random(seed)&127)+128;
        else if(!(fish_random(seed)&3))l->speed+=(fish_random(seed)&127)+32;
        else if(l->speed>140)l->speed+=-48-(fish_random(seed)&31);
        else{l->speed_time=(fish_random(seed)&3)+4;l->speed+=(fish_random(seed)&31)-15;}
    }
    }
    f->x=x;f->z=z;
    for(int i=0;i<24;i++){
        f=s->fish+8+24*n+i;
        if(target && target->aggressive){
            int dx=target->x+f->x-target->enemy_x,dy=target->y+f->y-target->enemy_y,dz=target->z+f->z-target->enemy_z;
            if(abs(dx)<=256 && abs(dz)<=256 && abs(dy)<=256 && dx*dx+dz*dz<=65536){
                if(!target->cooldown){if(target->blood)target->blood(target->user,target->x+f->x,target->y+f->y,target->z+f->z,seed);target->cooldown=8;}
                target->damage+=4;
            }
        }
        int angle=((-fish_angle(x-f->x,z-f->z)-16384)>>4)&4095;
        int dx=f->x-x+3072-128*i,dz=f->z-z+128*i-3072;
        fish_turn(f,angle,92+i/2);
        if(dx*dx+dz*dz<1048576+(i*128)*(i*128)){if(f->speed>32+2*i)f->speed-=f->speed>>5;}
        else{if(f->speed<160+i/2)f->speed+=(fish_random(seed)&3)+i/2+1;if(f->speed>160+i/2-4*i)f->speed=160+i/2-4*i;}
        if(fish_random(seed)&1)f->speed-=fish_random(seed)&1;else f->speed+=fish_random(seed)&1;
        if(f->speed<32)f->speed=32;if(f->speed>200)f->speed=200;
        f->swim=(f->swim+(f->speed>>5)+(f->speed>>4))&63;
        int xx=f->x-((tr3_visual_trig[f->angle*2]*f->speed)>>13),zz=f->z+((tr3_visual_trig[f->angle*2+1]*f->speed)>>13);
        f->x=xx< -32000?-32000:xx>32000?32000:xx;f->z=zz< -32000?-32000:zz>32000?32000:zz;
        if(abs(f->y-f->target_y)<16)f->target_y=attack?target->enemy_y-target->y+(fish_random(seed)&255):fish_random(seed)%l->yrange;
        f->y+=(f->target_y-f->y)>>4;
    }
}

static inline void fish_tick(Tr3FishSchool *s,int n,uint32_t *seed){fish_tick_target(s,n,seed,NULL);}
