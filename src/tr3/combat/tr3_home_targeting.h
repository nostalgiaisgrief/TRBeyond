#ifndef TR3_HOME_TARGETING_H
#define TR3_HOME_TARGETING_H
#include "tr3_home_gun_geometry.h"
static const uint8_t *world_item_frame(const Tr3Level *l,const Tr3HomeItem *p){
    const uint8_t *a=l->animations.data+32*p->animation;int rate=a[4]?a[4]:1,elapsed=p->frame-tr3_i16(a+16),sample=elapsed/rate,fraction=elapsed%rate;
    /* 429e23 compares the relative next sample with the absolute frame end.
       Preserve that quirk: subtracting frame_base changes late-frame contact. */
    int remaining=tr3_i16(a+18)-sample*rate;if(remaining<rate)rate=remaining;
    if(fraction>rate/2)sample++;
    return l->frames.data+tr3_u32(a)+sample*a[5]*2;
}
static void gun_target_point(const Tr3Level *l,const Tr3HomeItem *p,int out[3]){
    const uint8_t *f=world_item_frame(l,p);int x=(tr3_i16(f)+tr3_i16(f+2))/2,z=(tr3_i16(f+8)+tr3_i16(f+10))/2;
    int s=sine(p->yaw),c=sine(p->yaw+16384);
    out[0]=p->x+((c*x+s*z)>>14);out[1]=p->y+tr3_i16(f+4)+(tr3_i16(f+6)-tr3_i16(f+4))/3;out[2]=p->z+((c*z-s*x)>>14);
}
static void gun_target_info(Tr3Home *h){
    HomeWorld *w=h->level->home_world;Tr3Pistols *g=&w->pistols;
    if(g->target<0 || (unsigned)g->target>=w->count){g->arms[0].lock=g->arms[1].lock=g->yaw=g->pitch=0;return;}
    Tr3HomeItem *p=w->items+g->target;int origin[]={h->x,h->y-(w->gun_type>=4?500:650),h->z},point[3],angles[2];gun_target_point(h->level,p,point);
    gun_angles(point[0]-origin[0],point[1]-origin[1],point[2]-origin[2],angles);g->yaw=(int16_t)(angles[0]-h->yaw);g->pitch=(int16_t)(angles[1]-h->pitch);
    if(!gun_los(h,origin,point,h->room,p->room)){g->arms[0].lock=g->arms[1].lock=0;return;}
    int yaw=g->yaw,pitch=g->pitch;
    if(yaw>=-10920 && yaw<=10920 && pitch>=-(w->gun_type==8?11830:w->gun_type>=4?10010:10920) && pitch<=(w->gun_type==8?11830:w->gun_type>=4?10010:10920)){g->arms[0].lock=g->arms[1].lock=1;return;}
    if(w->gun_type==2){if(yaw< -1820 || yaw>1820 || pitch< -14560 || pitch>14560)g->arms[0].lock=0;if(yaw || pitch)g->arms[1].lock=0;return;}
    if(w->gun_type==8){if(yaw< -3640 || yaw>3640 || pitch< -13650 || pitch>13650)g->arms[0].lock=0;if(yaw< -14560 || yaw>14560 || pitch< -13650 || pitch>13650)g->arms[1].lock=0;return;}
    if(w->gun_type>=4){if(yaw< -14560 || yaw>14560 || pitch< -11830 || pitch>11830)g->arms[0].lock=g->arms[1].lock=0;return;}
    if(yaw< -30940 || yaw>10920 || pitch< -14560 || pitch>14560)g->arms[0].lock=0;
    if(yaw< -10920 || yaw>30940 || pitch< -14560 || pitch>14560)g->arms[1].lock=0;
}
static void gun_find_target(Tr3Home *h){
    HomeWorld *w=h->level->home_world;Tr3Pistols *g=&w->pistols;int best=-1,best_angle=32767,best_distance=INT32_MAX,origin[]={h->x,h->y-(w->gun_type>=4?500:650),h->z};
    for(unsigned before=UINT32_MAX;;){
        int i=-1;unsigned newest=0;
        for(unsigned j=0;j<w->count;j++){Tr3HomeItem *p=w->items+j;if(p->active && p->active_order<before && p->active_order>newest){i=(int)j;newest=p->active_order;}}
        if(i<0)break;before=newest;
        Tr3HomeItem *p=w->items+i;if(p->health<=0 || (p->object!=49 && p->object!=40 && p->object!=44 && p->object!=45 && p->object!=57 && p->object!=56 && p->object!=39 && p->object!=46 && p->object!=42 && p->object!=50 && p->object!=61 && p->object!=64 && p->object!=51 && p->object!=63 && p->object!=53 && p->object!=65 && p->object!=62 && p->object!=60 && p->object!=22 && p->object!=41 && p->object!=23 && p->object!=27 && p->object!=20 && p->object!=21 && p->object!=32 && p->object!=35 && p->object!=36 && p->object!=34 && p->object!=288 && p->object!=37 && p->object!=287 && p->object!=73 && p->object!=29 && p->object!=70 && p->object!=69 && p->object!=28 && p->object!=71 && p->object!=30 && p->object!=360 && p->object!=361))continue;
        int dx=p->x-origin[0],dy=p->y-origin[1],dz=p->z-origin[2];if(abs(dx)>8192 || abs(dy)>8192 || abs(dz)>8192)continue;
        int distance=dx*dx+dy*dy+dz*dz;if(distance>=8192*8192)continue;
        int point[3],angles[2];gun_target_point(h->level,p,point);if(!gun_los(h,origin,point,h->room,p->room))continue;
        gun_angles(point[0]-origin[0],point[1]-origin[1],point[2]-origin[2],angles);
        int yaw=(int16_t)(angles[0]-h->yaw-h->torso_yaw),pitch=(int16_t)(angles[1]-h->pitch-h->torso_pitch);
        if(yaw< -10920 || yaw>10920 || pitch< -(w->gun_type==8?11830:w->gun_type>=4?10010:10920) || pitch>(w->gun_type==8?11830:w->gun_type>=4?10010:10920))continue;
        if(abs(yaw)<best_angle+2730 && distance<best_distance){best=i;best_angle=abs(yaw);best_distance=distance;}
    }
    g->target=best;gun_target_info(h);
}
#endif
