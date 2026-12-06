#ifndef TR3_UPV_EFFECTS_H
#define TR3_UPV_EFFECTS_H
#include "tr3_spark_type.h"
/* Saved in the existing mutually-exclusive vehicle wake storage. */
typedef struct {int x[2],y[2],z[2];uint8_t life,pad[7];} Tr3UpvWake;
typedef struct {Tr3UpvWake points[32][2];unsigned cursor,shade;} Tr3UpvWakes;
/* SubMist 469e10, exact allocation record and control RNG order. */
static inline void tr3_upv_mist(Tr3Spark *s,uint32_t *seed,const int p[3],int speed,int yaw,int sprite,int (*sinfn)(int)){
 memset(s,0,sizeof *s);
#define R() ((*seed=*seed*0x41c64e6du+12345), (int)((*seed>>10)&32767))
 s->on=1;s->dr=s->dg=s->db=64;s->fade=4+(R()&3);s->fade_black=12;s->life=s->start_life=20+(R()&3);s->blend=2;s->dynamic=255;
 s->x=p[0]+(R()&15)-8;s->y=p[1]+(R()&15)-8;s->z=p[2]+(R()&15)-8;
 s->vx=((sinfn(yaw)*speed)>>16)+(R()&127)-64;s->vz=((sinfn(yaw+16384)*speed)>>16)+(R()&127)-64;s->friction=3;
 s->flags=0x20a;if(R()&1){s->flags=0x21a;s->rotation=R()&4095;int sign=R()&1,amount=16+(R()&15);s->rotation_speed=sign?-amount:amount;}
 s->scalar=3;s->sprite=sprite;int size=(R()&7)+(speed>>1)+16;s->dw=s->dh=size;s->sw=s->sh=s->width=s->height=size>>2;
#undef R
}
#endif
