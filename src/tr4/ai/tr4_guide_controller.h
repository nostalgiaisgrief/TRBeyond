/* Angkor Von Croy controller, root 4195e0. */
void tr4g_guide_start(Tr4GWorld *w,Tr4GItem *item){
 Tr4GGuide *g=&item->guide;Tr4GNav *n=&g->nav;Tr4GPlayer *p=&item->pose;
 if(n->nodes)return;
 n->nodes=calloc(w->nboxes,sizeof *n->nodes);if(!n->nodes)return;
 item->active=item->status=1;g->ai_bits=16;
 n->type=3;n->step=1024;n->drop=-1024;n->block=0x4000;n->flags=3;tr4g_nav_reset(w,n);
 guide_zone_list(w,item,guide_box(w,p->room,p->x,p->z));p->health=15;
 for(uint32_t j=0;j<w->nai_markers;j++){Tr4GAiMarker *m=&w->ai_markers[j];if(m->object<403&&m->room==p->room&&m->x==p->x&&m->z==p->z){g->sequence=m->sequence;m->room=255;}}
}
static void guide_pose_at_marker(Tr4GPlayer *p,const Tr4GAiMarker *m){p->x=m->x;p->y=m->y;p->z=m->z;p->yaw=m->yaw;p->pitch=p->roll=0;}
static void guide_animation(const Tr4GWorld *w,Tr4GPlayer *p,int base,int offset,int state){p->animation=(int16_t)(base+offset);p->frame=w->animations[p->animation].base;p->state=(int16_t)state;}
void tr4g_guide_tick(Tr4GWorld *w,Tr4GItem *item,Tr4GPlayer *lara,unsigned input){
 Tr4GGuide *g=&item->guide;Tr4GNav *n=&g->nav;Tr4GPlayer *p=&item->pose;Tr4GTutorial *t=&w->tutorial;
 if(!n->nodes||(item->flags&0x8000))return;
 int base=0;for(uint32_t j=0;j<w->nitems;j++)if(w->seeds[j].object==39){base=w->seeds[j].animation;break;}
 int flipped=w->flip_status;
 int sx=mul_shift(tr4g_sin(w,p->yaw),808,14),sz=mul_shift(tr4g_cos(w,p->yaw),808,14),floors[3];
 for(int j=0;j<3;j++)floors[j]=tr4g_query(w,p->room,p->x+sx*(j+1),p->y,p->z+sz*(j+1)).floor;
 int short_jump=p->y<floors[0]-384&&p->y<floors[1]+256&&p->y>floors[1]-256;
 int long_jump=p->y<floors[0]-384&&p->y<floors[1]-384&&p->y<floors[2]+256&&p->y>floors[2]-256;
 if(!g->has_marker||g->marker.object!=402)tr4g_guide_ai_marker(w,item,402,flipped);
 else if(abs(g->marker.x-p->x)<640&&abs(g->marker.y-p->y)<640&&abs(g->marker.z-p->z)<640)g->flags|=8;
 Tr4GItem *enemy=NULL;if((int8_t)t->progress<=g->sequence){int nearest=INT_MAX;for(uint32_t j=0;j<w->nitems;j++){Tr4GItem *other=&w->items[j];if(other==item||other->object==39||!other->active||!other->guide.nav.nodes)continue;int dx=other->pose.x-p->x,dz=other->pose.z-p->z;if(abs(dx)>5120||abs(dz)>5120)continue;int distance=dx*dx+dz*dz;if(distance<nearest){nearest=distance;enemy=other;g->flags&=~8;g->local=0;}}}
 Tr4GAiMarker aim=g->marker,*m=&aim;Tr4GPlayer target={0};
 if(g->has_marker){target.x=m->x;target.y=m->y;target.z=m->z;target.yaw=m->yaw;target.room=m->room;}else target=*lara;
 if(enemy){target=enemy->pose;m->x=target.x;m->y=target.y;m->z=target.z;m->yaw=target.yaw;m->room=target.room;m->flags=(int16_t)enemy->flags;}
 int savedx=p->x,savedz=p->z,savedroom=p->room;
 if(p->animation==base+36||p->animation==base+52){p->x+=sx;p->z+=sz;Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);p->room=(int16_t)q.room;if(p->frame==w->animations[p->animation].base+1)guide_zone_list(w,item,guide_box(w,p->room,p->x,p->z));}
 Tr4GAiInfo info=tr4g_guide_ai(w,item,&target,!g->has_marker&&!enemy,flipped);p->x=savedx;p->z=savedz;p->room=(int16_t)savedroom;
 guide_mood(w,item,&target,info,flipped);
 Tr4GAiInfo li=info;
 if(g->has_marker||enemy){int dx=lara->x-p->x,dz=lara->z-p->z;li.angle=(int16_t)(-target_angle(w,dz,dx)-p->yaw);li.ahead=li.angle> -16384&&li.angle<16384;li.distance=abs(dx)>32000||abs(dz)>32000?INT_MAX:dx*dx+dz*dz;int ax=abs(dx),az=abs(dz);li.xangle=(int16_t)-target_angle(w,ax>az?ax+az/2:az+ax/2,p->y-lara->y);}
 li.bite=li.angle> -6144&&li.angle<6144&&li.distance<0x100000;
 int turn=tr4g_creature_turn(w,item,g->max_turn),seq=g->sequence,sp=(int8_t)t->speech_progress,progress=(int8_t)t->progress;
 if(seq==43&&w->secrets>7){g->flags&=~8;g->has_marker=0;g->sequence=53;t->progress=53;seq=53;} /* 419aa8 */
 if((sp==9||sp==10)&&seq==11)t->speech_progress=11;
 else if(sp==10&&seq==12&&(g->once||(lara->animation==90&&lara->frame==w->animations[90].end))){t->speech_progress=12;g->once=1;}
 else if(sp==43&&(seq==43||seq==53))t->speech_progress=t->progress=(uint8_t)seq;
 else if(progress==43&&(seq==44||seq==54))t->progress=(uint8_t)seq;
 sp=(int8_t)t->speech_progress;progress=(int8_t)t->progress;
 if(seq>=0&&seq<61&&!t->completed[seq]&&(((g->flags&8)&&sp==seq&&w->guide_tracks[seq]!=-1)||item->trigger>0||(sp>=seq&&sp<61&&!t->completed[sp]&&w->guide_tracks[sp]!=-1))){
  tr4g_creature_joint(item,0,li.angle>>1);tr4g_creature_joint(item,1,li.xangle>>1);tr4g_creature_joint(item,2,li.angle>>1);tr4g_creature_joint(item,3,li.xangle>>1);tr4g_guide_speech(w,item,lara,input);return;
 }
 int head=0,torso=0,pitch=0,tilt=0,advance=0,heavy=0,frame=p->frame-w->animations[p->animation].base;
 switch(p->state){
 case 1:
  n->flags&=~24;g->attack=0;g->max_turn=0;head=info.angle>>1;if(info.ahead){torso=head;pitch=info.xangle>>1;}
  if(g->required){p->goal=g->required;break;}
  if(g->local==2){int diff=(int)m->yaw-p->yaw;if(diff< -1024)p->goal=35;else if(diff>1024)p->goal=22;else {g->local=0;if(!m->flags)advance=1;}break;}
  if(progress<seq&&(g->flags&8)){p->goal=1;break;}
  if(enemy){if(info.distance<0x900000&&(g->mesh_swap&0x40080)){p->goal=6;break;}if(info.distance<0x100000){if(info.bite)p->goal=31;else if(target.health>0&&info.ahead&&abs(target.y-p->y+512)<512)p->goal=21;break;}if(info.distance>0x64000){p->goal=2;break;}}
  if(g->flags&8){
   if(info.distance>0x4000&&m->flags&&g->local!=6){g->required=(int16_t)(info.ahead?36:37);break;}
   int act=progress>seq||(m->flags&&(sp==seq||(seq>=0&&seq<61&&w->guide_tracks[seq]==-1&&progress==seq&&li.distance<0x900000)));
   if(!act){
    if(m->flags&&li.distance>=0x900000){p->goal=1;break;}
    if(!g->local){if(li.angle>1024)p->goal=35;else if(li.angle< -1024)p->goal=22;else g->local=1;}
    else if(g->local==1){if(!(guide_random(w)&15))p->goal=(int16_t)(li.distance<0x900000?14:13);else g->local=0;}
    else advance=1;break;
   }
   switch(m->flags){
   case 0:case 32:case 48:heavy=1;break;
   case 2:guide_animation(w,p,base,37,29);guide_pose_at_marker(p,m);advance=1;break;
   case 4:guide_animation(w,p,base,36,26);n->flags|=8;guide_pose_at_marker(p,m);advance=1;break;
   case 8:p->goal=20;break;
   case 10:p->goal=7;break;
   case 12:g->max_turn=0;guide_animation(w,p,base,22,15);p->goal=(int16_t)(long_jump?16:15);guide_pose_at_marker(p,m);n->flags|=8;advance=1;break;
   case 34:if(progress>seq)advance=2;else p->goal=32;break;
   case 36:if(progress>seq)advance=1;else p->goal=1;break;
   case 40:if(g->local!=6){p->goal=34;guide_pose_at_marker(p,m);}else p->goal=3;break;
   case 255:advance=1;break;
   }break;
  }
  if(li.bite){p->goal=1;break;}
  if(g->flags&0x80){Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);p->goal=(int16_t)(q.ceiling==q.floor-1536?((g->mesh_swap&0x40080)?4:6):2);break;}
  if((info.distance>0x64000&&li.distance<0x1900000)||progress>=seq)p->goal=2;
  break;
 case 2:
  n->flags&=~24;g->max_turn=1092;if(li.ahead)head=li.angle;else if(info.ahead)head=info.angle;
  if(g->required)p->goal=g->required;
  else if((progress<seq&&li.distance>0x1900000)||li.bite||(g->flags&0x80))p->goal=1;
  else if(g->flags&8){if(m->flags==32)heavy=1;else p->goal=1;}
  else if(enemy&&(info.distance<0x200000||(!(g->mesh_swap&0x40080)&&info.distance<0x900000)))p->goal=1;
  else if(info.distance<0x64000&&m->flags!=32)p->goal=1;
  else if(info.distance>0x900000&&progress>=seq)p->goal=3;break;
 case 3:
  if(info.ahead)head=info.angle;if(!frame){n->flags&=~8;g->max_turn=1456;}tilt=turn>>1;
  if(g->local==6){g->max_turn=0;p->goal=16;}
  else if(progress<seq||short_jump||li.bite||(g->flags&0x80))p->goal=1;
  else if(g->flags&8){if(m->flags==32)heavy=1;else if(info.distance>=512)p->goal=1;else if(m->flags==40){g->max_turn=0;p->yaw=m->yaw;p->goal=16;g->local=6;}}
  else if(info.distance<0x64000&&m->flags!=32&&m->flags!=40)p->goal=1;break;
 case 4:{g->max_turn=0;if(info.box!=n->target&&(g->flags&0x80))p->goal=5;else {Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);if(q.ceiling==q.floor-1536)p->goal=1;}break;}
 case 5:{n->flags|=24;g->max_turn=1092;if(info.box==n->target||!(g->flags&0x80)){Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);if(q.ceiling==q.floor-1536)p->goal=4;}break;}
 case 6:if(frame==28){if(g->mesh_swap&0x40080)g->mesh_swap&=~0x40080u;else g->mesh_swap|=0x40080;}break;
 case 7:if(!frame){guide_pose_at_marker(p,m);if(seq==6){g->max_turn=0;guide_animation(w,p,base,22,15);p->goal=16;n->flags|=8;}advance=1;}break;
 case 16:if(p->animation==base+25||frame>5)n->flags|=8;else if(short_jump)p->goal=15;if(g->local==6)p->goal=33;break;
 case 20:if(!frame)guide_pose_at_marker(p,m);else if(frame==120)heavy=1;break;
 case 22:case 35:g->max_turn=0;p->yaw=(int16_t)(p->yaw+clamp(g->local?(int16_t)(m->yaw-p->yaw):li.angle,-512,512));break;
 case 27:n->flags|=8;g->max_turn=0;if(g->flags&8){p->goal=30;advance=1;}else p->goal=28;break;
 case 28:n->flags|=8;g->max_turn=0;break;
 case 31:case 21:
  if(info.ahead){head=torso=info.angle>>1;pitch=info.xangle>>1;}g->max_turn=0;p->yaw=(int16_t)(p->yaw+clamp(info.angle,-1092,1092));
  if(p->state==31&&g->has_marker&&m->flags==6&&frame>21){g->attack=1;heavy=1;}
  else if(enemy&&!g->attack&&frame>(p->state==31?15:20)&&frame<(p->state==31?26:45)&&abs(target.x-p->x)<512&&abs(target.z-p->z)<512&&abs(target.y-p->y+(p->state==31?0:768))<=512){enemy->pose.health=(int16_t)(enemy->pose.health-(p->state==31?20:40));enemy->hit=1;g->attack=1;}break;
 case 32:
  if(info.ahead){head=torso=info.angle>>1;pitch=info.xangle;}g->max_turn=0;p->yaw=(int16_t)(p->yaw+clamp(info.angle,-1092,1092));
  if(p->animation==base+47){if(!frame)advance=1;}else if(!(guide_random(w)&31)){p->goal=1;advance=1;}break;
 case 33:p->goal=2;g->required=3;g->local=0;if(p->animation==base+52&&!frame)advance=1;break;
 case 34:g->local=6;break;
 case 36:case 37:{
  g->max_turn=0;int dx=m->x-p->x,dy=m->y-p->y,dz=m->z-p->z;int distance=(int)sqrt((double)dx*dx+(double)dy*dy+(double)dz*dz);
  if(distance<=15){p->x=m->x;p->y=m->y;p->z=m->z;}else {p->x+=dx*15/distance;p->y+=dy*15/distance;p->z+=dz*15/distance;}
  p->yaw=(int16_t)(p->yaw+clamp((int16_t)(m->yaw-p->yaw),-512,512));break;
 }
 }
 if(heavy){tr4g_heavy_trigger(w,lara,floor_record_at(w,m->room,m->x,m->y,m->z),0);advance=1;}
 if(advance){g->flags&=~8;g->has_marker=0;g->sequence=(int16_t)(g->sequence+advance);}
 tr4g_creature_tilt(item,tilt);tr4g_creature_joint(item,0,torso);tr4g_creature_joint(item,1,pitch);tr4g_creature_joint(item,2,head);tr4g_creature_joint(item,3,pitch);
 if(p->state<15&&p->state!=5){
  int result=tr4g_guide_vault(w,item,info.box,turn,flipped),offset=-1,state=0;
  switch(result){case 2:offset=29;state=19;break;case 3:offset=28;state=18;break;case 4:offset=27;state=17;break;case -2:offset=42;state=23;break;case -3:offset=41;state=24;break;case -4:offset=35;state=25;break;}
  if(offset>=0){g->max_turn=0;guide_animation(w,p,base,offset,state);}
 }else tr4g_guide_move(w,item,info.box,turn,flipped);
}
