/* Jackal control 4058b0, initial pose 405820, death table 4ad100.
   JOBY5A places six ordinary Lara-targeting jackals (no AI marker variants). */
void tr4g_pyramid_jackal_tick(Tr4GWorld *w,Tr4GItem *i,Tr4GPlayer *lara){
 if(!i->active||i->hidden)return;
 tr4g_ground_creature_start(w,i);Tr4GGuide *g=&i->guide;if(!g->nav.nodes)return;
 Tr4GPlayer *s=&i->pose;int base=w->object_animation[91],turn=0,head=0,pitch=0,roll=0;
 int box=guide_box(w,s->room,s->x,s->z);
 if(s->health<=0){
  if(s->animation==base+1)s->health=16;
  else if(s->state!=11){static const int death[]={20,21,22,20};int goal=s->goal;set_animation(w,s,base+death[guide_random(w)&3]);s->state=11;s->goal=(int16_t)goal;}
 }else{
  Tr4GAiInfo info=tr4g_guide_ai(w,i,lara,1,w->flip_status);box=info.box;
  if(info.ahead){head=info.angle;pitch=info.xangle;}
  creature_mood(w,i,lara,info,w->flip_status,0,lara->health<=0);
  if(g->mood==0)g->max_turn>>=1;
  turn=tr4g_creature_turn(w,i,g->max_turn);roll=turn*4;
  int random=guide_random(w),frame=s->frame-w->animations[s->animation].base;
  switch(s->state){
  case 0:case 8:
   head=pitch=0;
   if(g->mood){s->goal=1;break;}
   g->max_turn=0;if(++g->attack>300&&random<128)s->goal=1;break;
  case 1:case 9:
   if(s->state==9&&g->required){s->goal=g->required;break;}
   g->max_turn=0;
   if(s->state==9&&random<128){s->goal=1;break;}
   if(g->mood==2){s->goal=9;g->required=3;}
   else if(!g->mood){
    g->attack=0;g->max_turn=182;
    if(random<4096)s->goal=s->state==1?2:1;
    else if(!(random&31))s->goal=7;
   }else{s->goal=s->state==1?9:s->goal;g->required=3;}
   break;
  case 2:g->max_turn=546;s->goal=!g->mood&&random<256?1:5;break;
  case 3:
   g->max_turn=1092;
   if(g->mood==2){if(w->pistols.target!=(int)(i-w->items)&&info.ahead)s->goal=9;}
   else if(!g->mood)s->goal=9;
   else if(info.bite&&info.distance<0x100000)s->goal=6;
   else if(info.distance<0x240000){g->required=5;s->goal=9;}
   break;
  case 5:
   g->max_turn=546;
   if(!g->mood)s->goal=9;
   else if(g->mood==2)s->goal=3;
   else if(info.bite&&info.distance<0x1c639){s->goal=12;g->required=5;}
   else if(info.distance>0x240000||i->hit)s->goal=3;
   break;
  case 6:
   if(info.bite&&(i->touch_bits&0x6648)&&frame>=4&&frame<=14)lara->health-=20;
   s->goal=3;break;
  case 12:
   if(info.bite&&(i->touch_bits&0x48)&&((frame>=9&&frame<=12)||(frame>=22&&frame<=25)))lara->health-=10;
   break;
  case 7:head=pitch=0;break;
  }
 }
 tr4g_creature_tilt(i,0);tr4g_creature_joint(i,0,head);tr4g_creature_joint(i,1,pitch);tr4g_creature_joint(i,2,roll);
 i->touch_bits=0;i->hit=0;tr4g_guide_move(w,i,box,turn,w->flip_status);
 if(i->status==2){s->health=-16384;i->active=0;i->flags|=0x8100;free(g->nav.nodes);g->nav.nodes=NULL;}
}
