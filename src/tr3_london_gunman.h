/* Owned London gunman 46a39c..46a823; unmarked decisions, with marker overrides below. */
static void tr3_london_gunman_decide(Tr3Mercenary *t){
 switch(t->state){
 case 1:
  t->flags=t->max_turn=0;t->head=t->lara_angle;
  if(t->animation_offset==17)t->yaw=(int16_t)(t->yaw+(abs(t->angle)<1638?t->angle:t->angle<0?-1638:1638));
  if(t->mood==2)t->goal=3;
  else if(t->targetable)t->goal=t->distance>=0x900000 && t->zones_equal?2:tr3_nav_random(&t->random)<16384?8:10;
  else if(!t->mood)t->goal=1;
  else t->goal=t->mood && t->distance>0x400000?3:2;
  break;
 case 4:
  t->flags=t->max_turn=0;t->head=t->lara_angle;
  if(t->targetable)t->goal=5;
  else if(t->mood || !t->ahead)t->goal=1;
  break;
 case 2:
  t->flags=0;t->head=t->lara_angle;t->max_turn=1092;
  if(t->mood==2)t->goal=3;
  else if(t->targetable)t->goal=t->distance<0x900000 || !t->zones_equal?1:9;
  else if(!t->mood){if(t->ahead)t->goal=1;}
  else if(t->distance>0x400000)t->goal=3;
  break;
 case 3:
  if(t->ahead)t->head=t->angle;
  t->max_turn=1638;t->tilt=t->turn/2;
  if(t->mood!=2 && (t->targetable || !t->mood || (t->mood==3 && t->distance<0x400000)))t->goal=2;
  break;
 case 8:case 10:case 9:
  t->flags=0;
  if(t->ahead){t->torso_yaw=t->angle;t->torso_pitch=t->pitch;t->goal=t->targetable?(t->state==9?6:t->state==8?5:11):(t->state==9?2:1);}
  break;
 case 11:
  if(t->goal!=1 && (t->mood==2 || t->distance>0x900000 || !t->targetable))t->goal=1;
  /* Fall through: standing/running bursts share the six-tick cadence. */
 case 5:case 6:
  if(t->ahead){t->torso_yaw=t->angle;t->torso_pitch=t->pitch;}
  if(!t->flags){t->shoot=1;t->flags=5;}else t->flags=(int16_t)(t->flags-1);
  break;
 }
}
/* Authored guard, patrol and follow markers in Thames Wharf. */
static void tr3_london_gunman_ai(Tr3Mercenary *t,int ai,int reached,int lara_distance,int *guard){
 int follow=(ai&16) && (reached || lara_distance>0x400000);
 if((t->state==1 || t->state==4) && (ai&1)){
  t->head=0;t->flags=t->max_turn=0;
  if(t->state==1 && t->animation_offset==17)t->yaw=(int16_t)(t->yaw+bounded(t->angle,-1638,1638));
  if(!(ai&8)){int r=tr3_nav_random(&t->random);if(r<256)*guard|=6;else if(r<384)*guard=(*guard&~4)|2;else if(r<512)*guard=(*guard&~2)|4;t->head=(*guard&6)==2?-16384:(*guard&6)==4?16384:0;}
  if(!(tr3_nav_random(&t->random)&255))t->goal=t->state==1?4:1;return;
 }
 if((t->state==1 || t->state==2) && (ai&4)){
  t->flags=0;t->max_turn=t->state==1?0:1092;t->head=0;t->goal=2;
  if(t->state==1 && t->animation_offset==17)t->yaw=(int16_t)(t->yaw+bounded(t->angle,-1638,1638));return;
 }
 if(t->state==2 && t->mood!=2 && ((ai&1) || follow)){t->flags=0;t->max_turn=1092;t->head=t->lara_angle;t->goal=1;return;}
 if(t->state==1 && t->mood!=2 && !t->targetable && follow){t->flags=t->max_turn=0;t->head=t->lara_angle;t->goal=1;if(t->animation_offset==17)t->yaw=(int16_t)(t->yaw+bounded(t->angle,-1638,1638));return;}
 if(t->state==3){if(t->ahead)t->head=t->angle;t->max_turn=1638;t->tilt=t->turn/2;
  if((ai&1) || follow || (t->mood!=2 && (t->targetable || !t->mood || (t->mood==3 && !(ai&16) && t->distance<0x400000))))t->goal=2;return;}
 tr3_london_gunman_decide(t);
}


