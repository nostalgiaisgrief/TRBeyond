/* The fourteen object-106 placements in Seth use control 40f030.
   They all target Lara. The original poison branch requires a later level. */
void tr4g_seth_creature_tick(Tr4GWorld *w,Tr4GItem *item,Tr4GPlayer *lara){
 if(!item->active||item->hidden||(item->flags&0x8000))return;
 tr4g_ground_creature_start(w,item);
 Tr4GGuide *creature=&item->guide;
 if(!creature->nav.nodes)return;
 Tr4GPlayer *pose=&item->pose;
 int turn=0,box=guide_box(w,pose->room,pose->x,pose->z);
 if(pose->health<=0){
  pose->health=0;
  if(pose->state!=6&&pose->state!=7)guide_animation(w,pose,w->object_animation[106],5,6);
 }else{
  Tr4GAiInfo info=tr4g_guide_ai(w,item,lara,1,w->flip_status);
  box=info.box;
  creature_mood(w,item,lara,info,w->flip_status,0,lara->health<=0);
  turn=tr4g_creature_turn(w,item,creature->max_turn);
  switch(pose->state){
  case 1:
   creature->max_turn=0;
   creature->attack=0;
   if(info.distance<=0x1c639&&info.bite){
    creature->max_turn=1092;
    pose->goal=(guide_random(w)&1)?4:5;
   }else if(info.distance>0x1c639||!info.ahead)pose->goal=2;
   break;
  case 2:
   creature->max_turn=1092;
   pose->goal=info.distance<0x1c639?1:3;
   break;
  case 3:
   creature->max_turn=1456;
   if(info.distance<0x1c639)pose->goal=1;
   break;
  case 4:case 5:{
   creature->max_turn=0;
   pose->yaw=(int16_t)(pose->yaw+clamp(info.angle,-1092,1092));
   int frame=pose->frame-w->animations[pose->animation].base;
   if(!creature->attack&&(item->touch_bits&0x1b00100)&&frame>20&&frame<32){
    lara->health=(int16_t)(lara->health-20);
    creature->attack=1;
   }
   break;
  }
  }
 }
 item->touch_bits=0;
 item->hit=0;
 tr4g_guide_move(w,item,box,turn,w->flip_status);
 if(item->status==2){
  pose->health=-16384;item->active=0;item->flags|=0x8100;
  free(creature->nav.nodes);creature->nav.nodes=NULL;
 }
}
