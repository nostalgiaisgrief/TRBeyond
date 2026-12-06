/* 402a10 / 402a70. The bats in the Temple target Lara. */
void tr4g_horus_bat_tick(Tr4GWorld *w,Tr4GItem *i,Tr4GPlayer *lara){
 if(!i->active||i->hidden)return;
 tr4g_ground_creature_start(w,i);Tr4GGuide *g=&i->guide;if(!g->nav.nodes)return;
 Tr4GPlayer *s=&i->pose;int box=guide_box(w,s->room,s->x,s->z),turn=0,base=w->object_animation[90];
 if(s->health<=0){
  if(s->state==3){set_animation(w,s,base+1);s->state=s->goal=2;}
  else if(s->y<g->floor){set_animation(w,s,base+3);s->state=s->goal=4;s->speed=0;s->gravity=1;}
  else{s->y=g->floor;s->gravity=0;s->goal=5;}
 }else{
  Tr4GAiInfo info=tr4g_guide_ai(w,i,lara,1,w->flip_status);box=info.box;
  creature_mood(w,i,lara,info,w->flip_status,!!g->attack,lara->health<=0);
  turn=tr4g_creature_turn(w,i,3640);
  if(s->state==6){if(info.distance<0x1900000||i->hit||(g->flags&16))s->goal=1;}
  else if(s->state==3){
   if(!g->attack&&i->touch_bits){lara->health-=2;g->attack=1;}
   else{s->goal=2;g->mood=0;}
  }else if(s->state==2){
   if(info.distance<65536||!(guide_random(w)&63))g->attack=0;
   if(!g->attack&&i->touch_bits)s->goal=3;
  }
 }
 i->touch_bits=0;i->hit=0;tr4g_guide_move(w,i,box,turn,w->flip_status);
 if(i->status==2){s->health=-16384;i->active=0;i->flags|=0x8100;free(g->nav.nodes);g->nav.nodes=NULL;}
}
void tr4g_ahmet_tick(Tr4GWorld *w,Tr4GItem *i,Tr4GPlayer *lara){
 if(!i->active||i->hidden)return;
 tr4g_ground_creature_start(w,i);Tr4GGuide *g=&i->guide;if(!g->nav.nodes)return;
 if(i->trigger==1){i->trigger=0;return;}
 Tr4GPlayer *p=&i->pose;int base=w->object_animation[102],turn=0,head=0,box=guide_box(w,p->room,p->x,p->z);
 if(p->health<=0){
  if(p->state!=7){p->animation=(int16_t)(base+10);p->frame=w->animations[p->animation].base;p->state=7;lara->interaction=(int)(i-w->items);}
  else if(p->frame==w->animations[p->animation].end){p->frame--;return;}
  guide_random(w);guide_random(w);tr4g_sound_emit(w,150,p,0); /* Death light and fire loop at 40178b. */
 }else{
  Tr4GAiInfo info=tr4g_guide_ai(w,i,lara,1,w->flip_status);box=info.box;
  creature_mood(w,i,lara,info,w->flip_status,0,lara->health<=0);
  turn=tr4g_creature_turn(w,i,g->max_turn);if(info.ahead)head=info.angle;
  int distance=info.distance,frame=p->frame-w->animations[p->animation].base;
  switch(p->state){
  case 1:
   g->max_turn=g->attack=0;
   if(g->mood==0||g->mood==2)p->goal=info.ahead?1:3;
   else if(info.bite&&distance<0x718e4)p->goal=4;
   else if(abs(info.angle)<8192&&distance<0x190000)p->goal=(guide_random(w)&1)?5:6;
   else if(g->required)p->goal=g->required;
   else p->goal=info.ahead&&distance<0x640000?2:3;
   break;
  case 2:
   g->max_turn=910;
   if(info.bite&&distance<0x190000)p->goal=1;
   else p->goal=3;
   break;
  case 3:
   g->max_turn=1456;g->attack=0;
   if(g->mood==0||(g->mood==2&&info.ahead)||(info.bite&&distance<0x190000))p->goal=1;
   else if(distance<0x640000&&info.ahead&&abs(info.enemy_facing)>16384)p->goal=2;
   break;
  case 4:case 5:case 6:{
   g->max_turn=0;int state=p->state;
   if(state==4||(state==5&&p->animation==base+3)||(state==6&&p->animation==base+7))
    p->yaw=(int16_t)(p->yaw+clamp(info.angle,-910,910));
   if(state==5){
    if(p->animation==base+4&&frame>11&&!g->attack&&(i->touch_bits&0xc00)){lara->health-=120;g->attack=1;}
   }else if(state==4||p->animation!=base+7){
    if(frame>(state==4?7:21)&&!(g->attack&1)&&(i->touch_bits&0x3c000)){lara->health-=80;g->attack|=1;}
    else if(frame>(state==4?32:14)&&!(g->attack&2)&&(i->touch_bits&0xf00000)){lara->health-=80;g->attack|=2;}
   }
   break;
  }
  }
 }
 tr4g_creature_joint(i,0,head);
 tr4g_heavy_trigger(w,lara,floor_record_at(w,p->room,p->x,p->y,p->z),0);
 i->hit=0;i->touch_bits=0;tr4g_guide_move(w,i,box,turn,w->flip_status);
}
