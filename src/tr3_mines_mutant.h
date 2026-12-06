/* Owned RX-Tech mutant decisions 4632ac..46345c. */
typedef struct {int state,goal,required,flags,max_turn,mood,ai,ahead,distance,angle,pitch,frame,targetable,guard,head,torso,pitch_out,yaw_delta,gas;uint32_t random;} Tr3MinesMutant;
static int tr3_mines_guard_head(int ai,int *guard,uint32_t *random){
 if(ai&8)return 0;int r=tr3_nav_random(random);if(r<256)*guard|=6;else if(r<384)*guard=(*guard&~4)|2;else if(r<512)*guard=(*guard&~2)|4;return (*guard&6)==2?-16384:(*guard&6)==4?16384:0;
}
static void tr3_mines_mutant_decide(Tr3MinesMutant *s){
 switch(s->state){
 case 0:s->max_turn=s->flags=0;s->head=s->angle;
  if(s->ai&1){s->head=tr3_mines_guard_head(s->ai,&s->guard,&s->random);s->goal=0;}
  else if(s->ai&4){s->goal=1;s->head=0;}
  else if(s->mood==2)s->goal=1;
  else if(s->targetable && s->distance<0x400000)s->goal=2;
  else s->goal=s->required?s->required:1;break;
 case 1:s->max_turn=546;if(s->ahead)s->head=s->angle;
  if(s->ai&4){s->goal=1;s->head=0;}else if(s->targetable && s->distance<0x400000)s->goal=0;break;
 case 2:s->yaw_delta=s->angle< -546?-546:s->angle>546?546:s->angle;
  if(s->ahead){s->torso=s->angle>>1;s->pitch_out=s->pitch;}
  if(s->frame>=35 && s->frame<=58){if(s->flags<24)s->flags=(int16_t)(s->flags+3);s->gas=s->flags>=24?(tr3_nav_random(&s->random)&15)+8:s->flags;}break;
 }
}
