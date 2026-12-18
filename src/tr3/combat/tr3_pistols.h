#ifndef TR3_PISTOLS_H
#define TR3_PISTOLS_H
#include "../data/tr3_level.h"
typedef struct {int frame,animation,lock,yaw,pitch,roll,flash;} Tr3PistolArm;
typedef struct {int status,target,yaw,pitch,head_yaw,head_pitch,torso_yaw,torso_pitch,meshes;Tr3PistolArm arms[2];} Tr3Pistols;
enum {TR3_PISTOL_DRAW_SOUND=1,TR3_PISTOL_LEFT_HOLSTER=2,TR3_PISTOL_RIGHT_HOLSTER=4};
/* Pistol animation table at 4c726e: object 1, aim 4, draw 5,
   mesh swap 13, recoil 24. FramePistols 447fd0. */
static void pistol_frame(Tr3PistolArm *a,int base,int frame){a->frame=frame;a->animation=base+(frame<5?0:frame<13?1:frame<24?2:3);}
static unsigned pistol_draw(Tr3Pistols *p,int base){
    int frame=(int16_t)(p->arms[0].frame+1);unsigned events=0;
    if(frame<5 || frame>23)frame=5;
    else if(frame==13){p->meshes=3;events=TR3_PISTOL_DRAW_SOUND;}
    else if(frame==23){p->status=4;p->target=-1;frame=0;for(int i=0;i<2;i++){p->arms[i].yaw=p->arms[i].pitch=p->arms[i].roll=p->arms[i].lock=0;}}
    pistol_frame(p->arms,base,frame);pistol_frame(p->arms+1,base,frame);return events;
}
static unsigned pistol_holster(Tr3Pistols *p,int base,int looking){
    unsigned events=0;
    for(int i=0;i<2;i++){
        Tr3PistolArm *a=p->arms+i;int frame=a->frame;
        if(frame>=24)frame=4;
        else if(frame>0 && frame<5){a->yaw=(int16_t)(a->yaw-a->yaw/frame);a->pitch=(int16_t)(a->pitch-a->pitch/frame);frame--;}
        else if(!frame){a->yaw=a->pitch=a->roll=0;frame=23;}
        else if(frame>5){frame--;if(frame==12){p->meshes&=~(1<<i);events|=i?TR3_PISTOL_RIGHT_HOLSTER:TR3_PISTOL_LEFT_HOLSTER;}}
        pistol_frame(a,base,frame);
    }
    if(p->arms[0].frame==5 && p->arms[1].frame==5){p->status=0;p->arms[0].frame=p->arms[1].frame=p->arms[0].lock=p->arms[1].lock=0;p->target=-1;}
    if(!looking){p->head_yaw=p->torso_yaw=(p->arms[0].yaw+p->arms[1].yaw)/4;p->head_pitch=p->torso_pitch=(p->arms[0].pitch+p->arms[1].pitch)/4;}
    return events;
}
static int pistol_approach(int value,int target){return value<target-1820?(int16_t)(value+1820):value>target+1820?(int16_t)(value-1820):target;}
static void pistol_aim(Tr3PistolArm *a,int yaw,int pitch){a->yaw=pistol_approach(a->yaw,a->lock?yaw:0);a->pitch=pistol_approach(a->pitch,a->lock?pitch:0);a->roll=0;}
/* Pistol-specific recoil branch of AnimatePistols 448650. Returns a shot
   request at the same point where the original calls FireWeapon. */
static int pistol_cadence_rate(Tr3PistolArm *a,int base,unsigned keys,int target,int recoil){
    int frame=a->frame,shot=0;
    if(!a->lock && (!(keys&64) || target>=0)){
        if(frame>=24)frame=4;else if(frame>0 && frame<=4)frame--;
    }else if(frame>=0 && frame<4)frame++;
    else if(frame==4){if(keys&64){shot=1;frame=24;}}
    else if(frame>=24){frame++;if(frame==24+recoil)frame=4;}
    pistol_frame(a,base,frame);return shot;
}
static inline int pistol_cadence(Tr3PistolArm *a,int base,unsigned keys,int target){return pistol_cadence_rate(a,base,keys,target,9);}
#endif
