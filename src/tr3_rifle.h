#ifndef TR3_RIFLE_H
#define TR3_RIFLE_H
/* Shotgun branch of AnimateRifle 447880, before AnimateItem. */
enum {TR3_RIFLE_FIRE=1,TR3_RIFLE_SHELL=2};
static unsigned tr3_rifle_goal(int state,int *goal,int frame,int underwater,int action,int target,int lock){
 unsigned events=0;
 if(state==0)*goal=underwater?6:((action && !target) || lock)?2:4;
 else if(state==6)*goal=!underwater?0:((action && !target) || lock)?8:7;
 else if(state==2){
  if(!frame){
   *goal=4;
   if(!underwater){
    if(action && (!target || lock)){events|=TR3_RIFLE_FIRE;*goal=2;}
    else if(!action && lock)*goal=0;
   }
  }else if(!action && !lock)*goal=4;
  if(frame==12)events|=TR3_RIFLE_SHELL;
 }else if(state==8 && !frame)*goal=7;
 return events;
}
#endif
