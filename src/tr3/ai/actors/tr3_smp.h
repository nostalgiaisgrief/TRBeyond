/* Owned SMG guard 45ad48..45b1ce; common burst cadence matches Mercenary. */
static void tr3_smp_decide(Tr3Mercenary *t,int ai,int reached,int lara_distance,int *guard){
 int follow=(ai&16) && (reached || lara_distance>0x400000);
 if((t->state==1 || t->state==4) && (ai&1)){
  t->flags=t->max_turn=0;if(t->state==1 && t->animation_offset==17)t->yaw=(int16_t)(t->yaw+bounded(t->angle,-1820,1820));
  t->head=0;if(!(ai&8)){int r=tr3_nav_random(&t->random);if(r<256)*guard|=6;else if(r<384)*guard=(*guard&~4)|2;else if(r<512)*guard=(*guard&~2)|4;t->head=(*guard&6)==2?-16384:(*guard&6)==4?16384:0;}
  if(!(tr3_nav_random(&t->random)&255))t->goal=t->state==1?4:1;return;
 }
 if((t->state==1 || t->state==2) && (ai&4)){t->flags=0;t->max_turn=t->state==1?0:910;t->head=t->state==1?t->lara_angle:0;t->goal=2;if(t->state==1 && t->animation_offset==17)t->yaw=(int16_t)(t->yaw+bounded(t->angle,-1820,1820));return;}
 int previous_goal=t->goal;tr3_mercenary_decide(t);
 if(t->state==1){if(ai&4){t->goal=2;return;}if(t->mood==2 || t->targetable)return;t->goal=!t->mood || follow?1:t->distance>0x400000?3:2;}
 if(t->state==2){if(ai&4){t->goal=2;t->head=0;}else if(t->mood==2)t->goal=3;else if((ai&1) || follow)t->goal=1;}
 if(t->state==3){t->goal=previous_goal;if((ai&1) || follow)t->goal=2;else if(t->mood!=2){if(t->targetable)t->goal=2;else if(!t->mood)t->goal=2;else if(t->mood==3 && !(ai&16) && t->distance<0x400000)t->goal=2;}}
}
