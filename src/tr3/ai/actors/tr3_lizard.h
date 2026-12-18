/* LizardManControl decisions, owned tomb3.exe 44fce8..450244. */
#ifndef TR3_LIZARD_H
#define TR3_LIZARD_H
typedef struct {
 int state,goal,required,max_turn,flags,mood,ahead,bite,distance,angle;
 int animation,frame,touch,poison,blocked,targetable,turn;
 int head,tilt,yaw_delta,damage,blood,gas;uint32_t random;
} Tr3Lizard;
static void tr3_lizard_decide(Tr3Lizard *t){
 if(t->state>=1 && t->state<=10 && t->ahead)t->head=t->angle;
 switch(t->state){
 case 1:
  t->flags=0;t->max_turn=0;
  if(t->mood==2)t->goal=10;
  else if(!t->mood){if(t->required)t->goal=t->required;else t->goal=tr3_nav_random(&t->random)<16384?2:5;}
  else if(t->bite && t->distance<0x90000)t->goal=6;
  else if(t->targetable && t->bite && t->distance<0x640000 && (t->poison<256 || t->blocked))t->goal=7;
  else t->goal=10;
  break;
 case 2:
  t->max_turn=t->animation==23 || t->animation==31?0:1820;
  if(t->mood==2)t->goal=10;
  else if(!t->mood){if(tr3_nav_random(&t->random)<256){t->required=5;t->goal=1;}}
  else if(t->bite && t->distance<0x90000)t->goal=1;
  else if(t->bite && t->distance<0x240000)t->goal=4;
  else if(t->targetable && t->distance<0x640000 && (t->poison<256 || t->blocked))t->goal=1;
  else if(t->distance>0x400000)t->goal=10;
  break;
 case 3:
  if(t->flags!=2 && (t->touch&0xc00)){t->damage=100;t->blood=1;t->flags=2;}
  break;
 case 4:t->max_turn=1820;t->flags=0;t->goal=t->bite && t->distance<0x240000?3:2;break;
 case 5:
  t->max_turn=0;
  if(t->mood)t->goal=1;
  else if(tr3_nav_random(&t->random)<256){t->required=2;t->goal=1;}
  break;
 case 6:t->max_turn=1820;t->flags=0;t->goal=t->ahead && t->distance<0x90000?8:1;break;
 case 7:
  t->max_turn=0;t->yaw_delta=bounded(t->angle,-728,728);t->flags=0;
  t->goal=t->bite && t->distance<0x640000 && (t->poison<256 || t->blocked)?9:1;break;
 case 8:
  if(!t->flags && (t->touch&32)){t->damage=120;t->blood=2;t->flags=1;}
  if(t->distance<0x240000)t->goal=3;
  break;
 case 9:
  t->yaw_delta=bounded(t->angle,-728,728);
  if(t->frame>=7 && t->frame<=28){if(t->flags<24)t->flags=(int16_t)(t->flags+2);t->gas=t->flags>=24?(tr3_nav_random(&t->random)&15)+8:t->flags;}
  if(t->frame>28)t->flags=0;
  break;
 case 10:
  t->max_turn=728;t->tilt=t->turn/2;
  if(t->mood==2)break;
  if(!t->mood)t->goal=2;
  else if(t->bite && t->distance<0x90000)t->goal=1;
  else if(t->targetable && t->distance<0x640000 && (t->poison<256 || t->blocked))t->goal=1;
  else if(t->ahead && t->distance<0x400000)t->goal=2;
  break;
 }
}
#endif
