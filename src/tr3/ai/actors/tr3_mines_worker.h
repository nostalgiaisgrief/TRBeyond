/* Owned flamethrower worker decisions 4310f7..4315cf. */
typedef struct {int state,goal,flags,max_turn,mood,ai,ahead,distance,angle,pitch,lara_angle,targetable,enemy_lara,hurt,level,guard,head,torso,pitch_out,reset,flame,burn;uint32_t random;} Tr3MinesWorker;
static void tr3_mines_worker_decide(Tr3MinesWorker *s){
 int target=s->targetable && (!s->enemy_lara || s->hurt || s->level==19),close=target && s->distance<0x1000000;
 switch(s->state){
 case 1:s->head=s->lara_angle;s->flags=s->max_turn=0;
  if(s->ai&1){s->head=tr3_mines_guard_head(s->ai,&s->guard,&s->random);if(!(tr3_nav_random(&s->random)&255))s->goal=4;}
  else if((s->ai&4) || s->mood==2)s->goal=2;
  else if(target)s->goal=close?10:2;
  else if(!s->mood && s->ahead && !(tr3_nav_random(&s->random)&255))s->goal=4;
  else if(s->mood==1 || !(tr3_nav_random(&s->random)&255))s->goal=2;break;
 case 4:s->head=s->lara_angle;
  if(s->ai&1){s->head=tr3_mines_guard_head(s->ai,&s->guard,&s->random);if(!(tr3_nav_random(&s->random)&255))s->goal=1;}
  else if(close || s->mood)s->goal=1;else if(!(tr3_nav_random(&s->random)&255))s->goal=1;break;
 case 2:s->flags=0;s->max_turn=910;s->head=s->lara_angle;
  if(s->ai&1){s->state=s->goal=1;s->reset=1;}
  else if((s->ai&4) || s->mood==2)s->goal=2;
  else if(target)s->goal=close?1:9;
  else s->goal=!s->mood && s->ahead?1:2;break;
 case 10:case 9:s->flags=0;if(s->ahead){s->torso=s->angle;s->pitch_out=s->pitch;s->goal=close?(s->state==10?11:6):(s->state==10?1:2);}break;
 case 11:case 6:
  if(s->flags<40)s->flags=(int16_t)(s->flags+(s->flags>>2)+1);
  if(s->ahead){s->torso=s->angle;s->pitch_out=s->pitch;}
  s->goal=s->ahead && close?(s->state==11?11:6):(s->state==11?1:2);
  if(s->flags<40)s->flame=s->flags;else{s->flame=(tr3_nav_random(&s->random)&31)+12;s->burn=1;}break;
 }
}
