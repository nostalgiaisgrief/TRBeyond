/* Owned AxeManControl 470687..470af6; no reconstructed source used. */
#ifndef TR3_TRIBESMAN_H
#define TR3_TRIBESMAN_H
typedef struct {int state,goal,required,max_turn,flags,mood,targeted,ahead,bite,distance,hit,touch,frame,turn,tilt,damage;uint32_t random;} Tr3Axe;
static void tr3_axe_decide(Tr3Axe *t){
#define RANDOM() tr3_nav_random(&t->random)
 switch(t->state){
 case 1:case 11:
  t->max_turn=728;t->flags=0;
  if(!t->mood){t->max_turn=0;if(RANDOM()<256)t->goal=2;break;}
  if(t->mood==2){t->goal=t->targeted || !t->ahead || t->hit?3:1;break;}
  if(t->state==1 && t->required){t->required=0;t->goal=11;break;}
  if(t->ahead && t->distance<0x718e4)t->goal=t->state==1?7:RANDOM()<2048?5:8;
  else if(t->state==11)t->goal=t->distance<0x400000?2:3;
  else if(t->ahead && t->distance<0x100000)t->goal=RANDOM()<16384?2:7;
  else t->goal=t->ahead && t->distance<0x400000?2:3;
  break;
 case 2:
  t->flags=0;t->tilt=(int16_t)t->turn>>3;t->max_turn=1638;
  if(!t->mood){t->max_turn=409;if(RANDOM()<256)t->goal=RANDOM()<8192?1:11;}
  else if(t->mood==2)t->goal=3;
  else if(t->ahead && t->distance<0x718e4)t->goal=RANDOM()<8192?1:11;
  else if(t->distance>0x400000)t->goal=3;
  break;
 case 3:
  t->flags=0;t->tilt=(int16_t)t->turn>>2;t->max_turn=1092;
  if(!t->mood){t->max_turn=273;if(RANDOM()<256)t->goal=RANDOM()<16384?1:11;}
  else if(t->mood==2 && !t->targeted && t->ahead)t->goal=11;
  else if(t->bite || t->distance<0x400000)t->goal=RANDOM()<16384?12:RANDOM()<8192?10:2;
  break;
 case 8:t->max_turn=728;t->goal=t->bite || t->distance<0x718e4?6:11;break;
 case 5:case 6:case 7:case 10:case 12:{
  static const unsigned char attacks[13][3]={{0},{0},{0},{0},{0},{2,12,8},{8,9,32},{19,28,8},{0},{0},{7,14,8},{0},{15,19,32}};
  t->required=1;t->max_turn=728;t->flags=(int16_t)t->frame;
  if((t->touch&0x2000) && t->frame>=attacks[t->state][0] && t->frame<=attacks[t->state][1])t->damage=attacks[t->state][2];
  break;
 }
 }
#undef RANDOM
}
#endif
