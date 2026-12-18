/* Owned pistol table row 2 at 4c7274 and handlers 447f30/448050/448650. */
#ifndef TR3_DEAGLE_H
#define TR3_DEAGLE_H
#include "tr3_pistols.h"
static void deagle_frame(Tr3PistolArm *a,int base,int frame){a->frame=frame;a->animation=base+(frame<8?0:frame<15?1:frame<29?2:3);}
static unsigned deagle_draw(Tr3Pistols *p,int base){
    int frame=(int16_t)(p->arms[0].frame+1);unsigned events=0;
    if(frame<8 || frame>28)frame=8;
    else if(frame==15){p->meshes=2;events=TR3_PISTOL_DRAW_SOUND;}
    else if(frame==28){p->status=4;p->target=-1;frame=0;for(int i=0;i<2;i++){p->arms[i].yaw=p->arms[i].pitch=p->arms[i].roll=p->arms[i].lock=0;}}
    deagle_frame(p->arms,base,frame);deagle_frame(p->arms+1,base,frame);return events;
}
static unsigned deagle_holster(Tr3Pistols *p,int base,int looking){
    unsigned events=0;
    for(int i=0;i<2;i++){
        Tr3PistolArm *a=p->arms+i;int frame=a->frame;
        if(frame>=29)frame=7;
        else if(frame>0 && frame<8){a->yaw=(int16_t)(a->yaw-a->yaw/frame);a->pitch=(int16_t)(a->pitch-a->pitch/frame);frame--;}
        else if(!frame){a->yaw=a->pitch=a->roll=0;frame=28;}
        else if(frame>8){frame--;if(frame==14){p->meshes&=~(1<<i);events|=i?TR3_PISTOL_RIGHT_HOLSTER:TR3_PISTOL_LEFT_HOLSTER;}}
        deagle_frame(a,base,frame);
    }
    if(p->arms[0].frame==8 && p->arms[1].frame==8){p->status=0;p->arms[0].frame=p->arms[1].frame=p->arms[0].lock=p->arms[1].lock=0;p->target=-1;}
    if(!looking){p->head_yaw=p->torso_yaw=(p->arms[0].yaw+p->arms[1].yaw )/4;p->head_pitch=p->torso_pitch=(p->arms[0].pitch+p->arms[1].pitch )/4;}
    return events;
}
/* Desert Eagle recoil branch of AnimatePistols 448650. Returns a shot
   request at the same point where the original calls FireWeapon. */
static int deagle_cadence(Tr3PistolArm *a,int base,unsigned keys,int target){
    int frame=a->frame,shot=0;
    if(!a->lock && (!(keys&64) || target>=0)){
        if(frame>=29)frame=7;else if(frame>0 && frame<=7)frame--;
    }else if(frame>=0 && frame<7)frame++;
    else if(frame==7){if(keys&64){shot=1;frame=29;}}
    else if(frame>=29){frame++;if(frame==45)frame=7;}
    deagle_frame(a,base,frame);return shot;
}
#endif

