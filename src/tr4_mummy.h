/* Owned tomb4.exe: InitialiseMummy 40a930, MummyControl 40a9d0.
   Ordinary placed mummies target Lara. Their undead registration prevents
   pistol damage, but hits can interrupt them and collapsed mummies revive. */
void tr4g_mummy_tick(Tr4GWorld *w,Tr4GItem *i,Tr4GPlayer *lara){
 if(!i->active||i->hidden)return;
 tr4g_ground_creature_start(w,i);Tr4GGuide *g=&i->guide;if(!g->nav.nodes)return;
 Tr4GPlayer *s=&i->pose;int base=w->object_animation[47],turn=0,head=0,body=0,pitch=0;
 Tr4GAiInfo info=tr4g_guide_ai(w,i,lara,1,w->flip_status);
 if(i->hit&&info.distance<0x900000&&s->state!=7&&s->state!=5&&s->state!=8){
  int goal=s->goal;
  int heavy=0; /* This host currently equips dual pistols. */
  if(!(guide_random(w)&3)&&heavy){set_animation(w,s,base+10);s->state=7;s->yaw+=info.angle;g->max_turn=0;}
  else if(!(guide_random(w)&7)||heavy){int running=s->state==3||s->state==4;set_animation(w,s,base+(running?20:3));s->state=(int16_t)(running?6:5);s->yaw+=info.angle;}
  s->goal=(int16_t)goal;
 }else{
  creature_mood(w,i,lara,info,w->flip_status,0,lara->health<=0);
  turn=tr4g_creature_turn(w,i,g->max_turn);
  if(info.ahead){head=body=info.angle>>1;pitch=info.xangle;}
  switch(s->state){
  case 0:g->max_turn=0;if(info.distance<0x100000||i->trigger>=0)s->goal=2;break;
  case 1:
   g->attack=g->max_turn=0;
   if(info.distance>0x40000&&info.distance<0x3100000)s->goal=2;
   else if(info.distance<0x40000)s->goal=10;
   else{s->goal=1;head=body=pitch=0;if(i->trigger> -100&&i->trigger<0)i->trigger++;}
   break;
  case 2:
   if(i->trigger==1){g->max_turn=0;if(s->frame==w->animations[s->animation].end)i->trigger=0;}
   else{g->max_turn=1274;if(info.distance<0x900000)s->goal=3;else if(info.distance>0x3100000)s->goal=1;}
   break;
  case 3:
   g->attack=0;g->max_turn=1274;
   if(info.distance<0x40000)s->goal=1;
   else if(info.distance>0x900000&&info.distance<0x3100000)s->goal=2;
   else if(info.distance>0x3100000)s->goal=1;
   else if(info.distance<0x718e4)s->goal=4;
   break;
  case 8:
   g->max_turn=0;s->health=0;head=body=pitch=0;
   if(info.distance<0x100000||!(guide_random(w)&127)){s->goal=9;s->health=15;}break;
  case 4:case 10:
   g->max_turn=0;s->yaw+=(int16_t)clamp(info.angle,-1274,1274);
   if(!g->attack&&(i->touch_bits&0x4800)&&s->frame>w->animations[s->animation].base+13&&s->frame<w->animations[s->animation].base+22){lara->health-=100;g->attack=1;}
   break;
  }
 }
 tr4g_creature_tilt(i,0);tr4g_creature_joint(i,0,head);tr4g_creature_joint(i,1,body);tr4g_creature_joint(i,2,pitch);
 tr4g_guide_move(w,i,info.box,turn,w->flip_status);i->touch_bits=0;i->hit=0;
 if(i->status==2){s->health=-16384;i->active=0;i->flags|=0x8100;free(g->nav.nodes);g->nav.nodes=NULL;}
}
