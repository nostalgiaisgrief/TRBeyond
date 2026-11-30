/* Owned PC TigerControl 46b850..46ba0a. */
#ifndef TR3_TIGER_H
#define TR3_TIGER_H
typedef struct {int state,goal,required,max_turn,flags,mood,targeted,ahead,bite,distance,enemy_speed,touch,damage;uint32_t random;} Tr3Tiger;
static void tr3_tiger_decide(Tr3Tiger *t){
 switch(t->state){
 case 1:
  t->max_turn=t->flags=0;
  if(t->mood==2){t->goal=t->targeted || !t->ahead?3:1;break;}
  /* The original overwrites its random roar request with WALK. Keep RNG. */
  if(!t->mood){tr3_nav_random(&t->random);t->goal=2;break;}
  if(t->bite && t->distance<0x1c639)t->goal=6;
  else if(t->bite && t->distance<0x100000){t->max_turn=546;t->goal=8;}
  else if(t->required)t->goal=t->required;
  else if(t->mood!=1 && tr3_nav_random(&t->random)<96)t->goal=5;
  else t->goal=3;
  break;
 case 2:
  t->max_turn=546;
  if(t->mood==2 || t->mood==1)t->goal=3;
  else if(tr3_nav_random(&t->random)<96){t->goal=1;t->required=5;}
  break;
 case 3:
  t->max_turn=1092;
  if(!t->mood || (t->flags && t->ahead))t->goal=1;
  else if(t->bite && t->distance<0x240000)t->goal=t->enemy_speed?7:1;
  else if(t->mood!=1 && tr3_nav_random(&t->random)<96){t->required=5;t->goal=1;}
  else if(t->mood==2 && !t->targeted && t->ahead)t->goal=1;
  t->flags=0;break;
 case 6:case 7:case 8:
  if(!t->flags && (t->touch&0x7fdc000)){t->damage=90;t->flags=1;}
  break;
 }
}
#endif
