/* ClawMutant 41b4f0: state decisions; effects remain in the native controller. */
typedef struct {int state,goal,required,flags,max_turn,mood,ai,ahead,bite,distance,angle,pitch,lara_speed,touch,guard,targetable,same_zone,shot,frame,head,torso,pitch_out,yaw_delta,damage;uint32_t random;} Tr3TinnosWarrior;
static int tr3_tinnos_warrior_shot(const Tr3TinnosWarrior *s){return s->targetable && ((s->distance>0x900000 && !s->shot) || !s->same_zone);}
static void tr3_tinnos_warrior_decide(Tr3TinnosWarrior *s){
 switch(s->state){
 case 0:s->max_turn=s->flags=0;s->head=s->angle;
  if(s->ai&1){s->head=tr3_mines_guard_head(s->ai,&s->guard,&s->random);s->goal=0;}
  else if(s->ai&4){s->goal=1;s->head=0;}
  else if(s->mood==2)s->goal=2;
  else if(s->bite && s->distance<0x100000){s->torso=s->angle;s->pitch_out=s->pitch;s->goal=s->angle<0?6:7;}
  else if(s->bite && s->distance<1863225){s->torso=s->angle;s->pitch_out=s->pitch;s->goal=9;}
  else if(tr3_tinnos_warrior_shot(s))s->goal=10;
  else if(!s->mood){tr3_nav_random(&s->random);s->goal=1;}
  else s->goal=s->required?s->required:2;break;
 case 1:s->max_turn=546;if(s->ahead)s->head=s->angle;
  if(s->ai&4){s->goal=1;s->head=0;}
  else if(s->bite && s->distance<1863225)s->goal=s->angle<0?4:5;
  else if(tr3_tinnos_warrior_shot(s))s->goal=0;
  else if(s->mood==2 || s->mood==1)s->goal=2;break;
 case 2:s->max_turn=728;if(s->ahead)s->head=s->angle;
  if((s->ai&1) || !s->mood || (s->flags && s->ahead))s->goal=0;
  else if(s->bite && s->distance<0x400000)s->goal=s->lara_speed?3:0;
  else if(tr3_tinnos_warrior_shot(s)){s->max_turn=546;s->goal=0;}s->flags=0;break;
 case 3:case 4:case 5:case 6:case 7:case 9:
  if(s->ahead){s->torso=s->angle;s->pitch_out=s->pitch;}if(!s->flags && (s->touch&0x90)){s->damage=100;s->flags=1;}s->shot=0;break;
 case 10:s->yaw_delta=s->angle< -546?-546:s->angle>546?546:s->angle;if(s->ahead){s->torso=s->angle>>1;s->pitch_out=s->pitch;}if(!s->frame && !(tr3_nav_random(&s->random)&3))s->shot=1;break;
 }
}
