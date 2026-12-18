#ifndef TR3_WINSTON_H
#define TR3_WINSTON_H
#include <stdint.h>
#include "../../data/tr3_level.h"
/* Decisions reconstructed from 474182..474279 (butler) and
   473de9..4740a1 (assault-course Winston). AI/movement are separate. */
typedef struct {
    int state,goal,required,health,animation,frame,timer,max_turn,flags;
    int touching,hit,targeted,distance,ahead;
    unsigned random;
    int sound_count,sounds[8];
} Tr3Winston;
static int tr3_winston_random(Tr3Winston *w){w->random=w->random*0x41c64e6du+12345;return (w->random>>10)&32767;}
static void tr3_winston_sound(Tr3Winston *w,int sound){if(w->sound_count<8)w->sounds[w->sound_count++]=sound;}
static void tr3_winston_decide(const Tr3Level *l,Tr3Winston *w,int army,int base){
    w->sound_count=0;
    if(!army){
        if(w->state==1){
            if((w->distance>0x240000 || !w->ahead) && w->goal!=2){w->goal=2;tr3_winston_sound(w,345);}
        }else if(w->distance<0x240000){
            if(w->ahead){w->goal=1;if(w->flags&1)w->flags--;}
            else if(!(w->flags&1)){tr3_winston_sound(w,344);tr3_winston_sound(w,347);w->flags|=1;}
        }
        if(w->touching){if(!(w->flags&2)){tr3_winston_sound(w,346);tr3_winston_sound(w,347);w->flags|=2;}}
        else if(w->flags&2)w->flags-=2;
    }else if(w->health<=0){
        w->max_turn=0;
        switch(w->state){
        case 9:case 10:case 13:
            if(w->hit)w->goal=9;
            else{int before=w->timer;w->timer=(int16_t)(w->timer-1);if(before<0)w->goal=w->state==13?11:13;}
            break;
        case 11:w->health=16;if(tr3_winston_random(w)&1)w->flags=999;break;
        default:w->animation=base+16;w->frame=tr3_i16(l->animations.data+32*w->animation+16);w->state=w->goal=10;w->timer=150;break;
        }
    }else{
        switch(w->state){
        case 1:
            w->max_turn=364;
            if(w->flags==999)w->goal=12;
            else if(w->targeted)w->goal=3;
            else if((w->distance>0x240000 || !w->ahead) && w->goal!=2){w->goal=2;tr3_winston_sound(w,345);}
            break;
        case 2:
            w->max_turn=364;
            if(w->targeted)w->goal=1;
            else if(w->distance<0x240000){
                if(w->ahead){w->goal=1;if(w->flags&1)w->flags--;}
                else if(!(w->flags&1)){tr3_winston_sound(w,344);tr3_winston_sound(w,347);w->flags|=1;}
            }
            break;
        case 3:case 4:case 5:
            w->max_turn=364;if(w->required)w->goal=w->required;
            if(w->hit)w->goal=w->state+3;
            else if(!w->targeted)w->goal=w->state==3?1:3;
            break;
        case 6:w->required=tr3_winston_random(w)&1?5:4;break;
        case 7:case 8:w->required=3;break;
        case 12:w->max_turn=w->flags=0;break;
        }
    }
    if(tr3_winston_random(w)<256)tr3_winston_sound(w,347);
}
#endif

