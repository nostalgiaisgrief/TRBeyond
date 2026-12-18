#ifndef TR3_TARGET_H
#define TR3_TARGET_H
#include <stdint.h>
#include "../data/tr3_level.h"
/* TargetControl 46a960..46abe8, InitialiseTarget 46a8b0. */
typedef struct {int state,goal,animation,frame,health,age,pitch,velocity,bounces,destroyed,status,hit;} Tr3Target;
enum {TR3_TARGET_ANIMATE=1,TR3_TARGET_REMOVE=2,TR3_TARGET_CLEAR_AIM=4,TR3_TARGET_HIT_SOUND=8,TR3_TARGET_FALL_SOUND=16,TR3_TARGET_RESET_SOUND=32,TR3_TARGET_SCORED=64,TR3_TARGET_DIRTY=128};
static void tr3_target_animation(const Tr3Level *l,Tr3Target *t,int animation){t->animation=animation;t->frame=tr3_i16(l->animations.data+32*animation+16);}
static void tr3_target_reset(const Tr3Level *l,Tr3Target *t,int base){
    *t=(Tr3Target){0};tr3_target_animation(l,t,base);t->state=t->goal=tr3_i16(l->animations.data+32*base+6);t->health=8;
}
static unsigned tr3_target_control(const Tr3Level *l,Tr3Target *t,int base){
    if(t->status!=1)return 0;
    unsigned events=t->health!=8?TR3_TARGET_DIRTY:0;
    if(t->health!=-16384){
        if(t->hit)events|=TR3_TARGET_HIT_SOUND;
        switch(t->state){
        case 0:if(t->health<6){t->health=6;t->goal=1;}break;
        case 1:if(t->health<4){tr3_target_animation(l,t,base+2);t->state=2;t->health=4;}break;
        case 2:if(t->health<2){tr3_target_animation(l,t,base+3);t->state=3;t->health=2;}break;
        case 3:if(t->health<=0){events|=TR3_TARGET_CLEAR_AIM;t->health=-16384;t->velocity=1820;t->bounces=0;t->destroyed=1;}break;
        }
        t->age=(int16_t)(t->age+1);
        if(t->age>300){events|=TR3_TARGET_CLEAR_AIM;t->health=-16384;t->velocity=182;t->bounces=0;t->destroyed=0;}
    }
    if(t->health==-16384){
        if(t->destroyed==1){
            t->pitch=(int16_t)(t->pitch+t->velocity);t->velocity=(int16_t)(t->velocity+(728>>(t->bounces&31)));
            if(t->pitch>14336){
                t->pitch=14336;
                if(t->bounces==2)return events|TR3_TARGET_REMOVE|TR3_TARGET_SCORED;
                if(t->bounces==1)events|=TR3_TARGET_FALL_SOUND;
                t->velocity=(int16_t)((-t->velocity)>>2);t->bounces=(int16_t)(t->bounces+1);
            }
        }else if(t->destroyed==0){
            t->pitch=(int16_t)(t->pitch-t->velocity);t->velocity=(int16_t)(t->velocity+(91>>(t->bounces&31)));
            if(t->pitch< -10752){
                t->pitch=-10752;if(t->bounces==2)return events|TR3_TARGET_REMOVE;
                events|=TR3_TARGET_RESET_SOUND;t->velocity=(int16_t)((-t->velocity)>>2);t->bounces=(int16_t)(t->bounces+1);
            }
        }
    }
    return events|TR3_TARGET_ANIMATE;
}
#endif
