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
/* Harpoon branches of the same controller; reload survives animation changes. */
static unsigned tr3_harpoon_goal(int state,int *goal,int frame,int underwater,int action,int target,int lock,int *reload){
 int previous=*goal;unsigned event=tr3_rifle_goal(state,goal,frame,underwater,action,target,lock)&TR3_RIFLE_FIRE;
 if(state==2 && frame && !action && !lock)*goal=previous;
 if((state==0 || state==6) && *reload){*goal=5;*reload=0;}
 else if(state==8 && !frame && underwater){if(action && (!target || lock)){event|=TR3_RIFLE_FIRE;*goal=8;}else if(!action && lock)*goal=6;}
 if(*reload){event&=~TR3_RIFLE_FIRE;if(!frame && state==8)*goal=7;else if(!frame && state==2)*goal=4;}
 return event;
}
/* MP5 branches of AnimateRifle 447880. Sound latch is saved with the rifle. */
enum {TR3_MP5_SOUND=4,TR3_MP5_REPORT=8,TR3_MP5_MOVING_SOUND=16};
static unsigned tr3_mp5_goal(int state,int *goal,int frame,int moving,int action,int target,int lock,int *sound){
 unsigned event=0;
 if(state==0 || state==6){*sound=0;*goal=state==0?(moving?6:((action && !target) || lock)?2:4):(!moving?0:((action && !target) || lock)?8:7);}
 else if(state==2){
  if(!frame){
   *goal=4;
   if(!moving){if(action && (!target || lock)){event=TR3_RIFLE_FIRE|TR3_MP5_SOUND|TR3_MP5_REPORT;*sound=1;*goal=2;}else if(!action && lock)*goal=0;}
   if(*goal!=2 && *sound){event|=TR3_MP5_SOUND;*sound=0;}
  }else if(*sound)event|=TR3_MP5_SOUND|TR3_MP5_REPORT;
 }else if(state==8){
  if(!frame){*goal=7;if(moving){if(action && (!target || lock)){event|=TR3_RIFLE_FIRE;*goal=8;}else if(!action && lock)*goal=6;}}
  if(*goal==8)event|=TR3_MP5_MOVING_SOUND|TR3_MP5_REPORT;
 }
 return event;
}
#endif
