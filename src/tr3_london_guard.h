/* Owned object56, 45273d..452de5. Shot callback preserves post-shot RNG ordering. */
typedef struct {Tr3Mercenary v;int required,frame,crouch,hit,targeted,ai,reached,lara_distance,guard;} Tr3LondonGuard;
static void tr3_london_guard_decide(Tr3LondonGuard *g,int (*shot)(void *,uint32_t *),void *user){
 Tr3Mercenary *t=&g->v;int follow=(g->ai&16) && (g->reached || g->lara_distance>0x400000),r;
 switch(t->state){
 case 1:
  t->max_turn=0;t->head=t->lara_angle;
  if(t->animation_offset==17 || t->animation_offset==27 || t->animation_offset==28)t->yaw=(int16_t)(t->yaw+bounded(t->angle,-1820,1820));
  if(g->ai&1){t->head=0;if(!(g->ai&8)){r=tr3_nav_random(&t->random);if(r<256)g->guard|=6;else if(r<384)g->guard=(g->guard&~4)|2;else if(r<512)g->guard=(g->guard&~2)|4;t->head=(g->guard&6)==2?-16384:(g->guard&6)==4?16384:0;}t->goal=1;}
  else if(g->ai&4){t->goal=2;t->head=0;}
  else if((g->crouch && (g->targeted || g->hit)) || g->required==15)t->goal=15;
  else if(t->mood==2)t->goal=3;
  else if(t->targetable){if(t->distance>0x400000)t->goal=2;else{r=tr3_nav_random(&t->random);t->goal=r<8192?5:r<16384?7:11;}}
  else t->goal=!t->mood || follow?(t->ahead?1:2):3;
  break;
 case 2:
  t->max_turn=910;t->head=t->lara_angle;
  if(g->ai&4){t->goal=2;t->head=0;}
  else if(g->crouch && (g->targeted || g->hit)){g->required=15;t->goal=1;}
  else if(t->mood==2)t->goal=3;
  else if(t->targetable)t->goal=t->distance<=0x400000 || !t->zones_equal?1:12;
  else t->goal=t->mood?3:t->ahead?2:1;
  break;
 case 3:
  if(t->ahead)t->head=t->angle;t->max_turn=1820;t->tilt=t->turn/2;
  if(g->ai&1)t->goal=1;
  else if(g->crouch && (g->targeted || g->hit)){g->required=15;t->goal=1;}
  else if(t->mood!=2){if(t->targetable || follow)t->goal=1;else if(!t->mood)t->goal=2;}
  break;
 case 4:case 7:case 8:case 9:case 12:
  if(t->ahead){t->torso_yaw=t->angle;t->torso_pitch=t->pitch;}
  if(t->state==4?(t->animation_offset==12 || (t->animation_offset==1 && g->frame==10)):t->state==12?((t->animation_offset==18 && g->frame==17) || (t->animation_offset==19 && g->frame==6)):(g->frame==0 || (t->state!=7 && g->frame==11))){
   t->shoot++;if(!shot(user,&t->random)){if(t->state==4)g->required=1;else if(t->state==12)g->required=2;else t->goal=1;}
  }else if(g->hit && !(tr3_nav_random(&t->random)&3) && g->crouch){g->required=15;t->goal=1;}
  if(t->state==12 && t->distance<0x400000)g->required=2;
  break;
 case 5:
  if(t->ahead){t->torso_yaw=t->angle;t->torso_pitch=t->pitch;}if(g->required==1)t->goal=1;break;
 case 10:case 14:
  if(t->ahead){t->torso_yaw=t->angle;t->torso_pitch=t->pitch;}if(g->required==2)t->goal=2;
  if(g->frame==16){t->shoot++;if(!shot(user,&t->random))t->goal=2;}if(t->distance<0x400000)t->goal=2;break;
 case 16:
  if(t->ahead)t->head=t->angle;t->max_turn=0;
  t->goal=t->targetable?17:g->hit || !g->crouch || (t->ahead && !(tr3_nav_random(&t->random)&31))?20:19;break;
 case 17:
  if(t->ahead)t->torso_yaw=t->angle;t->max_turn=182;t->goal=t->targetable?18:16;break;
 case 18:
  if(t->ahead)t->torso_yaw=t->angle;
  if(!g->frame){t->shoot++;if(!shot(user,&t->random) || !(tr3_nav_random(&t->random)&7))t->goal=16;}break;
 case 19:
  if(t->ahead)t->head=t->angle;t->max_turn=910;
  if(t->targetable || g->hit || !g->crouch || (t->ahead && !(tr3_nav_random(&t->random)&31)))t->goal=16;break;
 }
}
