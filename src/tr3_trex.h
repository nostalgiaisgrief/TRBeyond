/* Owned TyrannosaurControl state block 470026..4704c1. */
#ifndef TR3_TREX_H
#define TR3_TREX_H
typedef struct {
 int state,goal,required,max_turn,flags,mood,ahead,bite,distance,touch,hit,targeted;
 int quiet,interest,frame,enemy_lara,enemy_present,enemy_object,enemy_near;
 int damage,blood,kill_lara,consume;uint32_t random;
} Tr3Trex;
static void tr3_trex_decide(Tr3Trex *t){
 switch(t->state){
 case 1:
  if(t->required)t->goal=t->required;
  else if(!t->mood || t->flags)t->goal=2;
  else if(t->mood==2){t->goal=t->targeted || !t->ahead || t->hit?3:tr3_nav_random(&t->random)<256?6:1;}
  else if(t->distance<0x225510 && t->bite){
   if(t->quiet)t->goal=7;
   else {int r=tr3_nav_random(&t->random);if(t->interest)t->goal=(r&1)?9:12;}
  }else t->goal=3;
  break;
 case 2:
  t->max_turn=364;
  if(t->mood || !t->flags)t->goal=1;
  else if(t->ahead && tr3_nav_random(&t->random)<256){t->required=6;t->goal=1;}
  break;
 case 3:
  t->max_turn=728;
  if((t->distance<0x1900000 && t->bite) || t->flags)t->goal=1;
  else if(t->mood!=2 && t->ahead && tr3_nav_random(&t->random)<256){t->required=6;t->goal=1;}
  else if(!t->mood || (t->mood==2 && !t->targeted && t->ahead))t->goal=1;
  break;
 case 7:
  t->max_turn=364;
  if(t->enemy_lara){if(t->touch&0x3000){t->damage=10000;t->blood=1;t->kill_lara=1;t->goal=8;t->max_turn=0;}}
  else if(t->enemy_present && t->frame==20 && t->enemy_near){if(t->enemy_object==179)t->consume=1;else{t->damage=50;t->blood=1;}}
  if(!(tr3_nav_random(&t->random)&3))t->required=2;
  break;
 case 12:
  t->max_turn=0;
  if(t->interest>0 && !t->frame){t->interest--;if(t->enemy_present && t->enemy_object==179){t->consume=1;t->interest=0;}}
  break;
 case 13:
  t->max_turn=0;
  if(!t->frame){if((tr3_nav_random(&t->random)&1) && t->interest && !t->quiet){t->goal=13;if(t->interest>0)t->interest--;}else t->goal=14;}
  break;
 case 9:
  t->max_turn=0;
  if(t->interest>0 && !t->frame){t->interest--;if(t->enemy_present && t->enemy_object==179){t->consume=1;t->interest--;}}
  t->goal=11;break;
 case 6:t->max_turn=0;break;
 case 8:t->max_turn=0;t->blood=1;break;
 }
}
#endif
