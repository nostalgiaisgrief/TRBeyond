#ifndef TR3_GUN_SMOKE_H
#define TR3_GUN_SMOKE_H
#include "tr3_spark_type.h"
/* Pistol branch of TriggerGunSmoke, PC 42b4f0. Uses control RNG. */
static void tr3_gun_smoke_weapon(Tr3Spark *s,uint32_t *random,const int point[3],int counter,int outside,int weapon,int initial,const int velocity[3]){
    memset(s,0,sizeof *s);s->on=1;s->dr=s->dg=s->db=(uint8_t)(counter*4);if(weapon<=3 && s->dr>64)s->dr=s->dg=s->db=64;
    s->fade=4;s->fade_black=32-initial*16;s->life=s->start_life=(tr3_nav_random(random)&3)+40;s->blend=2;s->dynamic=255;
    s->x=point[0]+(tr3_nav_random(random)&31)-16;s->y=point[1]+(tr3_nav_random(random)&31)-16;s->z=point[2]+(tr3_nav_random(random)&31)-16;
    if(initial){s->vx=(int16_t)(velocity[0]+(tr3_nav_random(random)&1023)-512);s->vy=(int16_t)(velocity[1]+(tr3_nav_random(random)&1023)-512);s->vz=(int16_t)(velocity[2]+(tr3_nav_random(random)&1023)-512);}else{s->vx=((tr3_nav_random(random)&511)-256)>>1;s->vy=((tr3_nav_random(random)&511)-256)>>1;s->vz=((tr3_nav_random(random)&511)-256)>>1;}s->friction=4;
    s->flags=0x20a|(outside?0x100:0);
    if(tr3_nav_random(random)&1){s->flags|=16;s->rotation=tr3_nav_random(random)&4095;int negative=tr3_nav_random(random)&1;int speed=(tr3_nav_random(random)&15)+16;s->rotation_speed=(int8_t)(negative?-speed:speed);}
    s->scalar=3;s->gravity=-2-(tr3_nav_random(random)&1);s->max_y=(int8_t)(-2-(tr3_nav_random(random)&1));
    int size=(tr3_nav_random(random)&7)+12;s->sw=s->width=s->sh=s->height=(uint8_t)(size>>2);s->dw=s->dh=(uint8_t)size;if(initial){s->sw=s->width=s->sh=s->height=(uint8_t)(size>>1);s->dw=s->dh=(uint8_t)((size+4)*2);}
}
static void tr3_gun_smoke(Tr3Spark *s,uint32_t *random,const int point[3],int counter,int outside){tr3_gun_smoke_weapon(s,random,point,counter,outside,1,0,NULL);}
#endif
