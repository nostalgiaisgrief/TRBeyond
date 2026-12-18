/* t2goldorig.exe WolfControl 4431e0 / BearControl 40c850. */
int tr2_gold_decide(Tr2Object *o,Tr2Creature *c,const Tr2EnemyInfo *i,int lara_health,uint32_t touch,uint32_t *random,int *blood,int *tilt){
 Tr2Control *a=&o->pose.control;int damage=0;*blood=*tilt=0;
 if(o->id==36){
  if(a->health<=0)return 0;
  switch(a->current){
  case 1:a->goal=c->required?c->required:2;break;
  case 2:c->maximum_turn=364;if(c->mood){a->goal=5;c->required=0;}else if(enemy_random(random)<32){c->required=8;a->goal=1;}break;
  case 3:c->maximum_turn=910;*tilt=1;
   if(i->ahead && i->distance<0x240000){if(i->distance>0x120000 && (i->enemy_facing>16384 || i->enemy_facing< -16384)){c->required=5;a->goal=9;}else{a->goal=6;c->required=0;}}
   else if(c->mood==3 && i->distance<0x900000){c->required=5;a->goal=9;}else if(!c->mood)a->goal=9;break;
  case 5:c->maximum_turn=364;
   if(c->mood==2)a->goal=3;
   else if(i->distance<0x1d0f1 && i->bite)a->goal=12;
   else if(i->distance>0x900000)a->goal=3;
   else if(c->mood==1){if(!i->ahead || i->distance>0x240000 || (i->enemy_facing<16384 && i->enemy_facing> -16384))a->goal=3;}
   else if(enemy_random(random)<384){c->required=7;a->goal=9;}else if(!c->mood)a->goal=9;break;
  case 6:*tilt=1;if(!c->required && (touch&0x774f)){damage=50;*blood=1;c->required=3;}a->goal=3;break;
  case 8:if(c->mood==2 || i->zone==i->enemy_zone){c->required=9;a->goal=1;}else if(enemy_random(random)<32){c->required=2;a->goal=1;}break;
  case 9:if(c->required)a->goal=c->required;else if(c->mood==2)a->goal=3;else if(i->distance<0x1d0f1 && i->bite)a->goal=12;else if(c->mood==3)a->goal=5;else a->goal=c->mood?3:1;break;
  case 12:if(!c->required && (touch&0x774f) && i->ahead){damage=100;*blood=1;c->required=9;}break;
  }
 }else{
  int hit=(touch&0x2406c)!=0,dead=lara_health<=0;
  if(a->health<=0){
   switch(a->current){case 0:case 3:a->goal=1;break;case 1:c->attack=0;a->goal=9;break;case 2:a->goal=4;break;case 4:c->attack=1;a->goal=9;break;case 9:if(c->attack && hit){damage=200;c->attack=0;}break;}
  }else{
   if(a->flags&16)c->attack=1;
   switch(a->current){
   case 0:c->maximum_turn=364;if(dead && hit && i->ahead)a->goal=1;else if(c->mood){a->goal=1;if(c->mood==2)c->required=0;}else if(enemy_random(random)<80){c->required=5;a->goal=1;}break;
   case 1:if(dead)a->goal=i->bite && i->distance<0x90000?8:0;else a->goal=c->required?c->required:c->mood?3:0;break;
   case 2:if(c->attack){c->required=0;a->goal=4;}else if(i->ahead && hit)a->goal=4;else if(c->mood==2){c->required=0;a->goal=4;}else if(!c->mood || enemy_random(random)<80){c->required=5;a->goal=4;}else if(i->distance>0x400000 || enemy_random(random)<1536){c->required=1;a->goal=4;}break;
   case 3:c->maximum_turn=910;if(hit)damage=3;
    if(!c->mood || dead)a->goal=1;else if(i->ahead && !c->required){if(!c->attack && i->distance<0x400000 && enemy_random(random)<768){c->required=4;a->goal=1;}else if(i->distance<0x100000)a->goal=6;}break;
   case 4:if(c->attack){c->required=0;a->goal=1;}else if(c->required)a->goal=c->required;else if(!c->mood || c->mood==2)a->goal=1;else a->goal=i->bite && i->distance<0x57e40?7:2;break;
   case 6:if(!c->required && hit){damage=200;*blood=1;c->required=1;}break;
   case 7:if(!c->required && hit){damage=400;c->required=4;}break;
   }
  }
 }return damage;
}
static void gold_animal_tick(const Tr2Level *l,Tr2World *w,int index,Tr2Actor *lara){
 Tr2Object *o=w->objects+index;Tr2Actor *a=&o->pose;Tr2Creature *c=w->creatures+index;
 Tr2EnemyInfo info={0};int box=box_at(l,a),enemy_box,turn=0,head=0,blood,tilt;
 if(a->control.health>0){
  if(!tr2_enemy_info(l,&c->lot,a,lara,0,&info,&box,&enemy_box))return;
  if(info.ahead)head=info.angle;
  tr2_enemy_target(l,c,a,lara,box,enemy_box,o->id==37,info.distance,&w->random_state);
  turn=tr2_creature_turn(a,c->target[0],c->target[2],c->maximum_turn);
 }else if(o->id==37)turn=tr2_creature_turn(a,c->target[0],c->target[2],182);
 else if(a->control.current!=11){const uint8_t *m=tr2_model(l,36);tr2_set_animation(l,a,tr2_u16(m+16)+20+enemy_random(&w->random_state)/11000,0);a->control.current=11;}
 uint32_t touch=tr2_object_overlap(l,a,lara,100)?tr2_touch(l,a,o->id,lara,0):0;
 int damage=tr2_gold_decide(o,c,&info,lara->control.health,touch,&w->random_state,&blood,&tilt);
 if(damage && !tr2_invincible(l,lara)){
  lara->control.health=tr2_word(lara->control.health-damage);lara->control.flags|=16;
  if(blood)bite_blood(l,w,o,o->id==36?6:14,0,o->id==36?-14:96,o->id==36?174:335);
 }
 if(o->id==36){if(a->control.current==8)head=0;int d=tr2_word((tilt?turn*4:0)-a->control.roll);if(d>546)d=546;else if(d< -546)d=-546;a->control.roll=tr2_word(a->control.roll+d);}
 c->head=tr2_creature_head(c->head,head);a->move_angle=a->yaw;
 tr2_creature_move(l,o,&c->lot,box,turn,341,c->target[1]);
 if(o->status==2)tr2_enemy_finish(w,index);a->control.flags&=(uint16_t)~16u;
}

