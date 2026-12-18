/* JOBY5A guards, root controller 40b600. Mesh selections are the literal
   masks used by that controller, not modes from another reconstruction. */
static void guard_pose(const Tr4GWorld *w,Tr4GPlayer *s,int offset,int state){
 int goal=s->goal;set_animation(w,s,w->object_animation[43]+offset);s->state=(int16_t)state;s->goal=(int16_t)goal;
}
static int guard_floor(const Tr4GWorld *w,const Tr4GPlayer *s,int angle,int distance){
 return tr4g_query(w,s->room,s->x+mul_shift(tr4g_sin(w,angle),distance,14),s->y,s->z+mul_shift(tr4g_cos(w,angle),distance,14)).floor;
}
static int guard_targetable(const Tr4GWorld *w,const Tr4GPlayer *s,const Tr4GPlayer *p,Tr4GAiInfo info){
 return info.distance<0x4000000&&seth_targetable(w,s,p,info,0);
}
static int guard_shoot(Tr4GWorld *w,Tr4GItem *i,Tr4GPlayer *p,Tr4GAiInfo info){
 if(!guard_targetable(w,&i->pose,p,info))return 0;
 int lateral=mul_shift(tr4g_sin(w,info.enemy_facing),p->speed,14);
 lateral=(int32_t)((uint32_t)lateral<<26)/300;
 int32_t distance=(int32_t)((uint32_t)info.distance+(uint32_t)lateral*lateral);
 if(distance<=0x4000000&&guide_random(w)<8192+(0x4000000-info.distance)/3276)p->health-=15;
 return 1;
}
void tr4g_pyramid_guard_tick(Tr4GWorld *w,Tr4GItem *i,Tr4GPlayer *lara){
 if(!i->active||i->hidden)return;
 tr4g_ground_creature_start(w,i);Tr4GGuide *g=&i->guide;if(!g->nav.nodes)return;
 Tr4GPlayer *s=&i->pose;int turn=0,tilt=0,body=0,pitch=0,head=0;
 if(i->trigger%1000){g->nav.flags|=8;g->max_turn=0;i->trigger=i->trigger/1000*1000;}
 int dx=mul_shift(tr4g_sin(w,s->yaw),942,14),dz=mul_shift(tr4g_cos(w,s->yaw),942,14);
 int floor1=tr4g_query(w,s->room,s->x+dx,s->y,s->z+dz).floor;
 int floor2=tr4g_query(w,s->room,s->x+2*dx,s->y,s->z+2*dz).floor;
 int floor3=tr4g_query(w,s->room,s->x+3*dx,s->y,s->z+3*dz).floor;
 int box=guide_box(w,s->room,s->x,s->z);
 int enemy_box=guide_box(w,lara->room,lara->x,lara->z);
 int jump2=box!=enemy_box&&s->y<floor1-384&&abs(s->y-floor2)<256;
 int jump3=box!=enemy_box&&s->y<floor1-384&&s->y<floor2-384&&abs(s->y-floor3)<256;
 if(i->aux[1]!=s->room){
  for(unsigned j=w->nitems;j>0;j--){Tr4GItem *other=&w->items[j-1];
   if(other->pose.room==s->room&&!other->hidden&&!other->removed&&(other->object==369||other->object==352)&&
      guide_box(w,other->pose.room,other->pose.x,other->pose.z)==box){g->local=(int16_t)(j-1);break;}
  }
  i->aux[1]=s->room;
 }
 if(i->pose.fall_override)i->pose.fall_override--;
 if(s->health<=0){
  s->health=0;g->nav.flags&=~8;
  int floor=tr4g_query(w,s->room,s->x,s->y,s->z).floor;g->floor=floor;
  if(s->state==32){s->gravity=1;g->nav.flags|=8;if(s->y>=floor){s->y=floor;s->gravity=s->fall=0;}}
  else if(s->state==35){s->goal=36;s->gravity=0;}
  else if(s->state==36){s->gravity=1;if(s->y>=floor){s->y=floor;s->gravity=s->fall=0;s->goal=37;}}
  else if(s->state==37)s->y=floor;
  else if(s->state>=18&&s->state<=20){guard_pose(w,s,59,35);s->speed=0;}
  else{guard_pose(w,s,45,32);g->nav.flags|=8;}
 }else{
  Tr4GItem *pickup=(unsigned)g->local<w->nitems?&w->items[g->local]:NULL;
  if(pickup&&(pickup->hidden||pickup->removed))pickup=NULL;
  Tr4GPlayer *enemy=pickup?&pickup->pose:lara;
  Tr4GAiInfo info=tr4g_guide_ai(w,i,enemy,enemy==lara,w->flip_status);
  Tr4GAiInfo player_info=pickup?tr4g_guide_ai(w,i,lara,1,w->flip_status):info;box=info.box;
  creature_mood(w,i,enemy,info,w->flip_status,0,enemy==lara&&lara->health<=0);
  turn=tr4g_creature_turn(w,i,g->max_turn);
  if(i->hit||(player_info.distance<0x100000&&abs(lara->y-s->y)<1024))g->flags|=1;
  int targetable=!pickup&&guard_targetable(w,s,lara,info),dodge_left=0,dodge_right=0;
  if(w->pistols.target==(int)(i-w->items)&&player_info.distance>942&&abs(player_info.angle)<10240){
   dodge_right=abs(guard_floor(w,s,s->yaw+14336,942)-s->y)<=256&&guard_floor(w,s,s->yaw+8192,942)+512<s->y;
   dodge_left=abs(guard_floor(w,s,s->yaw-14336,942)-s->y)<=256&&guard_floor(w,s,s->yaw-8192,942)+512<s->y;
  }
  int frame=s->frame-w->animations[s->animation].base;
  switch(s->state){
  case 0:
   g->nav.flags&=~24;g->attack=g->max_turn=0;head=info.angle>>1;
   if(info.ahead){body=head;pitch=info.xangle;}
   if(g->mesh_swap==0x880&&w->pistols.target==(int)(i-w->items)&&player_info.ahead&&player_info.distance>0x718e4)s->goal=4;
   else if(targetable&&i->aux[2]>0)s->goal=(int16_t)(g->mesh_swap==0x7fc010?31:(g->mesh_swap==0x7e0880||g->mesh_swap==0x880)?13:10);
   else if(jump2||jump3){guard_pose(w,s,55,33);s->goal=(int16_t)(jump3?38:33);g->nav.flags|=8;}
   else if(pickup&&info.distance<0x40000){s->goal=25;g->required=27;}
   else if(g->mesh_swap==0x7fc010&&i->aux[2]<1)s->goal=11;
   else if(g->flags&128){Tr4GQuery q=tr4g_query(w,s->room,s->x,s->y,s->z);s->goal=(int16_t)(q.ceiling!=q.floor-1536?1:g->mesh_swap==0x7fc800?18:g->mesh_swap==0x7fc010?11:13);}
   else if(dodge_left||dodge_right){g->max_turn=0;s->goal=(int16_t)(dodge_left?23:24);}
   else if(g->mesh_swap==0x7fc800)s->goal=12;
   else if(enemy->health>0&&info.distance<0x718e4){s->goal=(int16_t)(g->mesh_swap==0x7fc010?11:info.distance<0x40000?(guide_random(w)&1?17:16):15);}
   else s->goal=1;
   break;
  case 1:
   g->nav.flags&=~24;g->max_turn=1274;g->attack=0;if(player_info.ahead)head=player_info.angle;else if(info.ahead)head=info.angle;
   if(targetable&&i->aux[2]>0)s->goal=0;
   else if(jump2||jump3){g->max_turn=0;s->goal=0;}
   else if((g->flags&136)||(i->aux[2]<1&&g->mesh_swap!=0x7e0880&&g->mesh_swap!=0x880)||(info.ahead&&info.distance<0x40000))s->goal=0;
   else if(info.bite&&info.distance<0x718e4)s->goal=0;
   else if(info.bite&&info.distance<0x100000)s->goal=29;
   else if(dodge_left||dodge_right)s->goal=0;
   else if(g->mood==1&&!(g->flags&64)&&info.distance>0x100000)s->goal=2;
   break;
  case 2:
   if(info.ahead)head=info.angle;g->max_turn=2002;tilt=turn/2;
   if(i->object==43&&frame==11&&floor1==floor3&&abs(floor1-s->y)<384&&((abs(info.angle)<4096&&info.distance<0x900000)||floor2>=floor1+512)){s->goal=30;g->max_turn=0;}
   else if((targetable&&i->aux[2]>0)||jump2||jump3||(g->flags&128)||info.distance<0x5c0a4||(g->flags&64))s->goal=0;
   else if(info.distance<0x100000)s->goal=1;
   break;
  case 15:case 16:case 17:case 29:
   if(s->state==16&&info.distance<0x40000)s->goal=17;
   if(info.ahead){body=info.angle;pitch=info.xangle;}g->max_turn=0;
   if(s->state!=15||frame<12)s->yaw+=(int16_t)clamp(info.angle,-1274,1274);
   if(!g->attack&&(i->touch_bits&0x1c000)&&frame>13&&frame<21){lara->health-=120;g->attack=1;}
   if(s->frame==w->animations[s->animation].end-1)g->attack=0;break;
  case 31:
   g->max_turn=0;if(info.ahead){body=info.angle;pitch=info.xangle;}s->yaw+=(int16_t)clamp(info.angle,-1274,1274);
   s->goal=(int16_t)(targetable&&i->aux[2]>=1?14:0);break;
  case 19:{
   g->max_turn=g->attack=0;
   int hanging=(lara->state>74&&lara->state<80)||lara->state==82||lara->state==83;
   Tr4GQuery q=tr4g_query(w,s->room,s->x,s->y,s->z);
   if(player_info.ahead&&player_info.distance<0x718e4&&hanging)s->goal=21;
   else if(box!=g->nav.target&&(g->flags&128))s->goal=20;
   else if(q.ceiling!=q.floor-1536)s->goal=20;
   else{s->goal=22;g->nav.flags&=~24;}
   break;
  }
  case 20:{
   g->nav.flags|=24;g->attack=0;g->max_turn=1274;
   Tr4GQuery q=tr4g_query(w,s->room,s->x,s->y,s->z);
   if((box==g->nav.target||!(g->flags&128))&&q.ceiling==q.floor-1536)s->goal=19;
   if(player_info.ahead&&player_info.distance<0x718e4&&((lara->state>74&&lara->state<80)||lara->state==82||lara->state==83))s->goal=19;
   break;
  }
  case 21:
   g->max_turn=1274;
   if(!g->attack&&i->touch_bits){set_animation(w,lara,28);lara->state=lara->goal=28;lara->frame+=9;lara->gravity=1;lara->speed=2;lara->fall=1;lara->y+=192;lara->gun_status=0;g->attack=1;}break;
  case 14:
   if(info.ahead){body=info.angle;pitch=info.xangle;}s->yaw+=(int16_t)clamp(info.angle,-1274,1274);
   if(frame<13&&!(frame&1)){s->fall_override=1;i->aux[2]--;if(!guard_shoot(w,i,lara,info))s->goal=0;}break;
  case 10:if(frame==21)g->mesh_swap=0x7fc010;break;
  case 11:if(frame==20)g->mesh_swap=0x7fc800;break;
  case 13:if(frame==22)g->mesh_swap=0x7fc800;break;
  case 12:if(frame==12)g->mesh_swap=i->object==41?0x7e0880:0x880;break;
  case 8:g->max_turn=0;s->yaw+=(int16_t)clamp(info.angle,-2002,2002);if(player_info.distance<0x718e4||w->pistols.target!=(int)(i-w->items))s->goal=9;break;
  case 23:case 24:g->flags&=~1;g->max_turn=0;g->ai_bits|=1;break;
  case 26:if(i->aux[0]){if(info.distance<0x718e4){s->goal=28;g->local=-1;}}else if(pickup&&info.distance<0x40000)s->goal=27;else if(g->flags&1)s->goal=28;break;
  case 27:
   s->yaw+=(int16_t)clamp(info.angle,-2002,2002);
   if(frame==9&&pickup){if(pickup->object==369)s->health+=(int16_t)((i->object==41?25:35)/2);else i->aux[2]+=24;pickup->hidden=pickup->removed=1;pickup->status=3;pickup->active=0;pickup->flags|=0x8000;g->local=-1;}break;
  case 30:if(s->animation==w->object_animation[43]+4)s->yaw+=(int16_t)clamp(info.angle,-1274,1274);else if(frame==18)g->nav.flags|=8;break;
  case 33:case 38:if(i->aux[0]<0&&s->animation!=w->object_animation[43]+55)i->aux[0]+=2;break;
  case 44:if(!(guide_random(w)&127))s->goal=0;break;
  }
 }
 tr4g_creature_tilt(i,tilt);tr4g_creature_joint(i,0,body);tr4g_creature_joint(i,1,pitch);tr4g_creature_joint(i,2,head);
 if(i->aux[0]<0)s->x+=i->aux[0];
 int state=s->state;
 if(state>=38||state==33||state==20||state==32||state==30||state==44)tr4g_guide_move(w,i,box,turn,w->flip_status);
 else{
  int vault=tr4g_guide_vault(w,i,box,turn,w->flip_status);
  if(vault==2||vault==3||vault==4||vault==-3||vault==-4){g->max_turn=0;guard_pose(w,s,vault==2?64:vault==3?63:vault==4?62:vault==-3?66:65,vault==2?41:vault==3?40:vault==4?39:vault==-3?43:42);}
 }
 i->touch_bits=0;i->hit=0;
 if(i->status==2){s->health=-16384;i->active=0;i->flags|=0x8100;free(g->nav.nodes);g->nav.nodes=NULL;}
}
