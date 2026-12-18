#ifndef TR3_QUAD_RIDER_H
#define TR3_QUAD_RIDER_H
#include "../data/tr3_level.h"
#include "tr3_quad.h"
typedef struct {int state,goal,animation,frame,health,exhaust;} Tr3QuadRider;
enum {TR3_QUAD_CRASH_SOUND=1,TR3_QUAD_EXPLODE=2};
static void quad_rider_anim(const Tr3Level *l,Tr3QuadRider *r,int base,int anim,int state){
    r->animation=base+anim;r->state=r->goal=state;r->frame=tr3_i16(l->animations.data+32*r->animation+16);
}
/* AnimateQuadBike 460230. Side-clearance values come from CanGetOff 4606a0. */
static unsigned tr3_quad_rider(const Tr3Level *l,Tr3QuadRider *r,Tr3Quad *q,int base,unsigned keys,int y,int floor,int fall,int hit,int dead,int sliding,int charging,int left,int right,int level_index,unsigned roomflags){
    unsigned events=0;
    if(y!=floor && r->state!=8 && r->state!=17 && r->state!=20 && !dead){quad_rider_anim(l,r,base,q->velocity<0?6:25,8);}
    else if(hit && r->state!=12 && r->state!=11 && r->state!=13 && r->state!=14 && r->state!=20 && q->velocity>0x3555 && !dead){
        quad_rider_anim(l,r,base,hit==13?12:hit==14?11:hit==11?14:13,hit==13?12:hit==14?11:hit==11?13:14);events|=TR3_QUAD_CRASH_SOUND;
    }else switch(r->state){
    case 15:
        if(dead)r->goal=7;
        else if((keys&4096) && !q->velocity && !sliding){if((keys&8) && right)r->goal=10;else if((keys&4) && left)r->goal=24;}
        else if(keys&0x50){r->goal=1;r->exhaust=0;}
        break;
    case 1:
        if(dead)r->goal=q->velocity>0x5000?19:7;
        else if(!(q->velocity&~255) && !(keys&0x50))r->goal=15;
        else if((keys&4) && !charging)r->goal=2;
        else if((keys&8) && !charging)r->goal=22;
        else if(keys&16)r->goal=q->velocity>0x6aaa?6:5;
        break;
    case 5:case 6:case 18:
        if(!(q->velocity&~255))r->goal=15;else if(keys&4)r->goal=2;else if(keys&8)r->goal=22;break;
    case 2:
        if(!(q->velocity&~255))r->goal=15;else if(keys&8)quad_rider_anim(l,r,base,20,22);else if(!(keys&4)){r->goal=1;r->exhaust=0;}break;
    case 22:
        if(!(q->velocity&~255))r->goal=15;else if(keys&4)quad_rider_anim(l,r,base,3,2);else if(!(keys&8)){r->goal=1;r->exhaust=0;}break;
    case 8:
        if(y==floor)r->goal=17;else if(fall>240 && level_index)q->flags|=64;break;
    case 11:case 12:case 13:case 14:if(keys&0x50)r->goal=1;break;
    }
    if(roomflags&0x81){r->goal=20;r->health=0;events|=TR3_QUAD_EXPLODE;}
    return events;
}
#endif
