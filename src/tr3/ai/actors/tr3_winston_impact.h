#include "../../effects/tr3_particle_trig.h"
/* Assault-course Winston's ricochet constructor, owned EXE 42a680.
   This consumes the gameplay RNG immediately, just like FireWeapon. */
static void winston_ricochet(Tr3Spark out[2],uint32_t *random,const int point[3],int angle){
    for(int i=0;i<2;i++){
        Tr3Spark *s=out+i;memset(s,0,sizeof *s);s->on=1;s->dynamic=255;s->fade=8;s->fade_black=i?16:8;s->life=s->start_life=i?28:24;s->blend=i?3:2;
        s->x=point[0];s->y=point[1];s->z=point[2];
        if(!i){s->sr=255;s->sg=(tr3_nav_random(random)&31)+32;s->dr=192;s->dg=(tr3_nav_random(random)&63)+96;}
        else{s->sr=s->sg=s->sb=(tr3_nav_random(random)&63)+128;s->dr=s->dg=s->db=s->sr>>1;}
        int a=((tr3_nav_random(random)&2047)+angle-(i?1023:1024))&4095;
        /* The particle table stores sin/cos scaled to 4096, not 16384. */
        int sn=tr3_particle_trig[a*2],cs=tr3_particle_trig[a*2+1];
        s->vx=(int16_t)((-sn)>>1);s->vz=(int16_t)(cs>>1);
        int v=tr3_nav_random(random)&511;s->vy=(int16_t)(i?v-384:2*v-768);s->friction=i?33:1;s->flags=2;s->scalar=3;
        s->gravity=(int16_t)(i?(tr3_nav_random(random)&7)+4:(tr3_nav_random(random)&31)+abs(s->vy>>6));
        s->sw=s->width=(tr3_nav_random(random)&3)+4;s->dw=(tr3_nav_random(random)&1)+1;
        s->sh=s->height=(tr3_nav_random(random)&3)+4;s->dh=(tr3_nav_random(random)&1)+1;
    }
}
/* Dry-room blood, 42e2fd -> 42c7e0, for the ordinary butler. */
static int winston_blood_count(Tr3Spark out[13],uint32_t *random,const int point[3],int yaw,int count,int flags){
    for(int i=0;i<count;i++){
        Tr3Spark *s=out+i;memset(s,0,sizeof *s);s->on=1;s->sr=224;s->sb=32;s->dr=192;s->db=24;s->fade=s->fade_black=8;s->life=s->start_life=24;s->blend=1;s->dynamic=255;
        s->x=point[0]+(tr3_nav_random(random)&31)-16;s->y=point[1]+(tr3_nav_random(random)&31)-16;s->z=point[2]+(tr3_nav_random(random)&31)-16;
        int a=((yaw>>4)+(tr3_nav_random(random)&31)-16)&4095,speed=tr3_nav_random(random)&15;
        s->vz=(int16_t)((tr3_particle_trig[a*2+1]*speed)>>5);s->vx=(int16_t)((-tr3_particle_trig[a*2]*speed)>>5);
        s->vy=(int16_t)(-128-(tr3_nav_random(random)&255));s->friction=4;s->flags=flags;s->scalar=3;s->gravity=(tr3_nav_random(random)&31)+31;
        s->sw=s->width=s->sh=s->height=2;s->dw=2-(tr3_nav_random(random)&1);s->dh=2-(tr3_nav_random(random)&1);
    }
    return count;
}
static int winston_blood(Tr3Spark out[13],uint32_t *random,const int point[3],int yaw){int count=(tr3_nav_random(random)&7)+6;return winston_blood_count(out,random,point,yaw,count,4);}
