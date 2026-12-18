#ifndef TR3_CREATURE_MOOD_H
#define TR3_CREATURE_MOOD_H
#include "tr3_navigation.h"
#include <stdlib.h>
typedef struct {int x,y,z,yaw,box,health,hit;} Tr3NavActor;
static int tr3_nav_zone(const Tr3Level *l,const Tr3Lot *lot,int flip,int box){
    if(lot->fly)return 8192;if((unsigned)box>=l->boxes.count)return -1;
    return tr3_i16(l->zones.data+2*(l->boxes.count*(flip*5+(lot->step>>8)-1)+box));
}
static int tr3_valid_box(const Tr3Level *l,const Tr3Lot *lot,int flip,const Tr3NavActor *a,int zone,int box){
    if((unsigned)box>=l->boxes.count)return 0;const uint8_t *b=l->boxes.data+8*box;
    if((!lot->fly && tr3_nav_zone(l,lot,flip,box)!=zone) || (tr3_u16(b+6)&lot->block))return 0;
    return a->z<=b[0]*1024 || a->z>=b[1]*1024 || a->x<=b[2]*1024 || a->x>=b[3]*1024;
}
static void tr3_choose_box(const Tr3Level *l,Tr3Lot *lot,int box,uint32_t *seed){
    box&=2047;if((unsigned)box>=l->boxes.count)return;const uint8_t *b=l->boxes.data+8*box;
    lot->z=tr3_nav_random(seed)*((b[1]-b[0]-1)>>5)+b[0]*1024+512;
    lot->x=tr3_nav_random(seed)*((b[3]-b[2]-1)>>5)+b[2]*1024+512;
    lot->y=tr3_i16(b+4)-(lot->fly?384:0);lot->required=(int16_t)box;
}
static int tr3_stalk_box(const Tr3Level *l,const Tr3NavActor *a,const Tr3NavActor *enemy,int box){
    if(!enemy || (unsigned)box>=l->boxes.count)return 0;const uint8_t *b=l->boxes.data+8*box;
    int dz=(b[0]+b[1])*512-enemy->z,dx=(b[2]+b[3])*512-enemy->x;
    if(abs(dx)>(b[3]-b[2]+3)*1024 || abs(dz)>(b[1]-b[0]+3)*1024)return 0;
    int facing=((int16_t)enemy->yaw>>14)+2,side=dz>0?1+(dx>0):(dx>0?3:0);
    if(facing==side)return 0;
    int current=a->z>enemy->z?1+(a->x>enemy->x):(a->x>enemy->x?3:0);
    return facing!=current || abs(facing-side)!=2;
}
static int tr3_escape_box(const Tr3Level *l,const Tr3NavActor *a,const Tr3NavActor *enemy,int box){
    if(!enemy || (unsigned)box>=l->boxes.count)return 0;const uint8_t *b=l->boxes.data+8*box;
    int dx=(b[2]+b[3])*512-enemy->x,dz=(b[0]+b[1])*512-enemy->z;
    if(dx> -5120 && dx<5120 && dz> -5120 && dz<5120)return 0;
    return ((a->z>enemy->z)==(dz>0)) || ((a->x>enemy->x)==(dx>0));
}
/* GetCreatureMood 414c10 and CreatureMood 414e50, violent=1 used by
   both original Winston controllers. Other creature policies are separate. */
static void tr3_creature_mood_full(const Tr3Level *l,Tr3Lot *lot,Tr3NavNode *nodes,int flip,const Tr3NavActor *a,const Tr3NavActor *enemy,int *mood,int zone,int enemy_zone,uint32_t *seed,int out[3],int force_escape,int violent,int alerted,int distance,int enemy_top){
    if((unsigned)a->box<l->boxes.count && nodes[a->box].search==(uint16_t)(lot->search|32768))lot->required=2047;
    if(*mood!=1 && lot->required!=2047 && !tr3_valid_box(l,lot,flip,a,zone,lot->target)){
        if(zone==enemy_zone)*mood=0;lot->required=2047;
    }
    int old=*mood;
    if(!enemy || enemy->health<=0)*mood=0;
    else if(!(violent==2?zone==enemy_zone:violent)){switch(*mood){
    case 1:if(a->hit && (tr3_nav_random(seed)<2048 || zone!=enemy_zone))*mood=3;else if(zone!=enemy_zone && distance>6144)*mood=0;break;
    case 0:case 3:if(alerted && zone!=enemy_zone)*mood=distance>3072?3:0;else if(zone==enemy_zone)*mood=distance<0x900000 || (*mood==3 && lot->required==2047)?1:3;break;
    case 2:if(zone==enemy_zone && tr3_nav_random(seed)<256)*mood=3;break;
    }}else { switch(*mood){
    case 1:if(zone!=enemy_zone)*mood=0;break;
    case 0:case 3:if(zone==enemy_zone)*mood=1;else if(a->hit)*mood=2;break;
    case 2:if(zone==enemy_zone)*mood=1;break;
    } }
    if(old!=*mood){if(old==1)tr3_choose_box(l,lot,lot->target,seed);lot->required=2047;}
    /* Policy 2 is the blowpipe's poisoned-Lara check, after GetCreatureMood. */
    if(force_escape && (force_escape!=2 || *mood==0))*mood=force_escape<0?0:2;
    if(*mood==1 && enemy){lot->x=enemy->x;lot->y=enemy->y+(lot->fly?enemy_top:0);lot->z=enemy->z;lot->required=(int16_t)enemy->box;}
    else if(*mood==0){
        int box=nodes[(tr3_nav_random(seed)*lot->zone_count)>>15].zone_box;
        if(tr3_valid_box(l,lot,flip,a,zone,box)){
            if(tr3_stalk_box(l,a,enemy,box) && enemy && enemy->health>0){tr3_choose_box(l,lot,box,seed);*mood=0;}
            else if(lot->required==2047)tr3_choose_box(l,lot,box,seed);
        }
    }else if(*mood==3){
        if(lot->required==2047 || !tr3_stalk_box(l,a,enemy,lot->required)){
            int box=nodes[(tr3_nav_random(seed)*lot->zone_count)>>15].zone_box;
            if(tr3_valid_box(l,lot,flip,a,zone,box)){
                if(tr3_stalk_box(l,a,enemy,box))tr3_choose_box(l,lot,box,seed);
                else if(lot->required==2047){tr3_choose_box(l,lot,box,seed);if(zone!=enemy_zone)*mood=0;}
            }
        }
    }else if(*mood==2){
        int box=nodes[(tr3_nav_random(seed)*lot->zone_count)>>15].zone_box;
        if(tr3_valid_box(l,lot,flip,a,zone,box) && lot->required==2047){
            if(tr3_escape_box(l,a,enemy,box))tr3_choose_box(l,lot,box,seed);
            else if(violent!=1 && zone==enemy_zone && tr3_stalk_box(l,a,enemy,box)){tr3_choose_box(l,lot,box,seed);*mood=3;}
        }
    }
    if(lot->target==2047)tr3_choose_box(l,lot,a->box,seed);
    tr3_nav_target(l,lot,nodes,flip,a->box,a->x,a->y,a->z,seed,out);
}
static void tr3_creature_mood_policy(const Tr3Level *l,Tr3Lot *lot,Tr3NavNode *nodes,int flip,const Tr3NavActor *a,const Tr3NavActor *enemy,int *mood,int zone,int enemy_zone,uint32_t *seed,int out[3],int force_escape){
    tr3_creature_mood_full(l,lot,nodes,flip,a,enemy,mood,zone,enemy_zone,seed,out,force_escape,1,0,0,0);
}
static void tr3_winston_mood(const Tr3Level *l,Tr3Lot *lot,Tr3NavNode *nodes,int flip,const Tr3NavActor *a,const Tr3NavActor *enemy,int *mood,int zone,int enemy_zone,uint32_t *seed,int out[3]){
    tr3_creature_mood_policy(l,lot,nodes,flip,a,enemy,mood,zone,enemy_zone,seed,out,0);
}
#endif
