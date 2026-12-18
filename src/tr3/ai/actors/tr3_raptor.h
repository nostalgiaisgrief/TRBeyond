/* Owned RaptorControl decision block 4612bd..4616b9. */
#ifndef TR3_RAPTOR_H
#define TR3_RAPTOR_H
typedef struct {
 int state,goal,required,max_turn,flags,mood,ahead,bite,distance,touch,hit,targeted;
 int enemy_lara,enemy_present,enemy_object,enemy_health,near_enemy,turn,tilt,damage,blood;
 uint32_t random;
} Tr3Raptor;
static void tr3_raptor_decide(Tr3Raptor *t){
 switch(t->state){
 case 1:
  t->flags&=~1;t->max_turn=0;
  if(t->required)t->goal=t->required;
  else if(t->flags&2){t->flags&=~2;t->goal=6;}
  else if((t->touch&0xff7c00) || (t->distance<0x538d1 && t->bite))t->goal=8;
  else if(t->bite && t->distance<0x240000)t->goal=4;
  else if(t->mood==2 && !t->targeted && t->ahead && !t->hit)t->goal=1;
  else t->goal=t->mood?3:2;
  break;
 case 2:
  t->flags&=~1;t->max_turn=364;
  if(t->mood)t->goal=1;
  else if(t->ahead && tr3_nav_random(&t->random)<128){t->required=6;t->goal=1;t->flags&=~2;}
  break;
 case 3:
  t->flags&=~1;t->max_turn=728;t->tilt=t->turn;
  if(t->touch&0xff7c00)t->goal=1;
  else if(t->flags&2){t->required=6;t->goal=1;t->flags&=~2;}
  else if(t->bite && t->distance<0x240000){if(t->goal==3)t->goal=tr3_nav_random(&t->random)<8192?1:7;}
  else if(t->ahead && t->mood!=2 && tr3_nav_random(&t->random)<128 && t->enemy_object!=354){t->required=6;t->goal=1;}
  else if(!t->mood || (t->mood==2 && !t->targeted && t->ahead))t->goal=1;
  break;
 case 4:case 7:case 8:
  t->max_turn=364;t->tilt=t->turn;
  if(t->flags&1)break;
  if(t->enemy_lara){
   if(!(t->touch&0xff7c00))break;
   t->flags|=1;t->damage=100;t->blood=1;
   /* Standing attacks test death BEFORE damage; running attacks after it. */
   if(t->enemy_health-(t->state==7?100:0)<=0)t->flags|=2;
   t->required=t->state==7?3:1;
  }else if(t->enemy_present && t->near_enemy){
   t->damage=25;t->blood=1;t->flags|=1;
   if((int16_t)(t->enemy_health-25)<=0)t->flags|=2;
  }
  break;
 }
}
#endif
