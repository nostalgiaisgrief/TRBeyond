/* Owned BlowpipeControl 4118d2..411f42. Coastal has no AI guard markers. */
#ifndef TR3_BLOWPIPE_H
#define TR3_BLOWPIPE_H
typedef struct {int state,goal,max_turn,flags,mood,targeted,ahead,bite,distance,hit,touch,frame,angle,can_shoot,turn,tilt,damage,fire,yaw_adjust;uint32_t random;} Tr3Blowpipe;
static void tr3_blowpipe_decide(Tr3Blowpipe *t){
#define RANDOM() tr3_nav_random(&t->random)
 switch(t->state){
 case 1:case 11:
  t->flags&=4095;t->max_turn=364;
  if(t->mood==2){t->goal=t->targeted || !t->ahead || t->hit?3:1;break;}
  if(t->bite && t->distance<0x40000)t->goal=t->state==1?11:6;
  else if(t->bite && t->distance<0x400000)t->goal=2;
  else if(t->can_shoot && t->distance<0x4000000)t->goal=t->state==1?4:1;
  else if(!t->mood){if(RANDOM()<512)t->goal=2;else if(t->state==11)t->goal=3;}
  else t->goal=3;
  break;
 case 2:
  t->max_turn=1638;
  if(t->bite && t->distance<0x40000)t->goal=11;
  else if(t->bite && t->distance<0x400000)t->goal=2;
  else if(t->can_shoot && t->distance<0x4000000)t->goal=1;
  else if(t->mood==2)t->goal=3;
  else if(!t->mood)t->goal=RANDOM()>512?2:RANDOM()>512?11:1;
  else if(t->distance>0x400000)t->goal=3;
  break;
 case 3:
  t->flags&=4095;t->tilt=(int16_t)t->turn>>2;t->max_turn=1092;
  if(t->bite && t->distance<0x40000)t->goal=11;
  else if(t->can_shoot && t->distance<0x4000000)t->goal=1;
  if(t->mood==2 && !t->targeted && t->ahead)t->goal=11;
  else if(!t->mood)t->goal=1;
  break;
 case 8:t->goal=t->bite && t->distance<=0x40000?6:11;break;
 case 4:
  t->max_turn=0;t->yaw_adjust=t->angle< -364?-364:t->angle>364?364:t->angle;
  if(t->frame==15){t->fire=1;t->goal=1;}break;
 case 6:
  if(!(t->flags&0xf000) && (t->touch&0x2400)){t->damage=100;t->flags|=0x1000;}
  break;
 }
#undef RANDOM
}
#endif
